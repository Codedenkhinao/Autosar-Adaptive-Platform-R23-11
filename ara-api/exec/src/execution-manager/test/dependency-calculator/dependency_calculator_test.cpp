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

#include "ara/exec/internal/dependency_calculator.h"
#include "ara/exec/internal/executables_handler.h"
#include "ara/exec/internal/config/state.h"

using namespace ara::exec::internal;

class DependencyCalculatorTest : public ::testing::Test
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

    ara::core::Vector<config::State> machineFgStates;
    ara::core::Vector<config::State> customFgStates;
};

TEST_F(DependencyCalculatorTest, SimpleTest)
{
    // set up the FunctionGroups
    ara::core::Map<ara::core::String, FunctionGroup> listOfFunctionGroups;
    listOfFunctionGroups.emplace("MachineFG", FunctionGroup("MachineFG", machineFgStates));
    listOfFunctionGroups.emplace("CustomFG", FunctionGroup("CustomFG", customFgStates));

    // set the current states of MachineFG to Startup state and CustomFG to Off.
    listOfFunctionGroups.at("MachineFG").SetCurrentState("Startup");
    listOfFunctionGroups.at("CustomFG").SetCurrentState("Off");

    // parse the Execution Manifests and assign the Processes to the FunctionGroups.
    std::shared_ptr<TrustedPlatform> trustedPlatform = std::make_shared<TrustedPlatform>();
    ExecutablesParser executablesParser(
        "config-dependency-calculator-test/", "var/PROCESSES.json", config::EnterExitTimeout(), trustedPlatform);
    ExecutablesHandler executablesHandler(
        listOfFunctionGroups, std::move(executablesParser), ara::core::Vector<ara::core::String>{});

    ara::core::Result<void> parsing_result = executablesHandler.ParseExecutionManifests();
    EXPECT_TRUE(parsing_result);

    // assign the test-state-player to the list of executed Processes.
    ara::core::Vector<Executable>& listOfExecutables = executablesHandler.GetListOfExecutables();
    auto it = std::find_if(listOfExecutables.begin(), listOfExecutables.end(), [](Executable const& executable) {
        return executable.executableName_ == "test-state-player";
    });
    ASSERT_NE(it, listOfExecutables.end());
    ASSERT_EQ((*it).processes_.size(), 1);
    std::set<std::shared_ptr<Process>> executedProcesses;

    executedProcesses.emplace((*it).processes_[0]);

    // set up a transition to Driving MachineFG state.
    ara::core::String newStateName = "Driving";
    auto functionGroupIt = std::find_if(listOfFunctionGroups.begin(), listOfFunctionGroups.end(), [](const auto& pair) {
        return pair.first == "MachineFG";
    });

    // Calculate the transition dependencies.
    DependencyCalculator dependencyCalculator;

    TransitionChanges transitionChanges = dependencyCalculator.CalculateTransition(
        listOfFunctionGroups, executedProcesses, &(*functionGroupIt).second, newStateName);

    // check the correct order of the test processes.
    EXPECT_EQ(transitionChanges.toTerminate_.size(), 0);
    EXPECT_EQ(transitionChanges.toStart_.size(), 6);

    auto it_a = std::find_if(transitionChanges.toStart_.begin(),
        transitionChanges.toStart_.end(),
        [](const std::shared_ptr<Process> config) { return config->GetName() == "test-process-a"; });
    auto it_b = std::find_if(transitionChanges.toStart_.begin(),
        transitionChanges.toStart_.end(),
        [](const std::shared_ptr<Process> config) { return config->GetName() == "test-process-b"; });
    auto it_c = std::find_if(transitionChanges.toStart_.begin(),
        transitionChanges.toStart_.end(),
        [](const std::shared_ptr<Process> config) { return config->GetName() == "test-process-c"; });
    auto it_d = std::find_if(transitionChanges.toStart_.begin(),
        transitionChanges.toStart_.end(),
        [](const std::shared_ptr<Process> config) { return config->GetName() == "test-process-d"; });
    auto it_e = std::find_if(transitionChanges.toStart_.begin(),
        transitionChanges.toStart_.end(),
        [](const std::shared_ptr<Process> config) { return config->GetName() == "test-process-e"; });
    auto it_f = std::find_if(transitionChanges.toStart_.begin(),
        transitionChanges.toStart_.end(),
        [](const std::shared_ptr<Process> config) { return config->GetName() == "test-process-f"; });

    EXPECT_EQ(it_a, transitionChanges.toStart_.begin());
    EXPECT_GT(it_b, it_a);
    EXPECT_GT(it_c, it_b);
    EXPECT_GT(it_d, it_a);
    EXPECT_GT(it_e, it_d);
    EXPECT_GT(it_f, it_e);
}
