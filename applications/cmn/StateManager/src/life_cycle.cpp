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

#include "life_cycle.h"
#include "constants.h"
#include "ara/log/logger.h"
#include <unistd.h>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <atomic>
#include <thread>

namespace apd
{
namespace sm
{
namespace
{
ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger{ara::log::CreateLogger("SMLC", "SM LifeCycle")};
    return logger;
}
}  // namespace

std::atomic_bool LifeCycle::exit_requested_(false);

void LifeCycle::SigTermHandler(int sig)
{
    if (sig == SIGTERM) {
        // set atomic exit flag
        exit_requested_ = true;
    }
}

int LifeCycle::Execute()
{
    if (Init()) {
        Run();
        return EXIT_SUCCESS;
    }
    return EXIT_FAILURE;
}

bool LifeCycle::Init()
{
    if (!RegisterSigTermHandler()) {
        return false;
    }

    stateManager_.Start();

    Log().LogInfo() << "LifeCycle::Init() -- successful";
    return true;
}

bool LifeCycle::RegisterSigTermHandler()
{
    struct sigaction sa;
    sa.sa_handler = SigTermHandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    // register signal handler
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        // Could not register a SIGTERM signal handler
        Log().LogError() << "Execution stopped. Unable to register signal handler";
        return false;
    }
    Log().LogInfo() << "LifeCycle::RegisterSigTermHandler() -- successful";
    return true;
}

void LifeCycle::Run()
{

    while (!exit_requested_) {
        stateManager_.Run();
        std::this_thread::sleep_for(kSleepTime);
    }

    Log().LogInfo() << "LifeCycle::Run() -- end";
}

}  // namespace sm
}  // namespace apd
