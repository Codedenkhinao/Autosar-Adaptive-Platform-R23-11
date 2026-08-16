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

#include "ara/exec/internal/state_client_handler.h"
#include "ara/exec/internal/config/machine_manifest.h"
#include "ara/exec/internal/local_socket.h"
#include "ara/exec/internal/logger.h"
#include "ara/exec/internal/serialization.h"

#include "ara/log/logger.h"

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
        = ara::log::CreateLogger("SCH", "StateClientHandler", ara::exec::internal::kLogLevel);
    return logger;
}

}  // namespace

StateClientHandler::StateClientHandler(FunctionGroupHandler& functionGroupHandler,
    ara::core::Vector<ProcessedSetStateRequest>& processedSetStateRequests,
    ProcessCommunicator& processCommunicator,
    StartupState& startupState,
    ProcessedSetStateRequest& startupRequest)
    : processedRequests_(processedSetStateRequests)
    , processCommunicator_(processCommunicator)
    , functionGroupHandler_(functionGroupHandler)
    , startupState_(startupState)
    , startupRequest_(startupRequest)
{ }

void StateClientHandler::ProcessStateClientRequests()
{
    const auto& pollResult = processCommunicator_.PollForStateClientRequests();
    for (const auto& entry : pollResult) {

        const PipeMessage& requestMessage = entry.first;
        std::shared_ptr<Process> requestor = entry.second;
        const ara::core::String packedRequest(requestMessage.data.data(), requestMessage.data.size());

        GetLogger().LogInfo() << "Handling a message from StateClient" << requestor->GetName();

        if (requestor->GetFunctionClusterAffiliation() != kStateManagementFunctionClusterAffiliation) {
            RejectStateClientRequest(requestMessage, requestor);
            continue;
        }

        switch (requestMessage.header.tag) {
        case StateClientOperation::kSetStateRequest: {
            GetLogger().LogInfo() << "Received a SetState request from" << requestor->GetName() << "with pid"
                                  << requestor->GetPid();
            ProcessSetStateRequest(packedRequest, requestor);
            break;
        }
        case StateClientOperation::kGetExecutionErrorRequest: {
            GetLogger().LogInfo() << "Received a GetExecutionError request from" << requestor->GetName() << "with pid"
                                  << requestor->GetPid();
            ProcessGetExecutionErrorRequest(packedRequest, requestor);
            break;
        }
        case StateClientOperation::kRegisterForNotification: {
            GetLogger().LogInfo() << "Received a RegisterForNotification request from" << requestor->GetName()
                                  << "with pid" << requestor->GetPid();
            ProcessRegisterForNotification(packedRequest);
            break;
        }
        case StateClientOperation::kUnregisterFromNotification: {
            GetLogger().LogInfo() << "Received an UnregisterFromNotification request from" << requestor->GetName()
                                  << "with pid" << requestor->GetPid();
            ProcessUnregisterFromNotification(packedRequest);
            break;
        }
        case StateClientOperation::kGetInitialMachineStateTransitionRequest: {
            GetLogger().LogInfo() << "Received a GetInitialMachineStateTransition request from" << requestor->GetName()
                                  << "with pid" << requestor->GetPid();
            if (startupState_ == StartupState::kInProgress) {
                // if the transition is not finished yet, the response will be handled later.
                GetLogger().LogInfo() << "Set Requestor";
                startupRequest_.requestor = requestor;
                return;
            }
            ProcessGetInitialMachineStateTransitionRequest(requestor);
            break;
        }
        default: {
            SendUnknownResponse(requestor);
            break;
        }
        }
    }
}

