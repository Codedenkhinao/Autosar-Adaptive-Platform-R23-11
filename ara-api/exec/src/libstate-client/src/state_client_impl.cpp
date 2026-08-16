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

#include "ara/exec/internal/state_client_impl.h"
#include "ara/exec/internal/local_socket.h"
#include "ara/exec/internal/serialization.h"
#include "ara/exec/internal/meta_model_identifier_check.h"
#include "ara/exec/function_group_state.h"
#include "ara/core/promise.h"

#include "ara/log/logger.h"

#include <unistd.h>
#include <chrono>
#include <thread>

namespace ara
{
namespace exec
{
namespace internal
{

namespace
{
ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("SCIM", "State Client implementation", ara::log::LogLevel::kInfo);
    return logger;
}
}  // namespace

StateClientImpl::StateClientImpl()
    : input_(ara::exec::internal::kStateClientRequestWriteFd)
    , output_(ara::exec::internal::kStateClientResponseReadFd)
    , undefinedStateDetector_(&StateClientImpl::DetectorThreadFunc, this)
{ }

StateClientImpl::~StateClientImpl()
{
    keepCheckingUndefinedState_ = false;
    undefinedStateDetector_.join();
}

void StateClientImpl::GetInitialMachineStateTransition(const std::chrono::nanoseconds& timeout,
    GetInitialMachineStateTransitionResponse& response) noexcept
{
    GetLogger().LogInfo() << "Getting the initial MachineFG State transition result.";

    ara::core::String data;
    // Send request to EM
    try {
        input_.Write(StateClientOperation::kGetInitialMachineStateTransitionRequest, data.size(), data.data());
    } catch (std::exception& ex) {
        GetLogger().LogError() << "Caught exception while sending a message to Execution Manager with message:"
                               << ex.what();
        response.status = StateClientImpl::GetInitialMachineStateTransitionResponse::Status::kCommunication;
        return;
    }

    auto future = GetResponse(
        StateClientOperation::kGetInitialMachineStateTransitionResponse, "GetInitialMachineStateTransition");
    future.wait_for(timeout);
    auto packedResponse = future.get();
    
    if (packedResponse.empty()) {
        GetLogger().LogError() << "Timeout for GetInitialMachineStateTransition.";
        response.status = GetInitialMachineStateTransitionResponse::Status::kTimeout;
        return;
    }

    UnpackGetInitialMachineStateTransitionResponse(packedResponse, response);
}

void StateClientImpl::SetState(const FunctionGroupState& state,
    const std::chrono::nanoseconds& timeout,
    SetStateResponse& response)
{
    // TODO: oefremov: figure out what exceptions should be catched.

    GetLogger().LogInfo() << "Sending a SetStateRequest to Execution Manager.";

    // After the timepoint, StateClient will not read a response from EM, so EM shall (and will) not send it. Otherwise,
    // the response will stay in FIFO and will be used as a response for a next request. This would lead to erroneous
    // response report for the next request and thus needs to be prevented.
    std::chrono::time_point<std::chrono::steady_clock> responseTimeout = std::chrono::steady_clock::now() + timeout;

    ara::core::String packedRequest;
    internal::PackSetStateRequest(state, responseTimeout, packedRequest);

    // Send request to EM
    input_.Write(StateClientOperation::kSetStateRequest, packedRequest.size(), packedRequest.data());

    auto future = GetResponse(StateClientOperation::kSetStateResponse, "SetState");
    future.wait_for(timeout);
    auto packedResponse = future.get();
    

    if (packedResponse.empty()) {
        GetLogger().LogError() << "Timeout for SetState occured";
        response.status = SetStateResponse::kTimeout;
        return;
    }

    internal::UnpackSetStateResponse(packedResponse, response);
}

void StateClientImpl::GetExecutionError(const GetExecutionErrorRequest& request,
    const std::chrono::nanoseconds& timeout,
    GetExecutionErrorResponse& response)
{
    GetLogger().LogInfo() << "Getting ExecutionError of Function Group" << request.functionGroupName;

    ara::core::String packedRequest;
    internal::PackGetExecutionErrorRequest(request, packedRequest);

    // Send request to EM
    input_.Write(StateClientOperation::kGetExecutionErrorRequest, packedRequest.size(), packedRequest.data());

    auto future = GetResponse(StateClientOperation::kGetExecutionErrorResponse, "GetExecutionError");
    future.wait_for(timeout);
    auto packedResponse = future.get();

    if (packedResponse.empty()) {
        GetLogger().LogError() << "Timeout for GetExecutionError occured";
        response.status = StateClientImpl::GetExecutionErrorResponse::Status::kCommunicationError;
        return;
    }

    internal::UnpackGetExecutionErrorResponse(packedResponse, response);
}

ara::core::Future<std::string> StateClientImpl::GetResponse(StateClientOperation expectedResponseType,
    const ara::core::String& operationName)
{

    //Declare a promise to be used for the packaged response 
    ara::core::Promise<std::string> promise;
    std::string packedResponse;

    while (packedResponse.empty()) {
        std::unique_ptr<PipeMessage> message = output_.Read();
        if (message != nullptr) {
            if (message.get()->header.tag == expectedResponseType) {
                packedResponse.reserve(message.get()->header.length);
                packedResponse.insert(packedResponse.begin(), message.get()->data.cbegin(), message.get()->data.cend());
            } else {
                GetLogger().LogError() << "Got unexpected response for " << operationName
                                       << " with tag: " << message.get()->header.tag;
                break;
            }
        }

        //Delay added
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

    }

    //Once package is not empty, it's time to set the promise
    promise.set_value(packedResponse);

    return promise.get_future();
}

void StateClientImpl::HandleUndefinedState(const UpdateStateNotification& notification)
{
    if (notification.functionGroupName.empty() || (notification.executionError == 0u)) {
        GetLogger().LogError() << "Received malformed notification about Undefined FG state";
        return;
    }

    GetLogger().LogInfo() << "Received notification about Undefined state in FG:" << notification.functionGroupName
                          << ", execution error:" << notification.executionError;

    if (!IsValidMetaModelIdentifier(notification.functionGroupName)) {
        GetLogger().LogError() << "Received notification about Undefined state with an invalid FunctionGroupName: "
                               << notification.functionGroupName
                               << " The received execution error is: " << notification.executionError;
        return;
    }

    const ExecutionErrorEvent executionErrorEvent{notification.executionError, notification.functionGroupName};

    for (const auto& callback : undefinedStateCallbacks_) {
        callback.second(executionErrorEvent);
    }
}

void StateClientImpl::DetectorThreadFunc()
{
    const ara::core::String socketFileName = ("em_notification_pipe_" + std::to_string(getpid()));
    const ara::core::String socketPath = (kStateClientIpcFilesPath + ("/" + socketFileName));

    LocalSocket localSocket(socketPath, true);
    RegisterForNotification(socketPath);

    while (keepCheckingUndefinedState_) {
        ara::core::String message = localSocket.Receive();
        if (!message.empty()) {
            GetLogger().LogDebug() << "DetectorThread: received a notification";
            std::uint32_t messageTag = 0u;
            size_t dataOffset = 0u;
            try {
                messageTag = std::stoi(message.c_str(), &dataOffset);
            } catch (const std::exception& e) {
                GetLogger().LogError() << "Received malformed message, missing message tag";
                continue;
            }

            if (messageTag == static_cast<std::uint32_t>(StateClientOperation::kUpdateStateNotification)) {
                ara::core::String packedNotification((message.data() + dataOffset), (message.size() - dataOffset));

                UpdateStateNotification notification;
                UnpackUpdateStateNotification(packedNotification, notification);
                HandleUndefinedState(notification);
            } else {
                GetLogger().LogError() << "Received unexpected notification with tag: " << messageTag;
            }
        }
    }

    UnregisterFromNotification(socketPath);
}

void StateClientImpl::RegisterCallback(UndefinedStateCb&& callback, const ara::exec::StateClient* owner)
{
    auto result = undefinedStateCallbacks_.emplace(owner, std::move(callback));
    if (result.second == false) {
        // the element already exist in the map
        auto& elementIterator = result.first;
        elementIterator->second = callback;
    }
}

void StateClientImpl::UnregisterCallback(const ara::exec::StateClient* owner)
{
    undefinedStateCallbacks_.erase(owner);
}

void StateClientImpl::RegisterForNotification(const ara::core::String& notificationSocketPath)
{
    GetLogger().LogDebug() << "Registering for notification from ExecutionManager";

    NotificationRegistrationRequest request{notificationSocketPath};

    ara::core::String packedRequest;
    PackNotificationRegistrationRequest(request, packedRequest);

    // Send request to EM
    input_.Write(StateClientOperation::kRegisterForNotification, packedRequest.size(), packedRequest.data());
}

void StateClientImpl::UnregisterFromNotification(const ara::core::String& notificationSocketPath)
{
    GetLogger().LogDebug() << "Unregistering from notification from ExecutionManager";

    NotificationRegistrationRequest request{notificationSocketPath};

    ara::core::String packedRequest;
    PackNotificationRegistrationRequest(request, packedRequest);

    // Send request to EM
    input_.Write(StateClientOperation::kUnregisterFromNotification, packedRequest.size(), packedRequest.data());
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
