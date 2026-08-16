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

#include "apd/strategies/apd_startup_strategy.h"
#include "constants.h"
#include "ara/exec/exec_error_domain.h"
#include "ara/log/logger.h"

namespace apd
{
namespace sm
{

namespace
{
ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger = ara::log::CreateLogger("SMSU", "Startup");
    return logger;
}
}  // namespace

void APDStartupStrategy::Start(EmFacade& emFacade) const noexcept
{
    if (!CheckInitialStateTransition(emFacade)) {
        Log().LogInfo() << "Initial state Startup failed. Terminating...";
        return;
    }

    Log().LogInfo() << "Set Machine State Parking.";
    std::shared_ptr<StateRequest> parkingRequest = std::make_shared<StateRequest>(kMachineFG, kSafeMachineFGState);
    parkingRequest->maxNumberOfAttempts = kAdditionalAttempts;
    auto stateChangeResult = emFacade.ChangeState(parkingRequest);
    if (!stateChangeResult) {
        Log().LogError() << "ChangeState failed with error code:" << stateChangeResult.Error();
        // TODO: evaluate error and take further actions
        return;
    }
    Log().LogInfo() << "Successfully set MachineState to Parking.";

    Log().LogInfo() << "Set UpdatableApplication Function Group to Running.";
    std::shared_ptr<StateRequest> runRequest = std::make_shared<StateRequest>("UpdatableApplicationFG", "Running");
    runRequest->maxNumberOfAttempts = kAdditionalAttempts;
    auto runStateResult = emFacade.ChangeState(runRequest);
    if (!runStateResult) {
        Log().LogError() << "ChangeState failed with error code:" << runStateResult.Error();
        return;
    }
    Log().LogInfo() << "Successfully set UpdatableApplication Function Group to Running.";

}

bool APDStartupStrategy::CheckInitialStateTransition(EmFacade& emFacade) const noexcept
{

    ara::core::Result<void> initialTransitionResult;

    for (std::size_t i = 0; i < kInitialStateTransitionRetries; ++i) {
        initialTransitionResult = emFacade.WaitForStartup();

        if (initialTransitionResult.HasValue()) {
            Log().LogInfo() << "Initial Machine State transition to Startup state was successful. Proceeding...";
            break;
        } else if (initialTransitionResult.Error() == ara::exec::ExecErrc::kFailed) {
            Log().LogError() << "Initial Machine State transition to Startup state failed with error code"
                             << initialTransitionResult.Error();
            break;
        } else {
            Log().LogError() << "Initial Machine State transition attempt failed with error code"
                             << initialTransitionResult.Error();
        }
    }

    return initialTransitionResult.HasValue();
}

}  // namespace sm
}  // namespace apd
