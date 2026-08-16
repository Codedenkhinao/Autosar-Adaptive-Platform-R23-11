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

#include <csignal>
#include <cstdlib>
#include <thread>
#include <atomic>
#include <chrono>
#include <string>

#include "ara/log/logger.h"
#include "ara/exec/execution_client.h"
#include "ara/core/initialization.h"

#include "vsm_interface_swc.h"
#include "find_service.h"

using ara::vucm::proxy::VehicleStateManagerInterfaceProxy;

namespace
{

// Atomic flag for exit after SIGTERM caught
std::atomic_bool continueExecution{true};

void SigTermHandler(int signal)
{
    if (signal == SIGTERM) {
        // set atomic exit flag
        continueExecution = false;
    }
}

bool RegisterSigTermHandler()
{
    struct sigaction sa;
    sa.sa_handler = SigTermHandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    // register signal handler
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        // Could not register a SIGTERM signal handler
        return false;
    }
    return true;
}

}  // namespace

static void RunRestVehicleStateMgrApp(ara::log::Logger& logger,
    std::shared_ptr<VehicleStateManagerInterfaceProxy>& vsmAppProxy)
{
    VsmInterfaceSwc vsmif(vsmAppProxy, logger);
    logger.LogInfo() << "Running Rest proxy VSM Application";
    constexpr static const auto interval = std::chrono::seconds(1);
    constexpr static const auto safetyConditionsCheckInterval = std::chrono::milliseconds(100);

    logger.LogInfo() << "Running VSM Application client";

    std::thread safetyStatesPoster([&vsmif, /*&client,*/ &logger]() {
        while (continueExecution) {
            std::this_thread::sleep_for(safetyConditionsCheckInterval);
            if (vsmif.areSafetyConditionsAvailable_) {
                logger.LogInfo() << "New safety conditions required!";
                vsmif.areSafetyConditionsAvailable_ = false;
            }

            if (vsmif.isVehCheckResNeeded_) {
                logger.LogInfo() << "Vehicle check resolution required!";
                vsmif.isVehCheckResNeeded_ = false;
            }
        }
    });

    while (continueExecution) {
        std::this_thread::sleep_for(interval);
        // logger.LogInfo() << "VSM Interface Application is alive";
    }

    if (safetyStatesPoster.joinable()) {
        safetyStatesPoster.join();
    }
}

int main()
{
    using namespace ara::log;

    if (!ara::core::Initialize())
        return EXIT_FAILURE;

    auto& logger{CreateLogger("VSMA", "Vehicle State Manager Application main context")};

    ara::exec::ExecutionClient exec_client;
    exec_client.ReportExecutionState(ara::exec::ExecutionState::kRunning);

    if (!RegisterSigTermHandler())
        logger.LogError() << "Unable to register signal handler";

    constexpr static const char* const VSM_INTERFACE_SPECIFICER
        = "sample_vsm_exe/app_root/VehicleStateManagerInterfaceRPort";
    auto foundService
        = ara::ucm::vsm::FindVSMApplicationService(ara::core::InstanceSpecifier(VSM_INTERFACE_SPECIFICER));

    if (foundService)
        RunRestVehicleStateMgrApp(logger, *foundService);

    logger.LogInfo() << "Application successfully exits";

    if (!ara::core::Deinitialize())
        return EXIT_FAILURE;

    return EXIT_SUCCESS;
}
