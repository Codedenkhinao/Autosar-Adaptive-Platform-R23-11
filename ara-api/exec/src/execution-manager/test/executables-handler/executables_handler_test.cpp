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

#include "ara/exec/internal/executables_handler.h"
#include "ara/exec/internal/config/state.h"

#include <cstdlib>
#include <memory>

using namespace ara::exec::internal;

class ExecutablesHandlerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        machineFgStates = {config::State("Startup"),
            config::State("Driving"),
            config::State("Verify"),
            config::State("Shutdown"),
            config::State("Restart"),
            config::State("Off")};
        customFgStates = {config::State("Running"), config::State("Off"), config::State("Verify")};
    }

    void TearDown() override
    {
        if (needsTearDown) {
            [[maybe_unused]] int revertUpdate = system("./revert-update.sh");
        }
    }

    void SetupDirectory()
    {
        [[maybe_unused]] int prepareDirectory = system("./setup-directory-for-update.sh");
    }

    ara::core::Vector<config::State> machineFgStates;
    ara::core::Vector<config::State> customFgStates;
    bool needsTearDown{false};
};

TEST_F(ExecutablesHandlerTest, SuccessfulInitialParsing)
{
    ara::core::Map<ara::core::String, FunctionGroup> listOfFunctionGroups;
    listOfFunctionGroups.emplace("MachineFG", FunctionGroup("MachineFG", machineFgStates));
    listOfFunctionGroups.emplace("CustomFG", FunctionGroup("CustomFG", customFgStates));

    std::shared_ptr<TrustedPlatform> trustedPlatform = std::make_shared<TrustedPlatform>();
    ExecutablesParser executablesParser(
        "config-executables-handler-test/", "var/PROCESSES.json", config::EnterExitTimeout(), trustedPlatform);
    ExecutablesHandler executablesHandler(
        listOfFunctionGroups, std::move(executablesParser), ara::core::Vector<ara::core::String>{});

    executablesHandler.ParseExecutionManifests();
    ASSERT_EQ(listOfFunctionGroups.size(), 2);

    /// find MachineFG
    auto machineGroupIt = listOfFunctionGroups.find("MachineFG");
    ASSERT_NE(machineGroupIt, listOfFunctionGroups.end());
    FunctionGroup& machineGroup = machineGroupIt->second;
    EXPECT_EQ(machineGroup.GetAllStates().size(), 6);

    /// check Processes in Driving state.
    ara::core::Vector<std::shared_ptr<Process>> processesDriving = machineGroup.GetProcesses("Driving");
    EXPECT_EQ(processesDriving.size(), 1);
    auto stateManagementIt = std::find_if(processesDriving.begin(),
        processesDriving.end(),
        [](std::shared_ptr<Process> config) { return config->GetName() == "StateManager"; });
    EXPECT_NE(stateManagementIt, processesDriving.end());

    /// find CustomFG
    auto customFgIt = listOfFunctionGroups.find("CustomFG");
    ASSERT_NE(customFgIt, listOfFunctionGroups.end());
    FunctionGroup& customGroup = customFgIt->second;
    EXPECT_EQ(customGroup.GetAllStates().size(), 3);

    /// check Processes in Running state.
    ara::core::Vector<std::shared_ptr<Process>> processesRunning = customGroup.GetProcesses("Running");
    EXPECT_EQ(processesRunning.size(), 3);
    auto processInCustomFgIt = std::find_if(processesRunning.begin(),
        processesRunning.end(),
        [](std::shared_ptr<Process> process) { return process->GetName() == "ProcessInCustomFG"; });
    auto additionalApplicationIt = std::find_if(processesRunning.begin(),
        processesRunning.end(),
        [](std::shared_ptr<Process> process) { return process->GetName() == "AdditionalApplication"; });
    auto movableApplicationIt = std::find_if(processesRunning.begin(),
        processesRunning.end(),
        [](std::shared_ptr<Process> process) { return process->GetName() == "MovableApp"; });

    EXPECT_NE(processInCustomFgIt, processesRunning.end());
    EXPECT_NE(additionalApplicationIt, processesRunning.end());
    EXPECT_NE(movableApplicationIt, processesRunning.end());
}

