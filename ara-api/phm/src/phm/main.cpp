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

#include <ara/exec/state_client.h>
#include <ara/exec/execution_client.h>
#include <unistd.h>
#include "ara/phm/phm_life_cycle.h"
#include "ara/core/initialization.h"

#include <chrono>
#include <thread>
#include <functional>
#include <iostream>

using namespace ara::phm;

int main()
{
    if (!ara::core::Initialize()) {
        std::cerr << "Initialization of the platform failed. Exiting." << std::endl;
        return EXIT_FAILURE;
    };

    ara::exec::ExecutionClient execClient;
    ara::core::Result<void> executionReport{execClient.ReportExecutionState(ara::exec::ExecutionState::kRunning)};
    if (!executionReport) {
        std::cerr << "Could not report execution state to the execution manager. Exiting." << std::endl;
    }

    PhmLifeCycle phmlifeCycle;
    if (!phmlifeCycle.Init()) {
        std::cerr << "Intialization of the PHM daemon failed. Exiting." << std::endl;
        return EXIT_FAILURE;
    }
    phmlifeCycle.Run();

    if (!ara::core::Deinitialize()) {
        std::cerr << "Deinitialization failed." << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