void StateClientHandler::RejectStateClientRequest(const PipeMessage& requestMessage, std::shared_ptr<Process> requestor)
{
    GetLogger().LogError() << "Rejecting a StateClient request from process" << requestor->GetName()
                           << "which is not a StateManagement process.";
    switch (requestMessage.header.tag) {
    case StateClientOperation::kSetStateRequest: {
        StateClientImpl::SetStateResponse response{
            StateClientImpl::SetStateResponse::Status::kNotInvokedByStateManagement, {}};
        StateClientImpl::SetStateRequest request;
        UnpackSetStateRequest({requestMessage.data.data(), requestMessage.data.size()}, request);
        SendSetStateResponse(requestor, response, request.responseTimeout);
        break;
    }
    case StateClientOperation::kGetInitialMachineStateTransitionRequest: {
        StateClientImpl::GetInitialMachineStateTransitionResponse response{
            StateClientImpl::GetInitialMachineStateTransitionResponse::Status::kNotInvokedByStateManagement};
        SendGetInitialMachineStateTransitionResponse(requestor, response);
        break;
    }
    case StateClientOperation::kGetExecutionErrorRequest: {
        StateClientImpl::GetExecutionErrorResponse response{
            StateClientImpl::GetExecutionErrorResponse::Status::kNotInvokedByStateManagement, {}};
        SendGetExecutionErrorResponse(requestor, response);
        break;
    }
    default: {
        SendUnknownResponse(requestor);
        break;
    }
    }
}

void StateClientHandler::ProcessSetStateRequest(const ara::core::String& packedRequest,
    std::shared_ptr<Process> requestor)
{
    StateClientImpl::SetStateRequest request;
    UnpackSetStateRequest(packedRequest, request);

    if (!IsValidFunctionGroupState(request.change.functionGroupName, request.change.newStateName)) {
        RejectRequestMetaModelError(requestor, request);
        return;
    }

    /// @uptrace{SWS_EM_02554, 0408a8962a9b8198a61b718c296454d17b9e7069}
    if (IsInTransitionToState(request.change.functionGroupName, request.change.newStateName)) {
        RejectRequestAlreadyInTransitionToState(requestor, request);
        return;
    }

    if (IsMachineFGRequestDuringInitialStartup(request)) {
        CancelInitialStartup();
    }

    /// @uptrace{SWS_EM_02298, bd990b9881c06419c1fb9e30ae522112268893eb}
    if (FunctionGroupIsInTransition(request.change.functionGroupName)) {
        CancelStateTransition(request.change.functionGroupName, request);
    }

    if (CheckIfAlreadyInState(request.change)) {
        GetLogger().LogInfo() << "Rejecting SetState request of FunctionGroup" << request.change.functionGroupName
                              << "to state" << request.change.newStateName
                              << "because the FunctionGroup is already in this state.";
        /// @uptrace{SWS_EM_02553, d5dce8ca6e7a37636c6805e7b0c0d9ec839d063f}
        StateClientImpl::SetStateResponse response{StateClientImpl::SetStateResponse::Status::kAlreadyInState, {}};
        SendSetStateResponse(requestor, response, request.responseTimeout);
        return;
    }

    ProcessedSetStateRequest processedRequest{};
    processedRequest.request = request;
    processedRequest.requestor = requestor;
    StartStateTransition(processedRequest);
}

