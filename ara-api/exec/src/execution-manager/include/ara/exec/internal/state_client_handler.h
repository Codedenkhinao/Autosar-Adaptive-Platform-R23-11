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

#ifndef ARA_EXEC_INTERNAL_STATE_CLIENT_HANDLER_H_
#define ARA_EXEC_INTERNAL_STATE_CLIENT_HANDLER_H_

#include "ara/exec/internal/function_group.h"
#include "ara/exec/internal/function_group_handler.h"
#include "ara/exec/internal/processed_set_state_request.h"
#include "ara/exec/internal/process_communicator.h"
#include "ara/exec/internal/constant.h"

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief Class to manage StateClients.
class StateClientHandler final
{
public:
    /// @brief Constructor of the StateClient Handler.
    ///
    /// @param functionGroupHandler Organizes FunctionGroups
    /// @param processedSetStateRequests The requests (state transitions) handled by EM.
    /// @param processCommunicator Checks the state of processes.
    /// @param startupState The state of the initial state transition.
    /// @param startupRequest The self initiated startup request.
    StateClientHandler(FunctionGroupHandler& functionGroupHandler,
        ara::core::Vector<ProcessedSetStateRequest>& processedSetStateRequests,
        ProcessCommunicator& processCommunicator,
        StartupState& startupState,
        ProcessedSetStateRequest& startupRequest);

    /// @brief Checks for new requests from StateClients and takes or at least initiates required actions.
    void ProcessStateClientRequests();

    /// @brief Sends the response of a SetState to StateClient.
    ///
    /// @param process [in, out] - needed for sending the response.
    /// @param response [in] - the response itself.
    /// @param responseTimeout [in] - the timeout after which no response shall be sent.
    void SendSetStateResponse(std::shared_ptr<Process> process,
        const StateClientImpl::SetStateResponse& response,
        std::chrono::time_point<std::chrono::steady_clock> responseTimeout);

    /// @brief Sends the response to a GetInitialMachineStateTransition request to StateClient.
    /// @param process[in, out] The Process issuing the request.
    /// @param response[in] The response itself.
    void SendGetInitialMachineStateTransitionResponse(std::shared_ptr<Process> process,
        const StateClientImpl::GetInitialMachineStateTransitionResponse& response);

    /// @brief Notify StateClient about transition of a FunctionGroup State to Undefined State
    ///
    /// @param functionGroup [in] - a FunctionGroup that switched to Undefined State
    void NotifyUndefinedState(const FunctionGroup& functionGroup);

private:
    /// @brief Sends an error message to the StateClient if StateClient belongs to non-StateManagement app.
    /// @param requestMessage The received message.
    /// @param requestor The Process issuing the request.
    void RejectStateClientRequest(const PipeMessage& requestMessage, std::shared_ptr<Process> requestor);

    /// @brief Processes a request to set a new state.
    /// @param packedRequest The packed request.
    /// @param requestor The Process issuing the request.
    void ProcessSetStateRequest(const ara::core::String& packedRequest, std::shared_ptr<Process> requestor);

    /// @brief Processes a request to be notified in case of an undefined FunctionGroupState.
    /// @param packedRequest The packed request.
    void ProcessRegisterForNotification(const ara::core::String& packedRequest);

    /// @brief Processes a request to not be notified anymore in case of an undefined FunctionGroupState.
    /// @param packedRequest The packed request.
    void ProcessUnregisterFromNotification(const ara::core::String& packedRequest);

    /// @brief Processes a request to get the result of the initial transition to the Startup Machine State.
    /// @param requestor The Process issuing the request.
    void ProcessGetInitialMachineStateTransitionRequest(std::shared_ptr<Process> requestor);

    /// @brief Checks if EM handles a transition of the FunctionGroup to the FunctionGroupState.
    /// @param functionGroup The FunctionGroup of interest.
    /// @param functionGroupState The FunctionGroupState of interest.
    /// @return True if a transition to the state exists.
    bool IsInTransitionToState(const ara::core::String& functionGroup, const ara::core::String& functionGroupState);

