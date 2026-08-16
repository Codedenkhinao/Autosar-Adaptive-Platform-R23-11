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
 * @file
 */

#include "ara/core/error_domain.h"
#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/exec/execution_client.h"
#include "ara/exec/exec_error_domain.h"
#include "ara/exec/execution_error_event.h"
#include "ara/exec/function_group_state.h"
#include "ara/exec/state_client.h"

#include <chrono>
#include <csignal>
#include <cstdio>
#include <thread>

#include <gtest/gtest.h>

using ara::core::Future;
using ara::core::Result;
using ara::core::String;
using ara::exec::ExecutionError;
using ara::exec::ExecutionErrorEvent;
using ara::exec::FunctionGroupState;
using ara::exec::StateClient;

namespace
{
constexpr char kMachineFunctionGroupName[] = "MachineFG";
constexpr char kMachineStateShutdown[] = "Shutdown";

constexpr char kStateOff[] = "Off";
constexpr char kStateUnstable[] = "Unstable";

constexpr char kFgRadar[] = "FgRadar";
constexpr char kRadarNearRange[] = "NearRange";
constexpr char kRadarFarRange[] = "FarRange";
constexpr char kFgFusion[] = "FgFusion";
constexpr char kFgVideo[] = "FgVideo";

enum class StateClientTestErrc : ara::core::ErrorDomain::CodeType
{
    kFailedToRunShellCommand = 1,
    kCommandReturnedInvalidResult = 2,
    kCommandExitedWithError = 3,
    kTimeoutExpired = 4,
};

Result<bool, StateClientTestErrc> IsProcessRunning(const String& processName)
{
    const String shellCommand = ("ps | grep '" + processName + "' | grep -v 'grep' | wc -l");
    FILE* shellPipe = ::popen(shellCommand.c_str(), "r");

    if (!shellPipe) {
        // failed to run command in shell
        return Result<bool, StateClientTestErrc>::FromError(StateClientTestErrc::kFailedToRunShellCommand);
    }

    int processInstancesCount = 0;
    if (::fscanf(shellPipe, "%d", &processInstancesCount) != 1) {
        // incorrect command output, expected single number
        return Result<bool, StateClientTestErrc>::FromError(StateClientTestErrc::kCommandReturnedInvalidResult);
    }

    if (::pclose(shellPipe) != 0) {
        // an error occurred
        return Result<bool, StateClientTestErrc>::FromError(StateClientTestErrc::kCommandExitedWithError);
    }

    return Result<bool, StateClientTestErrc>::FromValue(processInstancesCount > 0);
}

Result<void, StateClientTestErrc> WaitUntilProcessTerminates(const String& processName, std::chrono::seconds timeout)
{
    using TClock = std::conditional<std::chrono::high_resolution_clock::is_steady,
        std::chrono::high_resolution_clock,
        std::chrono::steady_clock>::type;

    const std::chrono::time_point<TClock> endTime = (TClock::now() + timeout);
    constexpr std::chrono::milliseconds kSleepStep(100U);

    while (TClock::now() < endTime) {
        const Result<bool, StateClientTestErrc> processCheckResult = IsProcessRunning(processName);

        if (!processCheckResult.HasValue()) {
            // cannot check process state
            return Result<void, StateClientTestErrc>::FromError(processCheckResult.Error());
        }

        const bool isProcessRunning = processCheckResult.Value();
        if (!isProcessRunning) {
            // process is terminated or was never running
            return Result<void, StateClientTestErrc>::FromValue();
        }

        std::this_thread::sleep_for(kSleepStep);
    }

    // timeout expired
    return Result<void, StateClientTestErrc>::FromError(StateClientTestErrc::kTimeoutExpired);
}

}  // namespace

TEST(ExecStateClientTest, GetInitialMachineStateTransitionResult)
{
    ara::exec::StateClient stateClient([](const ExecutionErrorEvent&) {});

    int maxAttemptNumber = 10;
    bool isInitialTransitionFinished = false;
    while (!isInitialTransitionFinished && maxAttemptNumber > 0) {
        Future<void> getMachineStateFuture = stateClient.GetInitialMachineStateTransitionResult();
        if (getMachineStateFuture.GetResult().HasValue()) {
            isInitialTransitionFinished = true;
        }

        --maxAttemptNumber;
    }

    EXPECT_EQ(true, isInitialTransitionFinished);
}

TEST(ExecStateClientTest, FunctionGroupsSetState)
{
    StateClient stateClient([](const ExecutionErrorEvent&) {});

    ara::core::StringView group = kFgRadar;

    // Switch to state "NearRange"
    {
        Future<void> setStateFuture = stateClient.SetState(FunctionGroupState(group, kRadarNearRange));
        Result<void> setStateResult = setStateFuture.GetResult();
        EXPECT_EQ(true, setStateResult.HasValue());
    }

    // Switch to state "FarRange"
    {
        Future<void> setStateFuture = stateClient.SetState(FunctionGroupState(group, kRadarFarRange));
        Result<void> setStateResult = setStateFuture.GetResult();
        EXPECT_EQ(true, setStateResult.HasValue());
    }
}