TEST_F(ExecutablesHandlerTest, SuccessfulReparsing)
{
    needsTearDown = true;

    SetupDirectory();

    ara::core::Map<ara::core::String, FunctionGroup> listOfFunctionGroups;
    listOfFunctionGroups.emplace("MachineFG", FunctionGroup("MachineFG", machineFgStates));
    listOfFunctionGroups.emplace("CustomFG", FunctionGroup("CustomFG", customFgStates));

    std::shared_ptr<TrustedPlatform> trustedPlatform = std::make_shared<TrustedPlatform>();
    ExecutablesParser executablesParser("config-executables-handler-test-update/",
        "var/PROCESSES-UPDATE.json",
        config::EnterExitTimeout(),
        trustedPlatform);
    ExecutablesHandler executablesHandler(
        listOfFunctionGroups, std::move(executablesParser), ara::core::Vector<ara::core::String>{});

    executablesHandler.ParseExecutionManifests();
    ASSERT_EQ(listOfFunctionGroups.size(), 2);

    /// find MachineFG and set Driving state.
    auto machineGroupIt = listOfFunctionGroups.find("MachineFG");
    ASSERT_NE(machineGroupIt, listOfFunctionGroups.end());
    FunctionGroup& machineGroup = machineGroupIt->second;
    machineGroup.SetCurrentState("Driving");

    [[maybe_unused]] int install = system("./install-update.sh");

    ara::core::Result<void> reparsingResult = executablesHandler.ReparseExecutionManifests();

    EXPECT_TRUE(reparsingResult.HasValue());

    /// find CustomFG
    auto customFgIt = listOfFunctionGroups.find("CustomFG");
    EXPECT_NE(customFgIt, listOfFunctionGroups.end());
    FunctionGroup& customGroup = customFgIt->second;
    EXPECT_EQ(customGroup.GetAllStates().size(), 3);

    /// check Processes in Running state.
    ara::core::Vector<std::shared_ptr<Process>> processesRunning = customGroup.GetProcesses("Running");
    EXPECT_EQ(processesRunning.size(), 3);

    auto processInCustomFgIt = std::find_if(processesRunning.begin(),
        processesRunning.end(),
        [](std::shared_ptr<Process> process) { return process->GetName() == "ProcessInCustomFG"; });
    EXPECT_EQ(processInCustomFgIt, processesRunning.end());

    auto newlyInstalledIt = std::find_if(processesRunning.begin(),
        processesRunning.end(),
        [](std::shared_ptr<Process> process) { return process->GetName() == "NewlyInstalledAppInCustomFG"; });
    EXPECT_NE(newlyInstalledIt, processesRunning.end());

    auto additionalApplicationIt = std::find_if(processesRunning.begin(),
        processesRunning.end(),
        [](std::shared_ptr<Process> process) { return process->GetName() == "AdditionalApplication"; });
    EXPECT_NE(additionalApplicationIt, processesRunning.end());

    auto movableAppIt = std::find_if(processesRunning.begin(),
        processesRunning.end(),
        [](std::shared_ptr<Process> process) { return process->GetName() == "MovableApp"; });
    EXPECT_NE(movableAppIt, processesRunning.end());

    ara::core::Vector<Executable>& executables = executablesHandler.GetListOfExecutables();
    auto additionalApplicationExecutableIt = std::find_if(executables.begin(),
        executables.end(),
        [](const Executable& executable) { return executable.executableName_ == "AdditionalApplication"; });
    EXPECT_NE(additionalApplicationExecutableIt, executables.end());
    ara::core::Optional<ara::core::String> versionNumberAdditionalApplication
        = (*additionalApplicationExecutableIt).manifest_.GetExecutableVersion();
    EXPECT_TRUE(versionNumberAdditionalApplication.has_value());
    EXPECT_EQ(*versionNumberAdditionalApplication, "2.4.78");
}
