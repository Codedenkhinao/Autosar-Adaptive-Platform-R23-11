// --------------------------------------------------------------------------
// |              _    _ _______     .----.      _____         _____        |
// |         /\  | |  | |__   __|  .  ____ .    / ____|  /\   |  __ \       |
// |        /  \ | |  | |  | |    .  / __ \ .  | (___   /  \  | |__) |      |
// |       / /\ \| |  | |  | |   .  / / / / v   \___ \ / /\ \ |  _  /       |
// |      / /__\ \ |__| |  | |   . / /_/ /  .   ____) / /__\ \| | \ \       |
// |     /________\____/   |_|   ^ \____/  .   |_____/________\_|  \_\      |
// |                              . _ _  .                                  |
// --------------------------------------------------------------------------
//
// All Rights Reserved.
// Any use of this source code is subject to a license agreement with the
// AUTOSAR development cooperation.
// More information is available at www.autosar.org.
//
// Disclaimer
//
// This work (specification and/or software implementation) and the material
// contained in it, as released by AUTOSAR, is for the purpose of information
// only. AUTOSAR and the companies that have contributed to it shall not be
// liable for any use of the work.
//
// The material contained in this work is protected by copyright and other
// types of intellectual property rights. The commercial exploitation of the
// material contained in this work requires a license to such intellectual
// property rights.
//
// This work may be utilized or reproduced without any modification, in any
// form or by any means, for informational purposes only. For any other
// purpose, no part of the work may be utilized or reproduced, in any form
// or by any means, without permission in writing from the publisher.
//
// The work has been developed for automotive applications only. It has
// neither been developed, nor tested for non-automotive applications.
//
// The word AUTOSAR and the AUTOSAR logo are registered trademarks.
// --------------------------------------------------------------------------

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/

#include <sstream>
#include <string>
#include <memory>

#include "apd/rest/config.h"
#include "apd/rest/cpp14_backport.h"
#include "apd/rest/httpclient.h"
#include "apd/rest/serialize/serialize.h"
#include "Poco/Net/NetException.h"