TEST(ExecStateClientTest, FunctionGroupsZeroStateChanges)
{
    StateClient stateClient([](const ExecutionErrorEvent&) {});

    ara::core::StringView group = kFgRadar;

    // Switch to state "NearRange"
    {
        Future<void> setStateFuture = stateClient.SetState(FunctionGroupState(group, kRadarNearRange));
        Result<void> setStateResult = setStateFuture.GetResult();
        EXPECT_EQ(true, setStateResult.HasValue());
    }

    // Switch to state "NearRange"
    {
        Future<void> setStateFuture = stateClient.SetState(FunctionGroupState(group, kRadarNearRange));
        Result<void> setStateResult = setStateFuture.GetResult();
        EXPECT_EQ(true, setStateResult.HasValue());
    }
}

TEST(ExecStateClientTest, SetStateRequest_Unstable)
{
    constexpr ExecutionError kExpectedExecutionError = 3u;
    StateClient stateClient([](const ExecutionErrorEvent&) {});

    ara::core::StringView group = kFgRadar;

    // Switch to state "Unstable"
    {
        FunctionGroupState unstableState{kFgRadar, kStateUnstable};
        Future<void> setStateFuture = stateClient.SetState(unstableState);
        Result<void> setStateResult = setStateFuture.GetResult();
        EXPECT_EQ(true, setStateResult.HasValue());

        // wait until process test-c terminates unrequested
        constexpr std::chrono::seconds kTimeout(60);
        const String processName("exec/state-client/opt/test-c/bin/test-c");
        const Result<void, StateClientTestErrc> waitResult = WaitUntilProcessTerminates(processName, kTimeout);
        EXPECT_TRUE(waitResult.HasValue());

        if (!waitResult.HasValue()) {
            // check what went wrong
            const StateClientTestErrc errorRecieved = waitResult.Error();
            EXPECT_NE(errorRecieved, StateClientTestErrc::kFailedToRunShellCommand);
            EXPECT_NE(errorRecieved, StateClientTestErrc::kCommandReturnedInvalidResult);
            EXPECT_NE(errorRecieved, StateClientTestErrc::kCommandExitedWithError);

            // if the process is still alive, then continuing the test is useless
            ASSERT_NE(errorRecieved, StateClientTestErrc::kTimeoutExpired);
        }

        Result<ExecutionErrorEvent> getExecutionErrorResult = stateClient.GetExecutionError(unstableState);
        ASSERT_EQ(true, getExecutionErrorResult.HasValue());
        EXPECT_EQ(getExecutionErrorResult.Value().functionGroup, group);
        EXPECT_EQ(getExecutionErrorResult.Value().executionError, kExpectedExecutionError);
    }

    // Switch to state "NearRange" again
    {
        FunctionGroupState nearRangeState{kFgRadar, kRadarNearRange};
        Future<void> setStateFuture = stateClient.SetState(FunctionGroupState(group, kRadarNearRange));
        Result<void> setStateResult = setStateFuture.GetResult();
        EXPECT_EQ(true, setStateResult.HasValue());

        Result<ExecutionErrorEvent> getExecutionErrorResult = stateClient.GetExecutionError(nearRangeState);
        EXPECT_EQ(false, getExecutionErrorResult.HasValue());
    }
}

TEST(ExecStateClientTest, FunctionGroupsStateOff)
{
    StateClient stateClient([](const ExecutionErrorEvent&) {});

    // Switch to state "Off"
    {
        Future<void> setStateFuture = stateClient.SetState(FunctionGroupState(kFgRadar, kStateOff));
        Result<void> setStateResult = setStateFuture.GetResult();
        EXPECT_EQ(true, setStateResult.HasValue());
    }
}

TEST(ExecStateClientTest, SetStateRequest_Shutdown)
{
    StateClient stateClient([](const ExecutionErrorEvent&) {});

    // Switch to state "MachineFG.Shutdown"
    {
        Future<void> setStateFuture = stateClient.SetState(FunctionGroupState(kFgRadar, kMachineStateShutdown));
        Result<void> setStateResult = setStateFuture.GetResult();
        EXPECT_EQ(true, setStateResult.HasValue());
    }
}

int main(int argc, char** argv)
{
    // Ignore SIGTERM to allow gtest print a report.
    std::signal(SIGTERM, SIG_IGN);

    ara::exec::ExecutionClient executionClient;
    executionClient.ReportExecutionState(ara::exec::ExecutionState::kRunning);

    // This app is required for Machine State "Startup" but EM can still be in process to get to that state.
    // So we simply wait for some time. It is not a perfect solution but there is no other way for now.
    std::this_thread::sleep_for(std::chrono::milliseconds(100U));

    ::testing::InitGoogleTest(&argc, argv);

    int allTestsResult = RUN_ALL_TESTS();

    return allTestsResult;
}
