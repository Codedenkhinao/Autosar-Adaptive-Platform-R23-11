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

#ifndef APD_SM_EM_FACADE_H_
#define APD_SM_EM_FACADE_H_

#include "service_interfaces/diagnostic_routines.h"
#include "service_interfaces/trigger_in_out.h"
#include "service_interfaces/trigger_out.h"
#include "error_handler.h"
#include "ara/core/map.h"
#include "ara/core/future.h"
#include "ara/exec/state_client.h"

#include <memory>
#include <mutex>

namespace apd
{
namespace sm
{

class EmFacade
{
public:
    EmFacade();
    EmFacade(ErrorHandler& errorHandler);
    EmFacade(const EmFacade&) = delete;
    EmFacade& operator=(const EmFacade&) = delete;
    EmFacade(EmFacade&&) = delete;
    EmFacade& operator=(EmFacade&&) = delete;

    /// @brief The first transition of MachineFG to the Startup state is done by EM. The method waits for the result of
    /// this transition.
    ara::core::Result<void> WaitForStartup() const;

    /// @brief Performs a state transition for the given FunctionGroup to the given state.
    ///
    /// @uptrace{SWS_SM_00400, b55ab871b19d1c436aaeaf9765b83781d7af9c5f}
    ara::core::Result<void> ChangeState(std::shared_ptr<StateRequest> stateRequest);

    /// @brief Starts a state transition for the given FunctionGroup to the given state.
    ///
    /// @uptrace{SWS_SM_00400, b55ab871b19d1c436aaeaf9765b83781d7af9c5f}
    void StartStateChange(std::shared_ptr<StateRequest> stateRequest);

    /// @brief Returns the latest state change completed by EM.
    std::shared_ptr<StateRequest> GetCompletedStateChange();

    /// @brief Returns current FG state based on previous SetState calls results
    ///
    /// @param functionGroup - name of a FunctionGroup
    /// @returns Name of current state of input FG, or empty string if the information cannot be obtained, or
    /// kDefaultInitialState in case the FG is unknown or has no known state.
    ara::core::String GetState(ara::core::StringView functionGroup);

    /// @brief Enables the EmFacade to carry finished state transitions outside via trigger out.
    void EnableTriggerOutService(std::shared_ptr<TriggerOutService> triggerOut);

    void EnableDiagnosticRoutineService(std::shared_ptr<DiagnosticRoutineService> routineService);

    /// @brief Returns the state requests that are currently handled by EM.
    ara::core::Vector<std::shared_ptr<StateRequest>> GetOngoingStateTransitions() noexcept;

    /// @brief Returns all active FunctionGroups.
    ara::core::Vector<ara::core::StringView> GetAllActiveFunctionGroups();

private:
    /// @brief Caches the state request processed by EM.
    void AddOngoingStateTransition(std::shared_ptr<StateRequest> transition) noexcept;

    /// @brief Set that the state request is finished by EM.
    void RemoveCurrentStateTransition(std::shared_ptr<StateRequest> transition);

    ara::exec::StateClient stateClient_;

    ///@brief Stores FunctionGroups states that were successfully set with SetState; key value is FG name
    static ara::core::Map<ara::core::String, ara::core::String> currentStates_;

    ///@brief Contains state requests if EmFacade is currently in the process of sending and receiving state requests
    /// to ExecutionManagement.
    ara::core::Vector<std::shared_ptr<StateRequest>> ongoingStateTransitions_;
    ara::core::Vector<std::pair<std::shared_ptr<StateRequest>, ara::core::Future<void>>> setFutures_;

    static std::mutex currentStatesMutex_;
    std::mutex ongoingStateTransitionMutex_;

    std::shared_ptr<DiagnosticRoutineService> routineService_;
    std::shared_ptr<TriggerInOutService> triggerInOut_;
    std::shared_ptr<TriggerOutService> triggerOut_;
};

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_EM_FACADE_H_
