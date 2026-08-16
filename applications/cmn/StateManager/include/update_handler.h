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

#ifndef APD_SM_UPDATE_HANDLER_H_
#define APD_SM_UPDATE_HANDLER_H_

#include "state_request_processor.h"
#include "apd/strategies/apd_update_decision_strategy.h"
#include <mutex>

namespace apd
{
namespace sm
{

enum class UpdateStep
{
    Starting,
    Preparing,
    Verifying,
    Rollback
};

class StateRequestProcessor;

class UpdateHandler
{
public:
    UpdateHandler(std::shared_ptr<StateRequestBuffer> stateRequestBuffer, EmFacade& emFacade);
    UpdateHandler(const UpdateHandler&) = delete;
    UpdateHandler& operator=(const UpdateHandler&) = delete;
    UpdateHandler(UpdateHandler&&) = delete;
    UpdateHandler& operator=(UpdateHandler&&) = delete;
    ~UpdateHandler() = default;

    /// @brief Checks if StateManager is in a suited state and starts an update session.
    bool StartUpdate();

    /// @brief Stops the current update session.
    void StopUpdate();

    /// @brief Checks if the state request is allowed from the update handler perspective.
    bool IsStateTransitionAllowed(std::shared_ptr<StateRequest> stateRequest);

    /// @brief Checks if StateManager is in a suited state to update.
    bool IsInUpdatableState() const;

    /// @brief Determines if StateManager is currently in an update session.
    bool IsUpdating() const;

    /// @brief Tries to set the FunctionGroups to the Off state within a time limit.
    bool PrepareUpdate(const ara::core::Vector<ara::core::StringView>& FunctionGroupList);

    /// @brief Tries to set the FunctionGroups to the Verify state within a time limit.
    bool VerifyUpdate(const ara::core::Vector<ara::core::StringView>& FunctionGroupList);

    /// @brief Tries to set the FunctionGroups to the Off state within a time limit.
    bool PrepareRollback(const ara::core::Vector<ara::core::StringView>& FunctionGroupList);

    /// @brief Sets the machine to the Restart state.
    void ResetMachine();

    /// @brief Enables the UpdateHandler to take control of the StateRequestProcessor.
    void AddStateRequestProcessor(std::shared_ptr<StateRequestProcessor> stateRequestProcessor);

private:
    /// @brief Inserts state requests for all updating function groups into the buffer.
    void SendSetStateRequests(ara::core::StringView targetState);

    /// @brief Waits until all updating function groups reach the target state or the timeout is reached.
    ///
    /// @param timeout must be greater than the sleep step within this method.
    bool WaitUntilReachedStates(ara::core::StringView targetState, const std::chrono::seconds timeout);

    /// @brief Checks if all updating function groups are in the target state.
    bool AreFunctionGroupsInState(ara::core::StringView targetState) noexcept;

    std::shared_ptr<StateRequestProcessor> stateRequestProcessor_;
    EmFacade& emFacade_;
    std::unique_ptr<UpdateDecisionStrategy> updateDecisionStrategy_;
    bool isUpdating_;
    ara::core::Vector<ara::core::StringView> updatingFunctionGroups_;
    std::shared_ptr<StateRequestBuffer> stateRequestBuffer_;
    mutable std::mutex isUpdatingMutex_;
    UpdateStep updateStep_;
};

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_UPDATE_HANDLER_H_
