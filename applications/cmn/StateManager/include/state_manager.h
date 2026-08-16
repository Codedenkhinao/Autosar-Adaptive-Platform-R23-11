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

#ifndef APD_SM_STATE_MANAGER_H
#define APD_SM_STATE_MANAGER_H

#include "state_request_processor.h"
#include "service_interfaces/trigger_in.h"
#include "service_interfaces/update_request.h"
#include "apd/strategies/apd_startup_strategy.h"

#include <memory>
#include <mutex>

namespace apd
{
namespace sm
{

class StateManager final
{
public:
    StateManager();
    void Run();
    void Start();

private:
    bool CheckInitialStateTransition() noexcept;
    bool InitializeServiceInterfaces();
    void DeactivateFunctionGroupsFromCalibrationData();

    std::shared_ptr<DiagnosticRoutineService> diagnosticRoutine_;
    std::shared_ptr<StateRequestBuffer> stateRequestBuffer_;
    ErrorHandler errorHandler_;
    apd::sm::EmFacade emFacade_;
    std::unique_ptr<StartupStrategy> startupStrategy_;
    std::shared_ptr<StateRequestProcessor> stateRequestProcessor_;
    std::shared_ptr<UpdateHandler> updateHandler_;

    /// @brief Pointer to TriggerIn service
    std::unique_ptr<TriggerInService> TriggerInService_;

    /// @brief Pointer to TriggerOut service
    std::shared_ptr<TriggerOutService> TriggerOutService_;

    /// @brief Pointer to UpdateRequest service skeleton
    std::unique_ptr<UpdateRequestService> UpdateRequestService_;
    ara::core::Vector<apd::sm::internal::GroupsAndStates> listOfGroupsAndStates_;
};

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_STATE_MANAGER_H
