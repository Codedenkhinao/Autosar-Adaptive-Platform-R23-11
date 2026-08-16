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
#include <functional>
#include <future>

#include "apd/rest/allocator.h"
#include "apd/rest/config.h"
#include "apd/rest/future.h"
#include "apd/rest/httpserver.h"
#include "apd/rest/ogm/object.h"

namespace apd
{
namespace rest
{

namespace additional
{

static ara::log::Logger& logger()
{
    static ara::log::Logger& loggerInstance
        = ara::log::CreateLogger("HSGL", "Logger for Http Server General REST", ara::log::LogLevel::kVerbose);
    return loggerInstance;
}

/**
 * \brief Helper function to print a Poco HttpServerRequest
 * \param request
 * \param request_body
 */
static void Print(Poco::Net::HTTPServerRequest& request, String request_body)
{
    logger().LogDebug() << "------------------------------------------------------";
    logger().LogDebug() << "Poco::Net::HTTPServerRequest: ";
    logger().LogDebug() << "------------------------------------------------------";
    logger().LogDebug() << "Host: " << request.getHost() << "\n"
                        << "URI: " << request.getURI() << "\n"
                        << "ContentLength: " << request.getContentLength() << "\n"
                        << "ContentType: " << request.getContentType() << "\n"
                        << "Method: " << request.getMethod() << "\n"
                        << "TransferEncoding: " << request.getTransferEncoding() << "\n"
                        << "Version: " << request.getVersion() << "\n"
                        << "Body (Content): " << request_body << "\n";
    logger().LogDebug() << "------------------------------------------------------";
}

/**
 * \brief Converts a given RequestMethod to a String
 * \param method
 * \return
 */
static String ToString(RequestMethod method)
{
    String result;

    switch (method) {
    case RequestMethod::kGet:
        result = "Get";
        break;
    case RequestMethod::kPost:
        result = "Post";
        break;
    case RequestMethod::kPut:
        result = "Put";
        break;
    case RequestMethod::kDelete:
        result = "Delete";
        break;
    case RequestMethod::kOptions:
        result = "Options";
        break;
    default:
        result = "Any";
        break;
    }
    return result;
}

/**
 * \brief Helper function to print a apd::rest::ServerRequest
 * \param request
 */
static void Print(ServerRequest* request)
{
    logger().LogDebug() << "------------------------------------------------------"
                        << "\n"
                        << "apd::rest::ServerRequest: "
                        << "\n"
                        << "------------------------------------------------------"
                        << "\n"
                        << "Method: " << ToString(request->GetHeader().GetMethod()) << "\n"
                        << "URI: " << ToString(request->GetHeader().GetUri()) << "\n"
                        << "------------------------------------------------------";
}

/**
 * \brief Helper function to print a apd::rest::ServerReply
 * \param reply
 */
static void Print(ServerReply* reply)
{
    logger().LogDebug() << "------------------------------------------------------"
                        << "\n"
                        << "apd::rest::ServerReply: "
                        << "\n"
                        << "------------------------------------------------------"
                        << "\n"
                        << "Status: " << reply->GetHeader().GetStatus() << "\n"
                        << "URI: " << ToString(reply->GetHeader().GetUri()) << "\n"
                        << "------------------------------------------------------";
}

}  // namespace additional

/**********************************************************************************************************************
 *  HttpServerReply
 *********************************************************************************************************************/

HttpServerReply::HttpServerReply(Poco::Net::HTTPServerResponse* poco_response)
    : poco_response_(poco_response)
    , already_send_(false)
{ }

void HttpServerReply::SetPocoResponse(Poco::Net::HTTPServerResponse* poco_response)
{
    poco_response_ = poco_response;
}

void HttpServerReply::SendTask(String data_string, int status)
{
    poco_response_->setStatus(std::to_string(status));
    // the actual send returns a file stream which is filled directly with data_string
    poco_response_->send() << data_string;
}

Task<void> HttpServerReply::Send(const Pointer<ogm::Object>& data, int status)
{
    // convert ogm::object data into a string
    String data_string = serialize::Serializer::OgmToJson(std::move(data));

    if (data_string.compare("{}") == 0) {
        data_string = "{\"Default\":\"response\"}";
    }
    log_.LogDebug() << "HttpServerReply::SendTask: "
                    << "Data to be send: " << data_string;

    // set data related header fields
    poco_response_->setContentType("application/json");
    poco_response_->setContentLength(data_string.size());

    // actual send task
    std::packaged_task<void(const StringView&, int)> send_data_ptask(
        [this](const StringView& data, int status) { SendTask(data, status); });
    std::future<void> send_data_ft = send_data_ptask.get_future();
    Task<void> send_data_task(std::move(send_data_ft));
    already_send_ = true;

    send_data_ptask(data_string, status);

    return send_data_task;
}

Task<void> HttpServerReply::Send(Pointer<ogm::Object>&& data, int status)
{
    // convert ogm::object data into a string
    String data_string = serialize::Serializer::OgmToJson(std::move(data));

    if (data_string.compare("{}") == 0) {
        data_string = "{\"Default\":\"response\"}";
    }

    log_.LogDebug() << "HttpServerReply::SendTask: "
                    << "Data to be send: " << data_string;

    // set data related header fields
    poco_response_->setContentType("application/json");
    poco_response_->setContentLength(data_string.size());

    // actual send task
    std::packaged_task<void(const StringView&, int)> send_data_ptask(
        [this](const StringView& data, int status) { SendTask(data, status); });
    std::future<void> send_data_ft = send_data_ptask.get_future();
    Task<void> send_data_task(std::move(send_data_ft));
    already_send_ = true;

    send_data_ptask(data_string, status);

    return send_data_task;
}

Task<void> HttpServerReply::Send(const StringView& data, ReplyHeader& header)
{
    // prepare response
    poco_response_->clear();
    poco_response_->setContentLength(data.size());
    for (auto x : header.GetFields()) {
        poco_response_->add(x.first, x.second);
    }

    // actual send task
    std::packaged_task<void(const StringView&, int)> send_data_ptask(
        [this](const StringView& data, int status) { SendTask(data, status); });

    std::future<void> send_data_ft = send_data_ptask.get_future();
    Task<void> send_data_task(std::move(send_data_ft));
    already_send_ = true;

    send_data_ptask(data, header.GetStatus());

    return send_data_task;
}

void HttpServerReply::RedirectTask(String uri)
{
    poco_response_->redirect(uri, Poco::Net::HTTPResponse::HTTPStatus::HTTP_TEMPORARY_REDIRECT);
}

Task<void> HttpServerReply::Redirect(const Uri& uri)
{
    std::packaged_task<void(String)> redirect_ptask([this](String uri) { RedirectTask(uri); });

    std::future<void> redirect_ft = redirect_ptask.get_future();
    Task<void> redirect_task(std::move(redirect_ft));

    redirect_ptask(ToString(uri));

    return redirect_task;
}

bool HttpServerReply::GetAlreadySend()
{
    return already_send_;
}

/**********************************************************************************************************************
 *  WebSocketRequestHandler
 *********************************************************************************************************************/

void WebSocketRequestHandler::handleRequest(Poco::Net::HTTPServerRequest& request,
    Poco::Net::HTTPServerResponse& response)
{
    try {
        Poco::Net::WebSocket ws(request, response);
        char buffer[1024];
        int flags;
        int n;
        do {
            n = ws.receiveFrame(buffer, sizeof(buffer), flags);
            log_.LogDebug() << "WebSocketRequestHandler::handleRequest: "
                            << "Frame received (length=" << n << ", flags=" << unsigned(flags) << ")";

            ws.sendFrame(buffer, sizeof(buffer), flags);
        } while (n > 0 && (flags & Poco::Net::WebSocket::FRAME_OP_BITMASK) != Poco::Net::WebSocket::FRAME_OP_CLOSE);
        log_.LogDebug() << "WebSocketRequestHandler::handleRequest: "
                        << "WebSocket connection closed.";
    } catch (Poco::Net::WebSocketException& exc) {
        switch (exc.code()) {
        case Poco::Net::WebSocket::WS_ERR_HANDSHAKE_UNSUPPORTED_VERSION:
            response.set("Sec-WebSocket-Version", Poco::Net::WebSocket::WEBSOCKET_VERSION);
        // fallthrough
        case Poco::Net::WebSocket::WS_ERR_NO_HANDSHAKE:
        case Poco::Net::WebSocket::WS_ERR_HANDSHAKE_NO_VERSION:
        case Poco::Net::WebSocket::WS_ERR_HANDSHAKE_NO_KEY:
            response.setStatusAndReason(Poco::Net::HTTPResponse::HTTP_BAD_REQUEST);
            response.setContentLength(0);
            response.send();
            break;
        default:
            std::abort();
            break;
        }
    }
}

/**********************************************************************************************************************
 *  HttpServerRequestHandler
 *********************************************************************************************************************/

HttpServerRequestHandler::HttpServerRequestHandler(Function<RequestHandlerType> hnd)
    : hnd_(hnd)
{ }

void HttpServerRequestHandler::handleRequest(Poco::Net::HTTPServerRequest& request,
    Poco::Net::HTTPServerResponse& response)
{
    // read body of request
    std::istream& request_body = request.stream();
    request_body_ = String(std::istreambuf_iterator<char>(request_body), {});
    additional::Print(request, request_body_);

    // create apd::rest::ServerRequest and apd::rest::ServerReply and puts the content of the
    // Poco::Net::HTTPServerRequest
    // into the ServerRequest object
    CreateAraRestReqRep(request, response);

    // call handler function given to server ctor
    hnd_(*rest_http_server_request_, *rest_http_server_reply_);

    additional::Print(rest_http_server_request_.get());
    additional::Print(rest_http_server_reply_.get());

    // if the application has not already send the reply
    if (!http_server_reply_.get()->GetAlreadySend()) {
        log_.LogDebug() << "Application has not send the reply , so the server will!";
        Task<void> send_task = http_server_reply_.get()->Send(
            rest_http_server_reply_.get()->GetObject(), rest_http_server_reply_.get()->GetHeader().GetStatus());

        send_task.wait();
    }
}

RequestMethod HttpServerRequestHandler::DetermineRequestMethod(String request_method_string)
{
    RequestMethod result;
    if (request_method_string == "GET") {
        result = RequestMethod::kGet;
    } else if (request_method_string == "POST") {
        result = RequestMethod::kPost;
    } else if (request_method_string == "PUT") {
        result = RequestMethod::kPut;
    } else if (request_method_string == "DELETE") {
        result = RequestMethod::kDelete;
    } else if (request_method_string == "OPTIONS") {
        result = RequestMethod::kOptions;
    } else {
        result = RequestMethod::kAny;
    }
    return result;
}

void HttpServerRequestHandler::CreateAraRestReqRep(Poco::Net::HTTPServerRequest& request,
    Poco::Net::HTTPServerResponse& response)
{
    // ServerRequest
    Pointer<RequestHeader> request_header = apd::rest::language::make_unique<RequestHeader>(
        DetermineRequestMethod(request.getMethod()), Uri(request.getURI()));

    // create object out of request body
    Pointer<ogm::Object> request_object;
    if (!request_body_.empty()) {
        request_object = std::move(serialize::Serializer::JsonToOgm(request_body_));
    } else {
        request_object = ogm::Object::Make();
    }

    rest_http_server_reply_ = std::make_shared<ServerReply>();

    rest_http_server_request_ = std::make_shared<ServerRequest>(std::move(request_header), std::move(request_object));
    // ServerReply
    Pointer<ogm::Object> reply_object = ogm::Object::Make();
    Pointer<ReplyHeader> reply_header = apd::rest::language::make_unique<ReplyHeader>(200, Uri(request.getURI()));

    http_server_reply_ = apd::rest::language::make_unique<HttpServerReply>(&response);

    rest_http_server_reply_.get()->SetHeader(std::move(reply_header));
    rest_http_server_reply_.get()->SetObject(std::move(reply_object));
    rest_http_server_reply_.get()->SetServerReplyInterface(http_server_reply_.get());
}

/**********************************************************************************************************************
 *  HttpServerRequestHandlerFactory
 *********************************************************************************************************************/

HttpServerRequestHandlerFactory::HttpServerRequestHandlerFactory(Function<RequestHandlerType> hnd)
    : hnd_(hnd)
{ }

Poco::Net::HTTPRequestHandler* HttpServerRequestHandlerFactory::createRequestHandler(
    const Poco::Net::HTTPServerRequest& request)
{
    if (request.find("Upgrade") != request.end() && Poco::icompare(request["Upgrade"], "websocket") == 0)
        return new WebSocketRequestHandler;
    else
        return new HttpServerRequestHandler(hnd_);
}

/**********************************************************************************************************************
 *  HttpServer
 *********************************************************************************************************************/

HttpServer::HttpServer(config::ServerBinding binding, Function<RequestHandlerType> hnd, Allocator* alloc)
    : hnd_(hnd)
    , stop_called_(false)
{
    log_.LogDebug() << "HttpServer::HttpServer: "
                    << "HttpServer created (Binding ID: " << binding.Id_ << ") and Application Request Handler at "
                    << &hnd;
    String adress_port = binding.address_ + ":" + std::to_string(binding.port_);

    log_.LogDebug() << "HttpServer::HttpServer: "
                    << "Start HTTP Server to listen on " << adress_port;

    poco_http_server_
        = apd::rest::language::make_unique<Poco::Net::HTTPServer>(new HttpServerRequestHandlerFactory(hnd_),
            Poco::Net::ServerSocket(Poco::Net::SocketAddress(adress_port)),
            new Poco::Net::HTTPServerParams);

    log_.LogDebug() << "HttpServer::HttpServer: "
                    << "Created HTTP Server Binding " << &alloc;
}

Task<void> HttpServer::Start(StartupPolicy policy)
{
    std::future<void> ft_start_server;
    if (policy == StartupPolicy::kAttached) {
        // Start of server will block
        poco_http_server_->start();
        // fill the future to make use of it possible
        std::promise<void> p;
        ft_start_server = p.get_future();
        // block until DoStop has been called
        std::unique_lock<std::mutex> lk(m_);
        cv_.wait(lk, [&] { return stop_called_; });

        log_.LogDebug() << "HttpServer::Start: "
                        << "Stop has been called, thread no longer blocked";
        lk.unlock();
    } else if (policy == StartupPolicy::kDetached) {
        std::packaged_task<void()> start_task([&]() { poco_http_server_->start(); });
        ft_start_server = start_task.get_future();
        std::thread(std::move(start_task)).detach();
    } else {
        log_.LogError() << "HttpServer::Start: "
                        << "ERROR: Unkown Startup policy";
    }
    Task<void> start_task(std::move(ft_start_server));
    return start_task;
}

Task<void> HttpServer::Stop(ShutdownPolicy policy)
{
    // notify that DoStop has been called
    stop_called_ = true;
    cv_.notify_one();

    std::future<void> ft_stop_server;
    if (policy == ShutdownPolicy::kForced) {
        // stop server immediately
        poco_http_server_->stopAll(true);
    } else if (policy == ShutdownPolicy::kGraceful) {
        // stop server when all connections finished
        poco_http_server_->stop();
    } else {
        log_.LogError() << "HttpServer::Stop: "
                        << "ERROR: Unkown Shutdown policy";
    }
    Task<void> stop_task(std::move(ft_stop_server));
    return stop_task;
}

void HttpServer::ObserveSubscriptions(const Function<SubscriptionHandlerType>& shnd,
    const Function<SubscriptionStateHandlerType>& sshnd)
{
    log_.LogDebug() << &shnd << &sshnd;
}

std::error_code HttpServer::GetError() const noexcept
{
    std::error_code code;
    return code;
}

void HttpServer::ObserveError(const Function<void(std::error_code)>& hnd)
{
    log_.LogDebug() << &hnd;
}

}  // namespace rest
}  // namespace apd