void StateClientHandler::ProcessGetExecutionErrorRequest(const ara::core::String& packedRequest,
    std::shared_ptr<Process> process)
{
    StateClientImpl::GetExecutionErrorRequest request;
    UnpackGetExecutionErrorRequest(packedRequest, request);

    if (!IsValidFunctionGroupState(request.functionGroupName, request.functionGroupStateName)) {
        StateClientImpl::GetExecutionErrorResponse response{
            StateClientImpl::GetExecutionErrorResponse::Status::kMetaModelError, {}};
        SendGetExecutionErrorResponse(process, response);
        return;
    }

    ara::core::Map<ara::core::String, FunctionGroup>& functionGroups = functionGroupHandler_.GetFunctionGroups();
    const auto it = functionGroups.find(request.functionGroupName);
    if (it == functionGroups.cend()) {
        StateClientImpl::GetExecutionErrorResponse response{
            StateClientImpl::GetExecutionErrorResponse::Status::kFailed, {}};
        SendGetExecutionErrorResponse(process, response);
        return;
    }

    const FunctionGroup& functionGroup = it->second;
    if (!functionGroup.IsCurrentStateFailed()) {
        processCommunicator_.ProcessExecutionStateReports();
        ara::core::Vector<ara::core::String> failedFunctionGroups
            = functionGroupHandler_.LookForUnexpectedTerminations(processedRequests_);

        for (ara::core::String failedFunctionGroup : failedFunctionGroups) {
            NotifyUndefinedState(functionGroupHandler_.GetFunctionGroups().at(failedFunctionGroup));
        }
    }

    ara::core::Optional<ExecutionError> executionErrorOptional = functionGroup.GetExecutionError();
    if (!executionErrorOptional) {
        StateClientImpl::GetExecutionErrorResponse response{
            StateClientImpl::GetExecutionErrorResponse::Status::kFailed, {}};
        SendGetExecutionErrorResponse(process, response);
        return;
    }

    StateClientImpl::GetExecutionErrorResponse response{
        StateClientImpl::GetExecutionErrorResponse::Status::kSuccess, *executionErrorOptional};
    SendGetExecutionErrorResponse(process, response);
}

void StateClientHandler::ProcessRegisterForNotification(const ara::core::String& packedRequest)
{
    StateClientImpl::NotificationRegistrationRequest request;
    UnpackNotificationRegistrationRequest(packedRequest, request);

    if (request.notificationSocketPath.empty()) {
        GetLogger().LogError() << "Received invalid RegisterForNotification request.";
        return;
    }
    notifierSocketsPaths_.push_back(request.notificationSocketPath);
}

void StateClientHandler::ProcessUnregisterFromNotification(const ara::core::String& packedRequest)
{
    StateClientImpl::NotificationRegistrationRequest request;
    UnpackNotificationRegistrationRequest(packedRequest, request);
    if (request.notificationSocketPath.empty()) {
        GetLogger().LogError() << "Received invalid UnregisterFromNotification request.";
        return;
    }

    const auto endIt
        = std::remove(notifierSocketsPaths_.begin(), notifierSocketsPaths_.end(), request.notificationSocketPath);
    if (endIt == notifierSocketsPaths_.end()) {
        GetLogger().LogError() << "Invalid UnregisterFromNotification request, the socket path "
                                  "received is not registered.";
        return;
    }
    notifierSocketsPaths_.erase(endIt, notifierSocketsPaths_.end());
}

void StateClientHandler::ProcessGetInitialMachineStateTransitionRequest(std::shared_ptr<Process> requestor)
{
    StateClientImpl::GetInitialMachineStateTransitionResponse response;
    switch (startupState_) {
    case StartupState::kSuccessful:
        response.status = StateClientImpl::GetInitialMachineStateTransitionResponse::Status::kSuccess;
        break;
    case StartupState::kCancelled:
        response.status = StateClientImpl::GetInitialMachineStateTransitionResponse::Status::kCancelled;
        break;
    case StartupState::kFailed:
        response.status = StateClientImpl::GetInitialMachineStateTransitionResponse::Status::kFailed;
        break;
    default:
        return;
    }
    GetLogger().LogInfo() << "Sending a GetInitialMachineStateTransition response";
    SendGetInitialMachineStateTransitionResponse(requestor, response);
}

bool StateClientHandler::IsInTransitionToState(const ara::core::String& functionGroup,
    const ara::core::String& functionGroupState)
{
    auto it = std::find_if(processedRequests_.cbegin(),
        processedRequests_.cend(),
        [&functionGroup, &functionGroupState](const ProcessedSetStateRequest& processedRequest) {
            return functionGroup == processedRequest.request.change.functionGroupName
                && functionGroupState == processedRequest.request.change.newStateName;
        });
    return it != processedRequests_.end();
}

