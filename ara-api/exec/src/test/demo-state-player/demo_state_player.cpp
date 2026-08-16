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
 * @file state_player.cpp
 */

#include "ara/core/string.h"
#include "ara/exec/state_client.h"
#include "ara/exec/function_group_state.h"
#include "ara/exec/execution_client.h"

#include "ara/log/ifc/logging.h"

#include <iostream>
#include <ctime>
#include <chrono>
#include <thread>
#include <csignal>

namespace
{

static const char* const kMachineFunctionGroupName = "MachineFG";
static const char* const kMachineStateShutdown("Shutdown");

/**
 * @brief SigTermHandler SIGTERM handler
 */
void SigTermHandler(int);

/**
 * @brief IsSigTermRaised Getter for a flag "Is SIGTERM rased"
 * @return
 */
bool IsSigTermRaised();

/**
 * @brief WaitForSigTerm Waits for SIGTERM with a specified timeout
 * @param timeout
 * @return
 */
bool WaitForSigTerm(std::chrono::milliseconds timeout);

}  // namespace

/**
 * @brief main
 *
 * @param argc
 * @param argv
 *
 * @note argv[0] is a path to the executable binary
 * @note argv[X] is either a number or a state name:
 *               the number defines delay in milliseconds;
 *               the state name defines a state which should be activated.
 *
 * @return
 */
int main(int argc, const char** argv)
{
    // This is a simple StateManager application which sequentially activates states specified in
    // its command line arguments.

    std::signal(SIGTERM, SigTermHandler);

    ara::log::ifc::InitLogging("SPLR", "State Player", ara::log::LogLevel::kInfo, ara::log::LogMode::kConsole);

    ara::exec::StateClient stateClient([](const ara::exec::ExecutionErrorEvent& executionErrorEvent) {
        std::cout << "FunctionGroup: " << executionErrorEvent.functionGroup
                  << " changed its state to Undefined Function Group State." << std::endl;
    });

    ara::exec::ExecutionClient executionClient;
    executionClient.ReportExecutionState(ara::exec::ExecutionState::kRunning);

    const static std::chrono::milliseconds kSetStateTimeout(1000U);

    // Wait till the Machine switched to Startup (Initial Machine State transition finishes)
    ara::core::Future<void> getMachineStateFuture = stateClient.GetInitialMachineStateTransitionResult();
    while (!getMachineStateFuture.GetResult().HasValue() && !IsSigTermRaised()) {
        WaitForSigTerm(kSetStateTimeout);
        getMachineStateFuture = stateClient.GetInitialMachineStateTransitionResult();
    }

    bool failed = false;
    for (int argIdx = 1; argIdx < argc && !failed && !IsSigTermRaised(); ++argIdx) {

        const char* arg = argv[argIdx];

        const char firstChar = arg[0];
        if (std::isdigit(firstChar)) {
            WaitForSigTerm(std::chrono::milliseconds(std::stoull(arg)));
        } else if (std::isalpha(firstChar)) {
            const ara::core::String fullStateName(arg);

            const auto delimiterPos = fullStateName.find_first_of('.');

            const ara::core::String groupName = (ara::core::String::npos == delimiterPos)
                ? kMachineFunctionGroupName
                : fullStateName.substr(0, delimiterPos);

            const ara::core::String stateName = (ara::core::String::npos == delimiterPos)
                ? fullStateName
                : fullStateName.substr(delimiterPos + 1, fullStateName.size());

            ara::exec::FunctionGroupState state(groupName, stateName);

            std::cout << "Setting state to " << stateName << std::endl;

            ara::core::Future<void> setStateFuture = stateClient.SetState(state);
            ara::core::Result<void> setStateResult = setStateFuture.GetResult();
            if (!setStateResult.HasValue()) {
                std::cout << "SetState('" << fullStateName << "') failed with error code " << setStateResult.Error()
                          << std::endl;
                failed = true;

                std::cout << "State change failed" << std::endl;
            } else {
                std::cout << "State was changed to " << stateName << std::endl;
            }

        } else {
            std::cout << "ERROR (SP): Unexpected arg " << arg << std::endl;
            failed = true;
        }
    }

    ara::core::Future<void> setStateFuture
        = stateClient.SetState(ara::exec::FunctionGroupState(kMachineFunctionGroupName, kMachineStateShutdown));
    ara::core::Result<void> setStateResult = setStateFuture.GetResult();
    if (!setStateResult.HasValue()) {
        std::cout << "SetState(MachineFG.Shutdown) failed with error code " << setStateResult.Error() << std::endl;
        failed = true;
    }

    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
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

bool WaitForSigTerm(std::chrono::milliseconds timeout)
{
    typedef std::conditional<std::chrono::high_resolution_clock::is_steady,
        std::chrono::high_resolution_clock,
        std::chrono::steady_clock>::type clock;

    const auto startTime = clock::now();
    while ((clock::now() - startTime) < timeout && !IsSigTermRaised()) {

        // Using a sleep step means that the process exit timeout should be bigger than the sleep step
        static const std::chrono::milliseconds kSleepStep(5U);

        std::this_thread::sleep_for(std::chrono::milliseconds(kSleepStep));
    }

    return IsSigTermRaised();
}

}  // namespace
