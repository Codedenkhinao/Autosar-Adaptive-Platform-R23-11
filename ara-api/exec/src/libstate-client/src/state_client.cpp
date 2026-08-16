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

#include "ara/exec/state_client.h"
#include "ara/exec/function_group_state.h"
#include "ara/exec/exec_error_domain.h"
#include "ara/exec/internal/task_queue.h"
#include "ara/exec/internal/state_client_impl.h"
#include "ara/exec/internal/meta_model_identifier_check.h"

#include "ara/core/promise.h"
#include "ara/log/logger.h"

namespace ara
{
namespace exec
{

namespace
{

ara::exec::internal::StateClientImpl& GetStateClientImpl();

ara::exec::internal::TaskQueue& GetTaskQueue();

/// @brief Internal function responsible for the actual state change request sending and response receiving.
///
/// @param[in] state the FunctionGroupState that is requested.
/// @param[in, out] promise the Promise to be filled and returned.
void SetStateFunc(const FunctionGroupState& state, ara::core::Promise<void>& promise);

void GetInitialMachineStateFunc(ara::core::Promise<void>& promise);

ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("SCIM", "State Client implementation", ara::log::LogLevel::kInfo);
    return logger;
}
}  // namespace

StateClient::StateClient(std::function<void(const ExecutionErrorEvent&)> undefinedStateCallback) noexcept
{
    GetStateClientImpl().RegisterCallback(std::move(undefinedStateCallback), this);
}

StateClient::~StateClient() noexcept
{
    GetStateClientImpl().UnregisterCallback(this);
}

ara::core::Future<void> StateClient::SetState(const FunctionGroupState& state) const noexcept
{
    ara::core::Promise<void> promise;
    ara::core::Future<void> future = promise.get_future();

    ara::exec::internal::TaskQueue::Task task{std::bind(SetStateFunc, FunctionGroupState{state}, std::move(promise))};

    GetTaskQueue().AddNewTask(std::move(task));

    return future;
}

ara::core::Future<void> StateClient::GetInitialMachineStateTransitionResult() const noexcept
{
    ara::core::Promise<void> promise;
    ara::core::Future<void> future = promise.get_future();

    ara::exec::internal::TaskQueue::Task task{std::bind(GetInitialMachineStateFunc, std::move(promise))};

    GetTaskQueue().AddNewTask(std::move(task));

    return future;
}

ara::core::Result<ExecutionErrorEvent> StateClient::GetExecutionError(
    const ara::exec::FunctionGroupState& functionGroupState) noexcept
{
    ara::exec::internal::StateClientImpl::GetExecutionErrorRequest request;
    request.functionGroupName = functionGroupState.GetFunctionGroup();
    request.functionGroupStateName = functionGroupState.GetFunctionGroupState();

    constexpr std::chrono::seconds kTimeout(10);
    ara::exec::internal::StateClientImpl::GetExecutionErrorResponse response;

    GetStateClientImpl().GetExecutionError(request, kTimeout, response);

    ara::core::Result<ExecutionError> executionErrorResult{ExecErrc::kFailed};

    switch (response.status) {
    case internal::StateClientImpl::GetExecutionErrorResponse::kSuccess:
        GetLogger().LogInfo() << "Successfully got the ExecutionError.";
        executionErrorResult.FromValue(response.executionError);
        break;

    case internal::StateClientImpl::GetExecutionErrorResponse::kFailed:
        GetLogger().LogError() << "Obtaining the ExecutionError failed.";
        executionErrorResult.FromError(ExecErrc::kFailed);
        break;

    case internal::StateClientImpl::GetExecutionErrorResponse::kMetaModelError:
        GetLogger().LogError() << "StateClient received negative GetExecutionError: kMetaModelError.";
        executionErrorResult.FromError(ExecErrc::kMetaModelError);
        break;

    case internal::StateClientImpl::GetExecutionErrorResponse::kCommunicationError:
        GetLogger().LogError()
            << "StateClient could not reach the EM to execute GetExecutionError: kCommunicationError.";
        executionErrorResult.FromError(ExecErrc::kCommunicationError);
        break;

    /// @uptrace{SWS_EM_02297, 03baa7ffde6205ececa5953adf93753d9dc19022}
    case internal::StateClientImpl::GetExecutionErrorResponse::kNotInvokedByStateManagement:
        ara::core::Abort("StateClient::GetExecutionError was invoked by a non-StateManagement application.");
        break;

    default:
        GetLogger().LogError() << "No ExecutionError was obtained.";
        executionErrorResult.FromError(ExecErrc::kFailed);
        break;
    }

    if (executionErrorResult.HasValue()) {
        return ara::core::Result<ExecutionErrorEvent>::FromValue(
            ExecutionErrorEvent{executionErrorResult.Value(), functionGroupState.GetFunctionGroup()});
    } else {
        return ara::core::Result<ExecutionErrorEvent>::FromError(executionErrorResult.Error());
    }
}

namespace
{

ara::exec::internal::StateClientImpl& GetStateClientImpl()
{
    static ::ara::exec::internal::StateClientImpl stateClientImpl;

    return stateClientImpl;
}

ara::exec::internal::TaskQueue& GetTaskQueue()
{
    static ::ara::exec::internal::TaskQueue taskQueue;

    return taskQueue;
}

void SetStateFunc(const FunctionGroupState& state, ara::core::Promise<void>& promise)
{
    // SetState may take 12-15 seconds and longer, 30 s timeout should be enough;
    // follow-up ticket: AR-108510
    constexpr std::chrono::seconds kTimeout(30);

    ara::exec::internal::StateClientImpl::SetStateResponse response;

    GetStateClientImpl().SetState(state, kTimeout, response);

    switch (response.status) {
    case ara::exec::internal::StateClientImpl::SetStateResponse::kSuccess:
    case ara::exec::internal::StateClientImpl::SetStateResponse::kAccepted:
        GetLogger().LogInfo() << "StateClient received successful SetState response.";
        promise.set_value();
        break;

    case ara::exec::internal::StateClientImpl::SetStateResponse::kTimeout:
        GetLogger().LogError() << "StateClient received negative SetStateResponse::kTimeout.";
        promise.SetError(ara::exec::ExecErrc::kCommunicationError);
        break;

    case ara::exec::internal::StateClientImpl::SetStateResponse::kIgnored:
        GetLogger().LogError() << "StateClient received negative SetStateResponse::kIgnored.";
        promise.SetError(ara::exec::ExecErrc::kInvalidTransition);
        break;

    case ara::exec::internal::StateClientImpl::SetStateResponse::kFailed:
        GetLogger().LogError() << "StateClient received negative SetStateResponse::kFailed.";
        promise.SetError(ara::exec::ExecErrc::kFailed);
        break;

    case ara::exec::internal::StateClientImpl::SetStateResponse::kUnexpectedTerminationOnEnter:
        GetLogger().LogError() << "StateClient received negative SetStateResponse::kUnexpectedTerminationOnEnter.";
        promise.SetError(ExecErrc::kFailedUnexpectedTerminationOnEnter);
        break;

    case ara::exec::internal::StateClientImpl::SetStateResponse::kInvalid:
        GetLogger().LogError() << "StateClient received negative SetStateResponse::kInvalid.";
        promise.SetError(ara::exec::ExecErrc::kInvalidTransition);
        break;

    /// @uptrace{SWS_EM_02297, 03baa7ffde6205ececa5953adf93753d9dc19022}
    case ara::exec::internal::StateClientImpl::SetStateResponse::kNotInvokedByStateManagement:
        ara::core::Abort("StateClient::SetState invoked by a non-StateManagement application.");
        break;

    case ara::exec::internal::StateClientImpl::SetStateResponse::kCancelled:
        GetLogger().LogError() << "SetStateResponse::kCancelled";
        promise.SetError(ara::exec::ExecErrc::kCancelled);
        break;

    case ara::exec::internal::StateClientImpl::SetStateResponse::kAlreadyInTransitionToSameState:
        GetLogger().LogError() << "StateClient received negative SetStateResponse::kAlreadyInTransitionToSameState.";
        promise.SetError(ara::exec::ExecErrc::kInTransitionToSameState);
        break;

    case ara::exec::internal::StateClientImpl::SetStateResponse::kAlreadyInState:
        GetLogger().LogError() << "StateClient received negative SetStateResponse::kAlreadyInState.";
        promise.SetError(ara::exec::ExecErrc::kAlreadyInState);
        break;

    case ara::exec::internal::StateClientImpl::SetStateResponse::kMetaModelError:
        GetLogger().LogError() << "StateClient received negative SetStateResponse: kMetaModelError.";
        promise.SetError(ara::exec::ExecErrc::kMetaModelError);
        break;

    case ara::exec::internal::StateClientImpl::SetStateResponse::kIntegrityOrAuthenticityCheckFailed:
        GetLogger().LogError()
            << "integrity or authenticity check failed during state transition: kIntegrityOrAuthenticityCheckFailed.";
        promise.SetError(ara::exec::ExecErrc::kIntegrityOrAuthenticityCheckFailed);
        break;

    default:
        GetLogger().LogError() << "StateClient received negative SetStateResponse::kGeneralError.";
        promise.SetError(ara::exec::ExecErrc::kGeneralError);
        break;
    }
}

void GetInitialMachineStateFunc(ara::core::Promise<void>& promise)
{
    static const std::chrono::seconds kTimeout(10);

    ara::exec::internal::StateClientImpl::GetInitialMachineStateTransitionResponse response;

    GetStateClientImpl().GetInitialMachineStateTransition(kTimeout, response);

    switch (response.status) {
    case ara::exec::internal::StateClientImpl::GetInitialMachineStateTransitionResponse::kSuccess:
        promise.set_value();
        break;

    case ara::exec::internal::StateClientImpl::GetInitialMachineStateTransitionResponse::kFailed:
        promise.SetError(ara::exec::ExecErrc::kFailed);
        break;

    /// @uptrace{SWS_EM_02297, 03baa7ffde6205ececa5953adf93753d9dc19022}
    case ara::exec::internal::StateClientImpl::GetInitialMachineStateTransitionResponse::kNotInvokedByStateManagement:
        ara::core::Abort(
            "StateClient::GetInitialMachineStateTransitionResult invoked by non-StateManagement application.");
        break;

    case ara::exec::internal::StateClientImpl::GetInitialMachineStateTransitionResponse::kCommunication:
    case ara::exec::internal::StateClientImpl::GetInitialMachineStateTransitionResponse::kTimeout:
        promise.SetError(ara::exec::ExecErrc::kCommunicationError);
        break;

    case ara::exec::internal::StateClientImpl::GetInitialMachineStateTransitionResponse::kCancelled:
        promise.SetError(ara::exec::ExecErrc::kCancelled);
        break;

    default:
        promise.SetError(ara::exec::ExecErrc::kGeneralError);
    }
}

}  // namespace
}  // namespace exec
}  // namespace ara
