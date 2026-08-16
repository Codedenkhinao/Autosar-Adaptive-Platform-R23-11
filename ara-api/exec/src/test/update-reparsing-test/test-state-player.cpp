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

#include "gtest/gtest.h"

#include "ara/exec/execution_client.h"
#include "ara/exec/state_client.h"

#include <thread>
#include <chrono>
#include <cstdlib>

class UpdateReparsingTest : public ::testing::Test
{
public:
    UpdateReparsingTest()
        : stateClient([](const ara::exec::ExecutionErrorEvent&) {})
    { }

protected:
    void TearDown() override
    {  // revert Update via bash script to leave the filesystem unchanged.
        [[maybe_unused]] int revert = system("/usr/bintest/exec/update-reparsing/revert-update.sh");

        stateClient.SetState(ara::exec::FunctionGroupState("MachineFG", "Shutdown")).get();
    }

    ara::exec::StateClient stateClient;
};

TEST_F(UpdateReparsingTest, UpdateInstallAndRemoveInUpdate)
{
    // check if MachineFG.Startup is successfully activated.
    int maxAttemptNumber = 10;
    bool isInitialTransitionFinished = false;
    while (!isInitialTransitionFinished && maxAttemptNumber > 0) {
        ara::core::Future<void> getMachineStateFuture = stateClient.GetInitialMachineStateTransitionResult();
        if (getMachineStateFuture.GetResult().HasValue()) {
            isInitialTransitionFinished = true;
        }

        --maxAttemptNumber;
    }

    EXPECT_TRUE(isInitialTransitionFinished);

    // set MachineFG to Driving state.
    {
        ara::core::Result<void> setDrivingResult
            = stateClient.SetState(ara::exec::FunctionGroupState("MachineFG", "Driving")).GetResult();
        EXPECT_TRUE(setDrivingResult.HasValue());
    }

    // set CustomFG to Running state to check that all processes run properly.
    {
        ara::core::Result<void> setCustomFGRunningResult
            = stateClient.SetState(ara::exec::FunctionGroupState("CustomFG", "Running")).GetResult();
        EXPECT_TRUE(setCustomFGRunningResult.HasValue());
    }

    // set CustomFG to Off state to prepare for update.
    {
        ara::core::Result<void> setCustomFGOffResult
            = stateClient.SetState(ara::exec::FunctionGroupState("CustomFG", "Off")).GetResult();
        EXPECT_TRUE(setCustomFGOffResult.HasValue());
    }

    // install the Update via bash script
    [[maybe_unused]] int install = system("/usr/bintest/exec/update-reparsing/install-update.sh");

    bool verifySuccessful = true;

    // set CustomFG to Verify state to trigger reparsing.
    {
        ara::core::Result<void> setCustomFGVerifyResult
            = stateClient.SetState(ara::exec::FunctionGroupState("CustomFG", "Verify")).GetResult();
        if (!setCustomFGVerifyResult.HasValue()) {
            verifySuccessful = false;
        }
        EXPECT_TRUE(setCustomFGVerifyResult.HasValue());
    }

    if (verifySuccessful) {
        // set CustomFG to Running state again.
        {
            ara::core::Result<void> setCustomFGRunningResult
                = stateClient.SetState(ara::exec::FunctionGroupState("CustomFG", "Running")).GetResult();
            EXPECT_TRUE(setCustomFGRunningResult.HasValue());
        }
    }

    // set CustomFG to Off state.
    {
        ara::core::Result<void> setCustomFGOffResult
            = stateClient.SetState(ara::exec::FunctionGroupState("CustomFG", "Off")).GetResult();
        EXPECT_TRUE(setCustomFGOffResult.HasValue());
    }
}

int main(int argc, char** argv)
{
    ara::exec::ExecutionClient execClient;
    execClient.ReportExecutionState(ara::exec::ExecutionState::kRunning);

    std::this_thread::sleep_for(std::chrono::milliseconds(100U));

    ::testing::InitGoogleTest(&argc, argv);

    int allTestResults = RUN_ALL_TESTS();

    // we need this sleep step as this app shall still run in Shutdown state, but completion of Shutdown state might not
    // yet be reached when this code is reached.
    std::this_thread::sleep_for(std::chrono::milliseconds(100U));

    return allTestResults;
}