namespace apd
{
namespace rest
{

namespace internal
{

HttpClientSessionAuthorityGuard::HttpClientSessionAuthorityGuard(Poco::Net::HTTPClientSession& session,
    const std::string& host,
    Poco::UInt16 port)
    : session_{session}
    , host_{session_.getHost()}
    , port_{session_.getPort()}
{
    session_.reset();
    session_.setHost(host);
    session_.setPort(port);
}

HttpClientSessionAuthorityGuard::~HttpClientSessionAuthorityGuard()
{
    session_.reset();
    session_.setHost(host_);
    session_.setPort(port_);
}

}  // namespace internal

String HttpClient::DeterminePocoHttpRequestMethod(RequestMethod req_method)
{
    String result;
    if (req_method == RequestMethod::kGet) {
        result = Poco::Net::HTTPRequest::HTTP_GET;
    } else if (req_method == RequestMethod::kPost) {
        result = Poco::Net::HTTPRequest::HTTP_POST;
    } else if (req_method == RequestMethod::kPut) {
        result = Poco::Net::HTTPRequest::HTTP_PUT;
    } else if (req_method == RequestMethod::kDelete) {
        result = Poco::Net::HTTPRequest::HTTP_DELETE;
    } else if (req_method == RequestMethod::kOptions) {
        result = Poco::Net::HTTPRequest::HTTP_OPTIONS;
    } else {
        result = "";
    }
    return result;
}

HttpClient::HttpClient(const String& config, Allocator* allocator)
{
    (void)allocator;
    log_.LogDebug() << "HttpClient::HttpClient: Start HTTP Client Binding with config: " << config;
    // Get configuration
    static config::ConfigurationHandler& config_handler = config::ConfigurationHandler::Instance();
    client_binding_ = config_handler.GetClientBinding(config_handler.GetClientBindingIds(config));

    try {
        poco_http_session_ = apd::rest::language::make_unique<Poco::Net::HTTPClientSession>(
            client_binding_.authorization_.Adress_.c_str(),
            static_cast<Poco::UInt16>(client_binding_.authorization_.Port_));
    } catch (const Poco::Net::ConnectionRefusedException&) {
        log_.LogDebug() << "HttpClient: connection refused - http server is not ready";
        poco_http_session_->reset();
    }

    log_.LogDebug() << "HttpClient: Authority part of URI:" << client_binding_.authorization_.Adress_ << ":"
                    << static_cast<std::uint16_t>(client_binding_.authorization_.Port_);

    log_.LogDebug() << "HttpClient::HttpClient: SetProxy:" << client_binding_.proxy_.Adress_ << ":"
                    << static_cast<std::uint16_t>(client_binding_.proxy_.Port_)
                    << " TransportProtocol:" << client_binding_.transport_protocol_;
}

Task<Pointer<Reply>> HttpClient::Send(const Request& req)
{
    const bool object_present{req.HasObject()};
    String obj_serialized;
    if (object_present) {
        obj_serialized = serialize::Serializer::OgmToJson(std::move(req.GetObject()));
    }

    /* Configure Transmission */
    std::unique_ptr<internal::HttpClientSessionAuthorityGuard> authoryGuard;

    auto reqUri = req.GetUri();
    if (reqUri.HasHost()) {
        if (reqUri.HasPort()) {
            log_.LogDebug() << "HttpClient::Send: Authority changed to:" << reqUri.GetHost() << ":"
                            << static_cast<uint16_t>(reqUri.GetPort());
            authoryGuard = std::make_unique<internal::HttpClientSessionAuthorityGuard>(
                *poco_http_session_, reqUri.GetHost(), static_cast<Poco::UInt16>(reqUri.GetPort()));
        } else {
            log_.LogDebug() << "HttpClient::Send: Authority changed to:" << reqUri.GetHost();
            authoryGuard
                = std::make_unique<internal::HttpClientSessionAuthorityGuard>(*poco_http_session_, reqUri.GetHost());
        }
    }

    // Removes scheme and authority part of uri according to the poco sample
    // https://github.com/pocoproject/poco/blob/3fc3e5f5b8462f7666952b43381383a79b8b5d92
    // /Net/samples/httpget/src/httpget.cpp#L67
    std::string path(apd::rest::ToString(req.GetUri(), apd::rest::Uri::Part::PathEtc).c_str());
    if (path.empty())
        path = "/";

    Poco::Net::HTTPRequest poco_request(
        DeterminePocoHttpRequestMethod(req.GetRequestMethod()), path, Poco::Net::HTTPMessage::HTTP_1_1);

    for (const auto x : req.GetHeader().GetFields()) {
        poco_request.add(x.first, x.second);
    }

    if (object_present) {
        poco_request.setContentLength(obj_serialized.size());
        poco_request.setContentType("application/json");
    }
    poco_request.setKeepAlive(true);

    /* Transmit */
    std::ostream& poco_request_payload
        = poco_http_session_->sendRequest(poco_request);  // sends request, returns open stream
    if (object_present) {
        poco_request_payload << obj_serialized;  // sends the serialized object
    }
    /* Response */
    Poco::Net::HTTPResponse poco_response;
    std::istream& poco_response_payload = poco_http_session_->receiveResponse(poco_response);

    std::promise<Pointer<Reply>> promise;
    std::future<Pointer<Reply>> future_reply = promise.get_future();
    promise.set_value(std::move(ConvertResponse(poco_response,
        req.GetUri(),
        poco_response_payload)));  // Put Response into the promise -> the future is now ready.
    Task<Pointer<Reply>> return_value(std::move(future_reply));
    return return_value;
}

Task<void> HttpClient::Stop(ShutdownPolicy policy)
{
    std::future<void> ft_stop_client;
    if (policy == ShutdownPolicy::kForced) {
        log_.LogDebug() << "HttpClient::DoStop: Stop HTTP Client Binding with policy forced";
        poco_http_session_->reset();
    } else if (policy == ShutdownPolicy::kGraceful) {
        log_.LogDebug() << "HttpClient::DoStop: Stop HTTP Client Binding with policy graceful";
        poco_http_session_->reset();
    } else {
        log_.LogDebug() << "HttpClient::DoStop: ShutdownPolicy unknown";
    }
    Task<void> stop_client(std::move(ft_stop_client));
    return stop_client;
}

Task<Event> HttpClient::Subscribe(const Uri& uri,
    EventPolicy policy,
    duration_t time,
    const Function<Client::NotificationHandlerType>& notify,
    const Function<Client::SubscriptionStateHandlerType>& state)
{
    (void)uri;
    (void)policy;
    (void)time;
    (void)notify;
    (void)state;
    std::future<Event> f_send;
    Task<Event> send_client(std::move(f_send));
    return send_client;
}

Pointer<Reply> HttpClient::ConvertResponse(const Poco::Net::HTTPResponse& from,
    const Uri& uri,
    std::istream& obj_serialized)
{
    // Construct the ReplyHeader
    ReplyHeader header;
    header.SetStatus(from.getStatus());
    header.SetUri(uri);
    for (auto x : from) {
        header.InsertField(x.first, x.second);
    }

    // Deserialize the ogm payload
    std::istreambuf_iterator<char> eos;
    Pointer<String> str = std::unique_ptr<String>(new String(std::istreambuf_iterator<char>(obj_serialized), eos));

    Pointer<Reply> rep;
    if (from.getContentType().find("json") != std::string::npos) {
        Pointer<ogm::Object> ogm = (!str->empty()) ? serialize::Serializer::JsonToOgm(*str) : ogm::Object::Make();
        // Create the reply
        rep = apd::rest::language::make_unique<Reply>(header, std::move(ogm));
    } else {
        // Create the reply
        rep = apd::rest::language::make_unique<Reply>(header, std::move(str));
    }

    return rep;
}

}  // namespace rest
}  // namespace apd
