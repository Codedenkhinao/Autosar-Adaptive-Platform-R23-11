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

/// @file Main entry point of the Adaptive Autosar Execution Manager.
///
/// This is the main.c file containing the main function of the Adaptive Autosar Execution Manager.*/
#include "ara/exec/internal/constant.h"
#include "ara/exec/internal/execution_manager.h"
#include "ara/exec/internal/redirect_process_output.h"
#include "ara/exec/internal/logger.h"

#include "ara/log/ifc/logging.h"

#include <cstring>
#include <execinfo.h>
#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>
#include <fstream>

namespace
{
static const char kOutputDirName[] = "execution-manager";

/// @brief Prints the logs of EM to stdout in case they are redirected and says goodbye.
/// @param sig The received signal.
void OnSignal(int sig)
{
    if (ara::exec::internal::IsRedirectionEnabled()) {
        ara::exec::internal::RevertRedirection();

        ara::core::String logFilePath = ara::exec::internal::kOutputDirectory;
        logFilePath += "/";
        logFilePath += kOutputDirName;

        std::ifstream logFile(logFilePath.c_str());
        if (logFile.is_open()) {
            std::string line;
            while (std::getline(logFile, line)) {
                std::cout << line << std::endl;
            }
        }
        logFile.close();
        std::cerr << std::endl << std::endl;
    }

    std::cerr << "Error in Execution Manager: signal " << sig << std::endl;
    std::cerr
        << "I will now kill myself, therefore you might encounter a kernel panic next. For details see the logs above."
        << std::endl;
    exit(1);
}
}  // namespace

/// @brief Entry point for Execution Manager executable.
///
/// @param argc Standard main function parameter
/// @param argv Standard main function parameter
///
/// @note Execution Manager recognizes a command line option "ARA_ROOT". It can be used to specify
///       a base directory for where to search configuration files and Adaptive Applications.
/// @note Important program steps and errors are logged to the attached console.
/// @note Stdout and stderr are redirected to file /var/redirected/execution-manager
int main(int argc, char** argv)
{
    static const char kDefaultAraRoot[] = "/";
    static const char kAraRootName[] = "ARA_ROOT=";

    const char* araRoot = kDefaultAraRoot;

    // Parse command line arguments, skip the first (0, executable path)
    for (std::int32_t argIdx = 1; argIdx < argc; ++argIdx) {
        if (::strstr(argv[argIdx], kAraRootName) != nullptr) {
            araRoot = argv[argIdx] + ::strlen(kAraRootName);
        }
    }

    // Register signal handler for printing some logs in case of a kernal panic caused by EM.
    signal(SIGSEGV, OnSignal);

    ara::log::ifc::InitLogging(
        "EXEC", "Execution Management", ara::exec::internal::kLogLevel, ara::exec::internal::kLogMode);

    // Redirect terminal output of execution manager to /var/redirected/<kOutputDirName>
    // ara::exec::internal::RedirectProcessOutput(kOutputDirName);

    // Execution Manager can either power off the system or exit normally.
    return ara::exec::internal::ExecutionManager::Run(araRoot);
}
