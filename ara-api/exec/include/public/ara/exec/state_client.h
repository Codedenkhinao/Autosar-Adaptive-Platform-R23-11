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
#ifndef ARA_EXEC_STATE_CLIENT_H_
#define ARA_EXEC_STATE_CLIENT_H_

#include "ara/exec/execution_error_event.h"
#include "ara/exec/function_group_state.h"
#include "ara/core/result.h"
#include "ara/core/future.h"
#include "ara/core/string.h"

#include <functional>

namespace ara
{
namespace exec
{

///
/// @brief Class implements State Client.
///
/// Class representing connection to Execution Management that is used
/// to request Function Group state transitions (or other operations).
///
/// @note StateClient opens communication channel to Execution Management (e.g. POSIX FIFO). Each
///       Process that intends to perform state management, shall create an instance of this class and it
///       shall have rights to use it.
///
/// @uptrace{SWS_EM_02275, 6adbdba88828d80d6dfce8338883d20991d687db}
///
class StateClient final
{
public:
    ///
    /// @brief Constructor that creates State Client instance.
    ///
    /// Registers given callback which is called in case a Function Group changes its state unexpectedly to an Undefined
    /// Function Group State.
    ///
    /// @param undefinedStateCallback - callback to be invoked by StateClient library if a FunctionGroup changes its
    /// state unexpectedly to an Undefined Function Group State, i.e. without previous request by SetState(). The
    /// affected FunctionGroup and ExecutionError is provided as an argument to the callback in form of
    /// ExecutionErrorEvent.
    ///
    /// @uptrace{SWS_EM_02276, c8dc4e7f7051d5cfcf9a5ad4c247fed83009c044}
    ///
    explicit StateClient(std::function<void(const ExecutionErrorEvent&)> undefinedStateCallback) noexcept;

    ///
    /// @brief Destructor of the State Client instance.
    ///
    /// @uptrace{SWS_EM_02277, cce1f781bc5813b0c0924546cf8ecb767ccf5d82}
    ///
    ~StateClient() noexcept;

    StateClient(const StateClient&) = delete;
    StateClient(StateClient&&) = delete;
    StateClient& operator=(const StateClient&) = delete;
    StateClient& operator=(StateClient&&) = delete;

    ///
    /// @brief Request state transition for a single Function Group.
    ///
    /// This method will request Execution Management to perform state transition and return
    /// immediately. Returned ara::core::Future can be used to determine result of requested
    /// transition.
    ///
    /// @param state - representing meta-model definition of a state inside a specific
    ///                Ref{Function Group}. Execution Management will perform state transition
    ///                from the current state to the state identified by this parameter.
    ///
    /// @returns void if requested transition is successful, otherwise it returns ExecErrorDomain error.
    /// @retval ExecErrc::kCancelled - if transition to the requested Function Group state was cancelled
    ///                                by a newer request.
    /// @retval ExecErrc::kFailed - if transition to the requested Function Group state failed.
    /// @retval ExecErrc::kFailedUnexpectedTerminationOnEnter - if Unexpected Termination in Process of target Function
    /// Group State happened.
    /// @retval ExecErrc::kCommunicationError - if StateClient can't communicate with
    ///                                         Execution Management (e.g. IPC link is down).
    /// @retval ExecErrc::kInvalidTransition - if transition to the requested state is prohibited (e.g. Off state for
    /// MachineFG) or the requested Function Group State is invalid (e.g. does not exist anymore after a software
    /// update).
    /// @retval ExecErrc::kGeneralError - if any other error occurs.
    /// @retval ExecErrc::kMetaModelError - The given Function Group State couldn't be found in the Processed Manifest.
    /// @retval ExecErrc::kAlreadyInState - if the FunctionGroup is already in the requested
    /// @retval ExecErrc::kInTransitionToSameState - if a transition to the requested state is already ongoing
    /// @retval ExecErrc::kIntegrityOrAuthenticityCheckFailed - if an integrity or authenticity check failed during
    /// state transition. - not implemented
    ///
    /// @uptrace{SWS_EM_02278, 29a7a4b7dcb235730f50a8956020ea5b7a50e48b}
    ///
    ara::core::Future<void> SetState(const FunctionGroupState& state) const noexcept;

    ///
    /// @brief Method to retrieve result of Machine State initial transition to Startup state.
    ///
    /// @returns void if requested transition is successful, otherwise it returns ExecErrorDomain error.
    /// @retval ExecErrc::kCancelled - if transition to the requested Function Group state was cancelled
    ///                                by a newer request.
    /// @retval ExecErrc::kFailed - if transition to the requested Function Group state failed.
    /// @retval ExecErrc::kCommunicationError - if StateClient can't communicate with
    ///                                         Execution Management (e.g. IPC link is down).
    /// @retval ExecErrc::kGeneralError - if any other error occurs.
    ///
    /// @uptrace{SWS_EM_02279, 86c9e8cc1e19a6e81faadbb18d07452a8e3a514d}
    ///
    ara::core::Future<void> GetInitialMachineStateTransitionResult() const noexcept;

    ///
    /// @brief Returns the execution error which changed the Function Group of the given Function Group State to an
    /// Undefined FunctionGroup State. This function will return with error and will not return an ExecutionErrorEvent
    /// object, if the Function Group is in a defined Function Group state again.
    ///
    /// @param[in] functionGroup - Function Group State of interest.
    /// @returns The execution error which changed the Function Group of the given FunctionGroupState to an Undefined
    /// Function GroupState.
    /// @retval ExecErrc::kFailed - The Function Group of the given Function Group State is not in an Undefined Function
    /// Group State.
    /// @retval ExecErrc::kCommunicationError - if StateClient can't communicate with Execution Management (e.g. IPC
    /// link is down)
    /// @retval ExecErrc::kMetaModelError - The given Function Group State couldn't be found in the Processed Manifest.
    ///
    /// @uptrace{SWS_EM_02542, 14c1fe84e4afa2dcc444651e02e60feb333eb1f1}
    ///
    ara::core::Result<ExecutionErrorEvent> GetExecutionError(
        const ara::exec::FunctionGroupState& functionGroupState) noexcept;
};

}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_STATE_CLIENT_H_
