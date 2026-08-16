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

#include "constants.h"
#include "life_cycle.h"
#include "smtool_interaction/smtool_server.h"
#include "state_manager.h"

#include "ara/core/initialization.h"
#include "ara/exec/execution_client.h"
#include "ara/log/logger.h"

#include <iostream>

namespace
{
ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger = ara::log::CreateLogger("SM", "State Manager");
    return logger;
}
}  // namespace

int main()
{
    if (!ara::core::Initialize().HasValue()) {
        std::cerr << "Initialization failed. Terminating State Manager." << std::endl;
        return 1;
    }

    ara::exec::ExecutionClient execClient;
    auto reportExecutionStateResult = execClient.ReportExecutionState(ara::exec::ExecutionState::kRunning);
    if (!reportExecutionStateResult.HasValue()) {
        Log().LogError() << "Failed to report ExecutionState::kRunning. Error code:"
                         << reportExecutionStateResult.Error();
        return 1;
    }
    Log().LogInfo() << "Successfully reported ExecutionState::kRunning.";

    // Run Smtool commands handler
    apd::sm::SmtoolServer smtoolServer;
    smtoolServer.Run();

    apd::sm::LifeCycle stateManagerLifeCycle;
    Log().LogInfo() << "Run StateManager.";
    stateManagerLifeCycle.Execute();

    Log().LogInfo() << "Terminating State Manager application.";
    if (!ara::core::Deinitialize().HasValue()) {
        std::cerr << "Deinitializing State Manager failed." << std::endl;
        return 1;
    }
    return 0;
}
