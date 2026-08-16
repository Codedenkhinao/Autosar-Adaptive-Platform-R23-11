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

//////////////////////////////////////////////////////////////////////////////
// This file includes a main function to test the Adapter from ASAM OSI Sensor
// data to AUTOSAR ADI format
//////////////////////////////////////////////////////////////////////////////

#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <csignal>
#include <thread>
#include <chrono>

#include <ara/com/e2exf/status_handler.h>
#include <ara/exec/execution_client.h>
#include <ara/log/logger.h>

#include "ara/core/initialization.h"

#include "osiAdiAdapter.h"

using namespace ara::log;  // 'using' is OK for ara::log

// Atomic flag for exit after SIGTERM caught
std::atomic_bool continueExecution{true};

static void SigTermHandler(int signal)
{
    // set atomic exit flag
    continueExecution = !(signal == SIGTERM);
}

static bool RegisterSigTermHandler()
{
    struct sigaction sa;
    sa.sa_handler = SigTermHandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);

    // register signal handler
    if (sigaction(SIGTERM, &sa, NULL) == -1)
        // Could not register a SIGTERM signal handler
        return false;

    return true;
}

static void ThreadAct1()
{
    OsiAdiAdapter actOsiAdiAdapter;

    while (continueExecution) {
        actOsiAdiAdapter.Act();
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
    }
}

int main()
{
    if (!ara::core::Initialize())
        // No interaction with ARA is possible here since initialization failed
        return EXIT_FAILURE;

    ara::exec::ExecutionClient exec_client;
    exec_client.ReportExecutionState(ara::exec::ExecutionState::kRunning);

    auto& logger = CreateLogger("DFLT", "Default logger", LogLevel::kVerbose);

    if (!RegisterSigTermHandler())
        logger.LogError() << "Unable to register signal handler";

    logger.LogInfo() << "OsiAdiAdapter: configure e2e protection";
    bool success = ara::com::e2exf::StatusHandler::Configure("./etc/e2e_dataid_mapping.json",
        ara::com::e2exf::ConfigurationFormat::JSON,
        "./etc/e2e_statemachines.json",
        ara::com::e2exf::ConfigurationFormat::JSON);
    logger.LogInfo() << "OsiAdiAdapter: e2e configuration " << (success ? "succeeded" : "failed");

    logger.LogInfo() << "Ok, let's produce some OsiAdiAdapter data...";
    std::thread act1(ThreadAct1);

    act1.join();

    logger.LogInfo() << "done.";

    if (!ara::core::Deinitialize())
        // No interaction with ARA is possible here since some ARA resources can be destroyed already
        return EXIT_FAILURE;

    return EXIT_SUCCESS;
}
