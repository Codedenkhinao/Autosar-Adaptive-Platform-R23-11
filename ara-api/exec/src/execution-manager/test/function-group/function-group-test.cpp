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
#include "gmock/gmock.h"

#include "ara/exec/internal/function_group.h"
#include "ara/exec/internal/modelled_process.h"

using namespace ara::exec::internal;
using ::testing::IsEmpty;

/// Helper struct to set up the tests.
struct FunctionGroupTest : public ::testing::Test
{
    FunctionGroupTest()
        : states(ara::core::Vector<config::State>{config::State("Running"),
            config::State("Starting"),
            config::State("ShuttingDown"),
            config::State("Downloading")})
        , manifests(ara::core::Vector<config::ExecutionManifest>{
              config::ExecutionManifest("fg_execution_manifest_1.json", config::EnterExitTimeout()),
              config::ExecutionManifest("fg_execution_manifest_2.json", config::EnterExitTimeout()),
              config::ExecutionManifest("fg_execution_manifest_3.json", config::EnterExitTimeout())})
    { }

    void SetUp() override
    {
        ASSERT_GE(manifests.size(), 3);
        ASSERT_GT(manifests[0].GetStartupConfigs().size(), 0);
        ASSERT_GT(manifests[1].GetStartupConfigs().size(), 0);
        ASSERT_GT(manifests[2].GetStartupConfigs().size(), 0);
        processes.emplace_back(std::make_shared<ModelledProcess>("test1",
            "test1dir",
            "test1",
            manifests[0],
            manifests[0].GetStartupConfigs()[0],
            ara::core::Vector<ara::core::String>{}));
        processes.emplace_back(std::make_shared<ModelledProcess>("test2",
            "test2dir",
            "test2",
            manifests[1],
            manifests[1].GetStartupConfigs()[0],
            ara::core::Vector<ara::core::String>{}));
        processes.emplace_back(std::make_shared<ModelledProcess>("test3",
            "test3dir",
            "test3",
            manifests[2],
            manifests[2].GetStartupConfigs()[0],
            ara::core::Vector<ara::core::String>{}));
    }

    ara::core::Vector<config::State> states;
    ara::core::Vector<config::ExecutionManifest> manifests;
    ara::core::Vector<std::shared_ptr<Process>> processes;
};

// Matcher to check if the name is contained in the processes.
MATCHER_P(Contains, name, "")
{
    return std::find_if(arg.begin(), arg.end(), [this](std::shared_ptr<Process> config) {
        return config->GetName() == name;
    }) != arg.end();
}

/// Test that setting and getting the state of the FunctionGroup works.
/// Also tests that the list of all states is returned correctly.
/// Also tests that the Undefined state is correctly set with the specified ExecutionError.
TEST_F(FunctionGroupTest, SettingAndGettingFunctionGroupState)
{
    FunctionGroup group{"TestGroup", states};
    EXPECT_EQ(group.GetName(), "TestGroup");
    EXPECT_EQ(group.GetCurrentStateName(), "Off");
    EXPECT_FALSE(group.IsCurrentStateFailed());

    ara::core::Vector<config::State> allStates = group.GetAllStates();
    for (const auto& state : allStates) {
        auto it = std::find_if(
            states.begin(), states.end(), [state](const config::State& s) { return s.name_ == state.name_; });
        EXPECT_NE(it, states.end());
    }

    group.SetCurrentState("Downloading");
    EXPECT_EQ(group.GetCurrentStateName(), "Downloading");

    EXPECT_TRUE(group.HasState("Starting"));
    EXPECT_FALSE(group.HasState("NonExistingState"));

    constexpr std::uint32_t executionErrorValue = static_cast<std::uint32_t>(42);

    group.SetUndefinedFunctionGroupState(executionErrorValue);
    EXPECT_TRUE(group.IsCurrentStateFailed());
    ara::core::Optional<ara::exec::ExecutionError> executionErrorOptional = group.GetExecutionError();
    EXPECT_TRUE(executionErrorOptional.has_value());
    EXPECT_EQ(*executionErrorOptional, executionErrorValue);
}

/// Test that assigning Processes to FunctionGroups and their states.
/// Use a test setup with three ExecutionManifests.
/// Also simulate a state transition from Off to Running state of the FunctionGroup TestGroup.
TEST_F(FunctionGroupTest, FullTestWithProcesses)
{
    FunctionGroup group{"TestGroup", states};

    group.AddProcess("Starting", processes[1]);
    group.AddProcess("Starting", processes[2]);

    group.AddProcess("Running", processes[0]);
    group.AddProcess("Running", processes[2]);

    group.AddProcess("Downloading", processes[0]);
    group.AddProcess("Downloading", processes[1]);
    group.AddProcess("Downloading", processes[2]);

    group.AddProcess("ShuttingDown", processes[1]);
    group.AddProcess("ShuttingDown", processes[2]);

    ara::core::Vector<std::shared_ptr<Process>> startingProcesses = group.GetProcesses("Starting");
    ASSERT_EQ(startingProcesses.size(), 2);
    EXPECT_THAT(startingProcesses, Contains("test2"));
    EXPECT_THAT(startingProcesses, Contains("test3"));

    ara::core::Vector<std::shared_ptr<Process>> runningProcesses = group.GetProcesses("Running");
    ASSERT_EQ(runningProcesses.size(), 2);
    EXPECT_THAT(runningProcesses, Contains("test1"));
    EXPECT_THAT(runningProcesses, Contains("test3"));

    ara::core::Vector<std::shared_ptr<Process>> downloadingProcesses = group.GetProcesses("Downloading");
    ASSERT_EQ(downloadingProcesses.size(), 3);
    EXPECT_THAT(downloadingProcesses, Contains("test1"));
    EXPECT_THAT(downloadingProcesses, Contains("test2"));
    EXPECT_THAT(downloadingProcesses, Contains("test3"));

    ara::core::Vector<std::shared_ptr<Process>> shuttingDownProcesses = group.GetProcesses("ShuttingDown");
    ASSERT_THAT(shuttingDownProcesses.size(), 2);
    EXPECT_THAT(shuttingDownProcesses, Contains("test2"));
    EXPECT_THAT(shuttingDownProcesses, Contains("test3"));

    ara::core::Vector<std::shared_ptr<Process>> notExistingProcesses = group.GetProcesses("notExistingState");
    ASSERT_THAT(notExistingProcesses, IsEmpty());

    EXPECT_TRUE(group.IsProcessPartOfGroup("test1"));
    EXPECT_FALSE(group.IsProcessPartOfGroup("testX"));

    group.SetCurrentState("Running");
    EXPECT_TRUE(group.IsProcessRequiredNow(processes[0]));
    EXPECT_FALSE(group.IsProcessRequiredNow(processes[1]));

    group.RemoveProcessFromGroup("test1");
    runningProcesses = group.GetProcesses("Running");
    ASSERT_EQ(runningProcesses.size(), 1);
    EXPECT_EQ(runningProcesses[0]->GetName(), "test3");

    downloadingProcesses = group.GetProcesses("Downloading");
    ASSERT_EQ(downloadingProcesses.size(), 2);
    EXPECT_THAT(downloadingProcesses, Contains("test2"));
    EXPECT_THAT(downloadingProcesses, Contains("test3"));
}
