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

/// @file State Client API provides the functionality for a SM to report EM to change FG's states.
#ifndef ARA_EXEC_STATE_CLIENT_IMPL_H_
#define ARA_EXEC_STATE_CLIENT_IMPL_H_

#include "ara/exec/execution_error_event.h"
#include "ara/exec/function_group_state.h"
#include "ara/exec/internal/constant.h"
#include "ara/exec/internal/pipe_read_end.h"
#include "ara/exec/internal/pipe_write_end.h"

#include "ara/core/map.h"
#include "ara/core/optional.h"
#include "ara/core/string.h"
#include "ara/core/vector.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <string>
#include <thread>

namespace ara
{
namespace exec
{

class StateClient;

namespace internal
{
/// @brief Internal class to implement communication between EM and SM
///
/// This class establishes bidirectional communication channel for data exchange with Execution Manager:
/// It opens the State pipe of the Execution Manager for sending requests.
/// The pipe is available at /usr/run/ara-exec/sysstate-server-fifo.
/// It opens its own input pipe to receive responses from Execution Manager
///
class StateClientImpl final
{
public:
    /// @brief Constructor that creates the Machine State Client instance.
    ///
    /// This method throws OpenPipeExeception in case the pipe open function fails
    StateClientImpl();

    /// @brief Destructor of Machine State Client instance.
    ~StateClientImpl();

    /// @brief GetExecutionErrorRequest structure.
    struct GetExecutionErrorRequest
    {
        ara::core::String functionGroupName;

        ara::core::String functionGroupStateName;
    };

    /// @brief The GetInitialMachineStateTransitionResponse struct.
    struct GetInitialMachineStateTransitionResponse
    {
        /// @brief Status enum.
        enum Status : std::uint8_t
        {
            kSuccess,  ///< Initial transition was successful.
            kFailed,  ///< Initial transition was not successful.
            kNotInvokedByStateManagement,  ///< Requesting application is not State Management.
            kCommunication,  ///< Error in sending request message.
            kTimeout,  ///< Timeout occurred.
            kCancelled  ///< Cancelled Startup State.
        };

        /// @brief status of the request.
        Status status;
    };

    /// @brief Check whether initial transition to MachineFG state Startup was successful.
    /// @param[in] timeout Timeout.
    /// @param[in, out] response The received response.
    void GetInitialMachineStateTransition(const std::chrono::nanoseconds& timeout,
        GetInitialMachineStateTransitionResponse& response) noexcept;

    /// @brief State Change request status.
    enum StateChangeStatus : std::uint32_t
    {
        /// @brief The specified Function Group was successfully switched to the specified state.
        kSuccess,

        /// @brief The request execution failed because one or more processes.
        kFailed,

        /// @brief The request execution failed because of at least one Unexpected Termination.
        kUnexpectedTerminationOnEnter,

        /// @brief The request execution failed because the transition has not finished in a specified time.
        kTimeout
    };

    /// @brief The StateChange struct keeps information about a particular state-change request
    struct StateChange
    {
        ara::core::String functionGroupName;
        ara::core::String newStateName;
    };

    /// @brief The SetStateRequest struct for requesting to particular Function Groups.
    struct SetStateRequest
    {
        StateChange change;

        /// @brief After the timepoint, StateClient will not handle response for the request
        std::chrono::time_point<std::chrono::steady_clock> responseTimeout;
    };

    /// @brief The SetStateResult struct keeps results of SetState.
    struct SetStateResponse
    {
        enum Status : std::uint32_t
        {
            /// @brief The request was successfully executed. All function groups reached their target states.
            kSuccess,

            /// @brief The request was accepted and is being executed.
            ///
            /// @note This status is used only for the system Shutdown and sytem Restart states.
            kAccepted,

            /// @brief One or more errors occured. requestResults contains detailed information.
            kFailed,

            /// @brief State could not be set as Unexpected Termination during start occurred.
            kUnexpectedTerminationOnEnter,

            /// @brief One or more timeouts occured. requestResults contains detailed information.
            kTimeout,

            /// @brief The request was ignored because another request is in progress.
            kIgnored,

            /// @brief The request is invalid and gets rejected.
            kInvalid,

            /// @brief The request was invoked by a non-StateManagement application.
            kNotInvokedByStateManagement,

            /// @brief The request is cancelled because of a newer request.
            kCancelled,

            /// @brief The FunctionGroup is already in transition to the requested state.
            kAlreadyInTransitionToSameState,

            /// @brief The FunctionGroup is already in the requested state.
            kAlreadyInState,

            /// @brief The FunctionGroup with the given state couldn't be found in the processed manifest.
            kMetaModelError,