    /// @brief Checks if the given FunctionGroupState of the FunctionGroup was configured in the processed manifest.
    /// @param functionGroup The FunctionGroup of interest.
    /// @param functionGroupState The FunctionGroupState of interest.
    /// @return True if the Function Group State exists with the given Function Group
    bool IsValidFunctionGroupState(const ara::core::String& functionGroup, const ara::core::String& functionGroupState);

    /// @brief Checks the request gets in the way of the initial transition to the Startup state.
    /// @param request The set state request.
    /// @return True if EM is in the self initiated Startup transition.
    bool IsMachineFGRequestDuringInitialStartup(const StateClientImpl::SetStateRequest request);

    /// @brief Checks if the FunctionGroup is in a transition.
    /// @param functionGroup The FunctionGroup of interest.
    /// @return True if the FunctionGroup is in a transition.
    bool FunctionGroupIsInTransition(const ara::core::String& functionGroup);

    /// @brief Sends an answer that the request is rejected because the corresponding FunctionGroup is already in
    /// transition to the State.
    /// @param requestor The Process issuing the request.
    /// @param request The set state request.
    void RejectRequestAlreadyInTransitionToState(std::shared_ptr<Process> requestor,
        const StateClientImpl::SetStateRequest& request);

    /// @brief Sends an answer that the request is rejected because the requested Function Group State couldn't
    /// be found in the processed manifest.
    /// @param requestor The Process issuing the request.
    /// @param request The set state request.
    void RejectRequestMetaModelError(std::shared_ptr<Process> requestor,
        const StateClientImpl::SetStateRequest& request);

    /// @brief Cancels the first transition to the Startup State for the initialization of the platform.
    void CancelInitialStartup();

    /// @brief Cancels a transition to a FunctionGroupState.
    /// @param functionGroup The functionGroup that is in transition.
    /// @param newRequest The new request that causes the cancelation.
    void CancelStateTransition(const ara::core::String& functionGroup,
        const StateClientImpl::SetStateRequest& newRequest);

    /// @brief Checks whether a FunctionGroup is already in a requested state.
    /// @param[in] stateChange The struct with the requested state change.
    /// @returns True if FunctionGroup is already in requested state, false otherwise.
    bool CheckIfAlreadyInState(const StateClientImpl::StateChange& stateChange);

    /// @brief Processes GetExecutionError request and sends response to StateClient.
    ///
    /// @param packedRequest [in] - a request to be processed
    /// @param process [in,out] - needed for sending response
    ///
    void ProcessGetExecutionErrorRequest(const ara::core::String& packedRequest, std::shared_ptr<Process> process);

    /// @brief Sends the response of a GetExecutionErrorRequest to StateClient.
    ///
    /// @param process [in, out] - needed for sending the response.
    /// @param response [in] - the response itself.
    ///
    void SendGetExecutionErrorResponse(std::shared_ptr<Process> process,
        const StateClientImpl::GetExecutionErrorResponse& response);

    /// @brief Start a new state transition.
    /// @param stateRequest[in] The parameter of the state transition.
    void StartStateTransition(ProcessedSetStateRequest& stateRequest);

    /// @brief Sends the response of an unknown StateClient request.
    /// @param[in, out] process The Process issuing the request.
    void SendUnknownResponse(std::shared_ptr<Process> process);

    /// @brief Paths of local sockets for notifying StateClients about undefined FG state
    ara::core::Vector<ara::core::String> notifierSocketsPaths_;

    /// @brief A collection of all current set state requests for ExecutionManager.
    ara::core::Vector<ProcessedSetStateRequest>& processedRequests_;

    /// @brief Manages the communication to all Processes.
    ProcessCommunicator& processCommunicator_;

    /// @brief Manages function groups.
    FunctionGroupHandler& functionGroupHandler_;

    /// @brief The state of the initial startup state transition of the MachineFG.
    StartupState& startupState_;

    /// @brief The first (intern) request for the Startup state of the MachineFG.
    ProcessedSetStateRequest& startupRequest_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_STATE_CLIENT_HANDLER_H_