bool StateClientHandler::IsValidFunctionGroupState(const ara::core::String& functionGroup,
    const ara::core::String& functionGroupState)
{
    ara::core::Map<ara::core::String, FunctionGroup>& functionGroups = functionGroupHandler_.GetFunctionGroups();
    const auto it = functionGroups.find(functionGroup);
    if (it != functionGroups.cend()) {
        ara::core::Vector<config::State> functionGroupStates = it->second.GetAllStates();
        if (functionGroupStates.cend()
            != std::find_if(functionGroupStates.cbegin(),
                functionGroupStates.cend(),
                [functionGroupState](config::State state) { return state.GetName() == functionGroupState; })) {
            return true;
        }
    }
    return false;
}

bool StateClientHandler::IsMachineFGRequestDuringInitialStartup(const StateClientImpl::SetStateRequest request)
{
    bool isMachineFGRequest = request.change.functionGroupName == kMachineFunctionGroupName;
    bool duringStartup = startupState_ == StartupState::kInProgress;
    return isMachineFGRequest && duringStartup;
}

bool StateClientHandler::FunctionGroupIsInTransition(const ara::core::String& functionGroup)
{
    auto it = std::find_if(processedRequests_.cbegin(),
        processedRequests_.cend(),
        [&functionGroup](const ProcessedSetStateRequest& processedRequest) {
            return functionGroup == processedRequest.request.change.functionGroupName;
        });
    return it != processedRequests_.end();
}

void StateClientHandler::RejectRequestAlreadyInTransitionToState(std::shared_ptr<Process> requestor,
    const StateClientImpl::SetStateRequest& request)
{
    GetLogger().LogInfo() << "Rejecting SetState request of FunctionGroup" << request.change.functionGroupName
                          << "to state" << request.change.newStateName << "because the transition is already ongoing.";
    StateClientImpl::SetStateResponse response{StateClientImpl::SetStateResponse::kAlreadyInTransitionToSameState, {}};
    SendSetStateResponse(requestor, response, request.responseTimeout);
    return;
}

void StateClientHandler::RejectRequestMetaModelError(std::shared_ptr<Process> requestor,
    const StateClientImpl::SetStateRequest& request)
{
    GetLogger().LogInfo() << "Rejecting SetState request of FunctionGroup" << request.change.functionGroupName
                          << "to state" << request.change.newStateName
                          << "because there was no corresponding configuration found in the manifest.";
    StateClientImpl::SetStateResponse response{StateClientImpl::SetStateResponse::kMetaModelError, {}};
    SendSetStateResponse(requestor, response, request.responseTimeout);
    return;
}

void StateClientHandler::CancelInitialStartup()
{
    auto isStartupRequest = [](const ProcessedSetStateRequest temp) {
        return temp.request.change.functionGroupName == kMachineFunctionGroupName
            && temp.request.change.newStateName == config::kStateMachineStartup;
    };
    auto startupRequest = std::find_if(processedRequests_.begin(), processedRequests_.end(), isStartupRequest);
    if (startupRequest != processedRequests_.end()) {
        processedRequests_.erase(startupRequest);
    }
    startupState_ = StartupState::kCancelled;
}

void StateClientHandler::CancelStateTransition(const ara::core::String& functionGroup,
    const StateClientImpl::SetStateRequest& newRequest)
{
    auto it = std::find_if(processedRequests_.cbegin(),
        processedRequests_.cend(),
        [&functionGroup](const ProcessedSetStateRequest& processedRequest) {
            return functionGroup == processedRequest.request.change.functionGroupName;
        });
    if (it != processedRequests_.end()) {
        GetLogger().LogInfo() << "Cancelling transition of FunctionGroup" << (*it).request.change.functionGroupName
                              << "to state" << (*it).request.change.newStateName << "because of newer request to state"
                              << newRequest.change.newStateName;
        StateClientImpl::SetStateResponse response{StateClientImpl::SetStateResponse::Status::kCancelled, {}};
        SendSetStateResponse((*it).requestor, response, newRequest.responseTimeout);
        processedRequests_.erase(it);
    }
}