            /// @brief  integrity or authenticity check failed during state transition.
            kIntegrityOrAuthenticityCheckFailed
        };

        /// @brief Total result of execution SetState
        Status status;

        /// @brief Per-request result
        StateChangeStatus requestResult;
    };

    /// @brief Sets the new state in Execution Manager.
    ///
    /// The method waits till the EM changes and confirms the new states or the timeout occurs
    ///
    /// @param state - Requested Function Group State
    /// @param timeout - time to wait for EM response
    /// @param response[in,out] - reference to a structure which will contain results of execution
    ///
    void SetState(const FunctionGroupState& state, const std::chrono::nanoseconds& timeout, SetStateResponse& response);

    /// @brief Response for GetExecutionError request
    struct GetExecutionErrorResponse
    {
        enum Status : std::uint32_t
        {
            /// @brief GetExecutionError call was successfully processed.
            kSuccess,

            /// @brief GetExecutionError call was not successful (e. g. FG is not in Undefined state).
            kFailed,

            /// @brief Operation invoked by non-StateManagement application.
            kNotInvokedByStateManagement,

            /// @brief The FunctionGroup with the given state couldn't be found in the processed manifest.
            kMetaModelError,

            /// @brief The StateClient can't communicate with Execution Management (e.g. IPC link is down)
            kCommunicationError
        };

        Status status;

        ara::exec::ExecutionError executionError;
    };

    /// @brief Gets the execution error which changed the given Function Group to an Undefined Function Group
    ///
    /// @param request [in]  - a Function Group identifier
    /// @param timeout [in] - time to wait for EM response
    /// @param response [out] - reference to a structure which will contain results of execution
    ///
    void GetExecutionError(const GetExecutionErrorRequest& request,
        const std::chrono::nanoseconds& timeout,
        GetExecutionErrorResponse& response);

    /// @brief The UpdateStateNotification struct keeps information about a failed function group and execution error
    /// that caused the failure
    struct UpdateStateNotification
    {
        ara::core::String functionGroupName;
        ara::exec::ExecutionError executionError;
    };

    using UndefinedStateCb = std::function<void(const ara::exec::ExecutionErrorEvent&)>;

    /// @brief Registers a callback to be called when undefined state of a FG is detected
    ///
    /// Adds the callback to a "list" of functions called when a FunctionGroup changes its state to an Undefined
    /// Function Group State while "normal operating" (when there is no any transition request for the FG).
    ///
    /// @param undefinedStateCallback - callback to be invoked
    /// @param owner - StateClient object that registers the callback
    ///
    void RegisterCallback(UndefinedStateCb&& callback, const ara::exec::StateClient* owner);

    /// @brief Unregisters a registered callback
    ///
    /// The method removes a callback registered by its owner from a "list" of functions invoked when a FunctionGroup
    /// changes its state to an Undefined Function Group State.
    ///
    /// @param owner - StateClient object that registered a callback
    ///
    void UnregisterCallback(const ara::exec::StateClient* owner);

    /// @brief The NotificationRegistrationRequest struct keeps information about a path of a local socket that shall be
    /// used for notification about detected undefined state of a FG
    struct NotificationRegistrationRequest
    {
        ara::core::String notificationSocketPath;
    };

private:
    ara::core::Future<std::string> GetResponse(StateClientOperation expectedResponseType,
        const ara::core::String& operationName);

    /// @brief Send request to EM to be notified about undefined state of a FG
    ///
    /// @param notificationSocketPath -  a path of a local socket to be used for notification about detected undefined
    /// state of a FG
    ///
    void RegisterForNotification(const ara::core::String& notificationSocketPath);

    /// @brief Send request to EM to cancel previous request for being notified about undefined state of a FG
    ///
    /// @param notificationSocketPath - a path of a local socket registered for notification about detected undefined
    /// state of a FG
    ///
    void UnregisterFromNotification(const ara::core::String& notificationSocketPath);

    /// @brief A function for a thread that listens to a pipe to Execution Manager to detect information about
    /// occurrence of a transition of a function group to undefined state
    void DetectorThreadFunc();

    /// @brief A handler for notification about undefined state of a function group
    ///
    /// @param notification [in] - identifier of failed FG and execution error that caused the failure
    ///
    void HandleUndefinedState(const UpdateStateNotification& notification);

    ara::core::Map<const ara::exec::StateClient*, UndefinedStateCb> undefinedStateCallbacks_;

    ara::exec::internal::PipeInput input_;
    ara::exec::internal::PipeOutput output_;
    std::thread undefinedStateDetector_;
    std::atomic_bool keepCheckingUndefinedState_ = {true};
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_STATE_CLIENT_IMPL_H_
