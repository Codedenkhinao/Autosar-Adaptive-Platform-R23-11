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

/**
 * @file supporting_executable.cpp
 */

#include "ara/exec/execution_client.h"
#include "ara/log/ifc/logging.h"

#include <chrono>
#include <thread>
#include <memory>
#include <csignal>
#include <cstring>
#include <iostream>

namespace
{

/**
 * @brief SigTermHandler SIGTERM handler
 */
void SigTermHandler(int);

/**
 * @brief IsSigTermRaised Getter for a flag "Is SIGTERM rased"
 * @return true if the process got SIG_TERM otherwise false
 */
bool IsSigTermRaised();

}  // namespace

/**
 * @brief main
 *
 * @param argc
 * @param argv
 *
 * @note argv[0] is a path to the executable binary
 * @note argv[1] defines reporting-behavior for a Process:
 *               "reporting" for Reporting Processes
 *               "non-reporting" for Non-Reporting Processes
 * @note argv[2] defines "work time"; possible values:
 *               <empty> - endless work (till SIGTERM is raised)
 *               <number> - work time in milliseconds
 *
 * @return
 */
int main(int argc, char** argv)
{
    std::cerr << std::endl << "Starting process " << argv[0] << std::endl;

    if (argc < 2) {
        std::cerr << "Invalid number of arguments";
        return EXIT_FAILURE;
    }

    constexpr char kReporting[] = "reporting";
    constexpr char kNonReporting[] = "non-reporting";

    bool isNonReporting;
    if (std::strcmp(kNonReporting, argv[1]) == 0) {
        isNonReporting = true;
    } else if (std::strcmp(kReporting, argv[1]) == 0) {
        isNonReporting = false;
    } else {
        std::cerr << "Invalid value of reporting-behavior argument";
        return EXIT_FAILURE;
    }

    const bool isSelfTerminating = (argc > 2);
    const std::chrono::milliseconds workTime(isSelfTerminating ? std::stoul(argv[2]) : 0U);

    std::signal(SIGTERM, SigTermHandler);

    ara::log::ifc::InitLogging("DEMO", argv[0], ara::log::LogLevel::kInfo, ara::log::LogMode::kConsole);

    std::unique_ptr<::ara::exec::ExecutionClient> executionClient;
    if (!isNonReporting) {
        executionClient = std::make_unique<::ara::exec::ExecutionClient>();
        executionClient->ReportExecutionState(ara::exec::ExecutionState::kRunning);
    }

    typedef std::conditional<std::chrono::high_resolution_clock::is_steady,
        std::chrono::high_resolution_clock,
        std::chrono::steady_clock>::type clock;

    const auto startTime = clock::now();
    while ((!isSelfTerminating || (clock::now() - startTime) < workTime) && !IsSigTermRaised()) {

        // Using sleep step means that the process exit timeout should be bigger than sleep step
        static const std::chrono::milliseconds kSleepStep(5U);

        std::this_thread::sleep_for(kSleepStep);
    }

    return EXIT_SUCCESS;
}

namespace
{

volatile std::sig_atomic_t gIsSigTermRaised = 0;

void SigTermHandler(int)
{
    gIsSigTermRaised = 1;
}

bool IsSigTermRaised()
{
    return gIsSigTermRaised;
}

}  // namespace
