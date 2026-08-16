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
#include "apd/rest/server.h"

#include <memory>

#include "apd/rest/config.h"
#include "apd/rest/cpp14_backport.h"
#include "apd/rest/server_factory.h"

namespace apd
{
namespace rest
{

/**********************************************************************************************************************
 *  ServerEvent
 *********************************************************************************************************************/

ServerEvent::ServerEvent(SubscriptionState sub_state, Pointer<Uri> uri)
    : subscription_state_(sub_state)
    , uri_(std::move(uri))
{ }

ServerEvent::ServerEvent(ServerEvent&& other)
    : subscription_state_(std::move(other.GetSubscriptionState()))
    , uri_(std::move(other.uri_))
{ }

ServerEvent& ServerEvent::operator=(ServerEvent&& other)
{
    if (this != &other) {
        subscription_state_ = other.GetSubscriptionState();
        uri_ = std::move(other.uri_);
    }
    return *this;
}

SubscriptionState ServerEvent::GetSubscriptionState() const noexcept
{
    return subscription_state_;
}

const Uri& ServerEvent::GetUri() const noexcept
{
    return *uri_;
}

/**********************************************************************************************************************
 *  ServerRequest
 *********************************************************************************************************************/

ServerRequest::ServerRequest(Pointer<RequestHeader> request_header, Pointer<ogm::Object> object)
    : request_header_(std::move(request_header))
    , object_(std::move(object))
{ }

RequestHeader const& ServerRequest::GetHeader() const
{
    return *request_header_;
}

ogm::Object const& ServerRequest::GetObjectTask() const
{
    return *object_;
}

Task<ogm::Object const&> ServerRequest::GetObject() const
{
    std::packaged_task<ogm::Object const&()> get_object_task(std::bind(&ServerRequest::GetObjectTask, this));
    std::future<ogm::Object const&> get_object_ft = get_object_task.get_future();
    Task<ogm::Object const&> get_object(std::move(get_object_ft));
    get_object_task();
    return get_object;
}

Pointer<ogm::Object> ServerRequest::ReleaseObjectTask()
{
    return std::move(object_);
}

Task<Pointer<ogm::Object>> ServerRequest::ReleaseObject()
{
    std::packaged_task<Pointer<ogm::Object>()> release_object_ptask(std::bind(&ServerRequest::ReleaseObjectTask, this));
    std::future<Pointer<ogm::Object>> release_object_ft = release_object_ptask.get_future();
    Task<Pointer<ogm::Object>> release_object_task(std::move(release_object_ft));
    release_object_ptask();
    return release_object_task;
}

void ServerRequest::SetHeader(Pointer<RequestHeader> request_header)
{
    request_header_ = std::move(request_header);
}

void ServerRequest::SetObject(Pointer<ogm::Object> object)
{
    object_ = std::move(object);
}

/**********************************************************************************************************************
 *  ServerReply
 *********************************************************************************************************************/

ServerReply::ServerReply(Pointer<ReplyHeader> reply_header, Pointer<ogm::Object> object)
    : reply_header_(std::move(reply_header))
    , object_(std::move(object))
{ }

ServerReply::ServerReply(Pointer<ReplyHeader> reply_header,
    Pointer<ogm::Object> object,
    ServerReplyInterface* server_reply_interface)
    : reply_header_(std::move(reply_header))
    , object_(std::move(object))
    , server_reply_interface_(server_reply_interface)
{ }

ReplyHeader& ServerReply::GetHeader()
{
    return *reply_header_;
}

Pointer<ogm::Object> ServerReply::GetObject()
{
    return std::move(object_);
}

void ServerReply::SetHeader(Pointer<ReplyHeader> reply_header)
{
    reply_header_ = std::move(reply_header);
}

void ServerReply::SetObject(Pointer<ogm::Object> object)
{
    object_ = std::move(object);
}

void ServerReply::SetServerReplyInterface(ServerReplyInterface* server_reply_interface)
{
    server_reply_interface_ = server_reply_interface;
}

Task<void> ServerReply::Send(const Pointer<ogm::Object>& data)
{
    return server_reply_interface_->Send(data, this->GetHeader().GetStatus());
}

Task<void> ServerReply::Send(Pointer<ogm::Object>&& data)
{
    return server_reply_interface_->Send(data, this->GetHeader().GetStatus());
}

Task<void> ServerReply::Send(const StringView& data)
{
    return server_reply_interface_->Send(data, this->GetHeader());
}

Task<void> ServerReply::Redirect(const Uri& uri)
{
    return server_reply_interface_->Redirect(uri);
}

/**********************************************************************************************************************
 *  Server
 *********************************************************************************************************************/

Server::Server(const String& conf, const Function<RequestHandlerType>& hnd, Allocator* alloc)
    : server_list_()
{
    log_.LogDebug() << "Server Created.";

    // Get Binding ID for server
    static config::ConfigurationHandler& config_handler = config::ConfigurationHandler::Instance();
    std::vector<String> binding_ids = config_handler.GetServerBindingIds(conf);

    for (auto& binding : binding_ids) {
        config::ServerBinding server_binding = config_handler.GetServerBinding(binding);
        ServerFactory* server_factory = ServerFactory::Get();
        server_list_.emplace_back(server_factory->CreateServer(server_binding.type_, server_binding, hnd, alloc));
    }
}

void Server::StartAllServerBindings(StartupPolicy policy)
{
    for (auto& server_binding : server_list_) {
        server_binding.get()->Start(policy);
    }
}

void Server::StopAllServerBindings(ShutdownPolicy policy)
{
    for (auto& server_binding : server_list_) {
        server_binding.get()->Stop(policy);
    }
}

Task<void> Server::Start(StartupPolicy policy)
{
    std::future<void> start_all_ft = std::async(std::launch::async, &Server::StartAllServerBindings, this, policy);

    Task<void> start_all_task(std::move(start_all_ft));
    return start_all_task;
}

Task<void> Server::Stop(ShutdownPolicy policy)
{
    std::future<void> stop_all_ft = std::async(std::launch::async, &Server::StopAllServerBindings, this, policy);

    Task<void> stop_all_task(std::move(stop_all_ft));
    return stop_all_task;
}

void Server::ObserveSubscriptions(const Function<SubscriptionHandlerType>& shnd,
    const Function<SubscriptionStateHandlerType>& sshnd)
{
    for (auto& server_binding : server_list_) {
        server_binding.get()->ObserveSubscriptions(shnd, sshnd);
    }
}

std::error_code Server::GetError() const noexcept
{
    return error_;
}

void Server::SetError(std::error_code error)
{
    error_ = error;
    if (error_observer_) {
        error_observer_(error_);
    }
}

void Server::ObserveError(const Function<void(std::error_code)>& hnd)
{
    error_observer_ = hnd;
}

}  // namespace rest
}  // namespace apd