bool StateClientHandler::CheckIfAlreadyInState(const StateClientImpl::StateChange& stateChange)
{
    return functionGroupHandler_.IsInState(stateChange.functionGroupName, stateChange.newStateName);
}

void StateClientHandler::SendGetExecutionErrorResponse(std::shared_ptr<Process> process,
    const StateClientImpl::GetExecutionErrorResponse& response)
{
    ara::core::String packedResponse;

    PackGetExecutionErrorResponse(response, packedResponse);

    PipeMessage message{
        {StateClientOperation::kGetExecutionErrorResponse, static_cast<std::uint32_t>(packedResponse.size())}, {}};

    message.data.reserve(packedResponse.size());
    message.data.insert(message.data.cbegin(), packedResponse.cbegin(), packedResponse.cend());
    process->SendMessageToStateClient(std::move(message));
}

void StateClientHandler::SendSetStateResponse(std::shared_ptr<Process> process,
    const StateClientImpl::SetStateResponse& response,
    std::chrono::time_point<std::chrono::steady_clock> responseTimeout)
{
    ara::core::String packedResponse;
    PackSetStateResponse(response, packedResponse);

    PipeMessage message{
        {StateClientOperation::kSetStateResponse, static_cast<std::uint32_t>(packedResponse.size())}, {}};

    message.data.reserve(packedResponse.size());
    message.data.insert(message.data.cbegin(), packedResponse.cbegin(), packedResponse.cend());

    if (std::chrono::steady_clock::now() < responseTimeout) {
        process->SendMessageToStateClient(std::move(message));
    }
}

void StateClientHandler::SendGetInitialMachineStateTransitionResponse(std::shared_ptr<Process> requestor,
    const StateClientImpl::GetInitialMachineStateTransitionResponse& response)
{
    ara::core::String packedData;
    PackGetInitialMachineStateTransitionResponse(response, packedData);

    PipeMessage message{{StateClientOperation::kGetInitialMachineStateTransitionResponse,
                            static_cast<std::uint32_t>(packedData.size())},
        {}};
    message.data.reserve(packedData.size());
    message.data.insert(message.data.begin(), packedData.begin(), packedData.end());
    requestor->SendMessageToStateClient(std::move(message));
}

void StateClientHandler::StartStateTransition(ProcessedSetStateRequest& stateRequest)
{
    processedRequests_.emplace_back(stateRequest);
}

void StateClientHandler::SendUnknownResponse(std::shared_ptr<Process> requestor)
{
    GetLogger().LogError() << "Received an invalid StateClient request!";

    PipeMessage message{{StateClientOperation::kUnknownResponse, 0}, {}};
    requestor->SendMessageToStateClient(std::move(message));
}

void StateClientHandler::NotifyUndefinedState(const FunctionGroup& functionGroup)
{
    const ara::core::Optional<ara::exec::ExecutionError> executionError = functionGroup.GetExecutionError();
    if (!executionError) {
        GetLogger().LogError() << "State of FunctionGroup" << functionGroup.GetName()
                               << "incorrectly recognized as Undefined Function Group State.";
        return;
    }

    StateClientImpl::UpdateStateNotification notification{functionGroup.GetName(), *executionError};

    ara::core::String packedNotification;
    PackUpdateStateNotification(notification, packedNotification);

    GetLogger().LogInfo() << "Notifying StateClient about Undefined State in Function Group" << functionGroup.GetName();
    const std::uint32_t messageTag = static_cast<std::uint32_t>(StateClientOperation::kUpdateStateNotification);
    const ara::core::String message(std::to_string(messageTag) + packedNotification);

    std::for_each(
        notifierSocketsPaths_.cbegin(), notifierSocketsPaths_.cend(), [&message](const ara::core::String& path) {
            LocalSocket localSocket(path);
            localSocket.Send(message);
        });
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
