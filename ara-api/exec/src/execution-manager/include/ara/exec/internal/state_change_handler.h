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

#ifndef ARA_EXEC_INTERNAL_STATE_CHANGE_HANDLER_H_
#define ARA_EXEC_INTERNAL_STATE_CHANGE_HANDLER_H_

#include "ara/exec/internal/function_group_handler.h"
#include "ara/exec/internal/state_client_impl.h"
#include "ara/exec/internal/processed_set_state_request.h"
#include "ara/exec/internal/process_communicator.h"

namespace ara
{
namespace exec
{
namespace internal
{

class StateChangeHandler final
{
public:
    /// @brief Constructor of StateChangeHandler instance.
    ///
    /// @param functionGroups A map of all FunctionGroups. Is owned by the ExecutionManager instance.
    /// @param executedProcesses A set of all Processes that are executed. Is owned by the
    /// ExecutionManager instance.
    /// @param processCommunicator Handles the communication with the POSIX processes.
    StateChangeHandler(FunctionGroupHandler& functionGroupHandler,
        std::set<std::shared_ptr<Process>>& executedProcesses,
        ProcessCommunicator& processCommunicator);

    /// @brief SetState switches the state of a FunctionGroup.
    /// @details The function can be called multiple times for the same state change.
    ///
    /// @param processedRequest The request to process.
    ///
    /// @returns An optional result of the requested transition. The optional is empty if the transition is not
    /// completed yet.
    ara::core::Optional<ara::exec::internal::StateClientImpl::SetStateResponse> SetState(
        ProcessedSetStateRequest& processedRequest);

    /// @brief SetCompleteState switches the state of a FunctionGroup. It blocks until the switch is done
    ///
    /// @param processedRequest The request with all requested state changes to process.
    ///
    /// @returns The result of the requested transitions.
    ara::exec::internal::StateClientImpl::SetStateResponse::Status SetCompleteState(
        ProcessedSetStateRequest& processedRequest);

private:
    /// @brief Starts the specified Processes.
    /// @details The function can be called multiple times for starting the same Processes.
    ///
    /// @param processes The processes to start.
    /// @param processedRequest The processed request that needs the given Process to start.
    ///
    /// @returns True if the start of the given Processes finished.
    bool Execute(ara::core::Vector<std::shared_ptr<Process>>& processes, ProcessedSetStateRequest& processedRequest);

    /// @brief Terminates the specified Processes.
    /// @details The function can be called multiple times for terminating the same Processes.
    ///
    /// @param processes The Processes to terminate.
    /// @param processedRequest The request that issued the termination request.
    ///
    /// @returns A boolean to indicate if all Processes terminated.
    bool Terminate(ara::core::Vector<std::shared_ptr<Process>>& processes, ProcessedSetStateRequest& processedRequest);

    /// @brief Calculates which processes need to be started and terminated for a transition to the FunctionGroupState.
    ///
    /// @param functionGroup The FunctionGroup of the transition.
    /// @param state The new state.
    ///
    /// @returns The calculated transition changes.
    TransitionChanges CalculateTransitions(const FunctionGroup* functionGroup, const ara::core::String& state);

    /// @brief Checks if any running processes terminated.
    void CheckProcessTerminations();

    /// @brief RemoveTerminatedProcesses removes terminated processes from executedProcesses
    void RemoveTerminatedProcesses();

    /// @brief All executed processes. The ExecutionManager instance has the ownership of the set.
    std::set<std::shared_ptr<Process>>& executedProcesses_;

    /// @brief All FunctionGroups. The ExecutionManager instance has the ownership of the map.
    FunctionGroupHandler& functionGroupHandler_;

    /// @brief Communicates with processes. The ExecutionManager instance has the ownership of this.
    ProcessCommunicator& processCommunicator_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_STATE_CHANGE_HANDLER_H_
