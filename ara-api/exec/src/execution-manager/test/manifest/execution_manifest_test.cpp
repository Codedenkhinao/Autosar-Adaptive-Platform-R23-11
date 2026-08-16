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

#include <gtest/gtest.h>
#include "ara/exec/internal/config/execution_manifest.h"

using StartupConfig = ara::exec::internal::config::StartupConfiguration;
using ExecutionStateReportingBehavior = ara::exec::internal::config::ExecutionManifest::ExecutionStateReportingBehavior;

TEST(ExecExecutionManifestTest, Loading)
{
    ara::exec::internal::config::ExecutionManifest executionManifest("execution_manifest_test.json", {});

    EXPECT_TRUE(executionManifest.IsPlatformApplication());

    EXPECT_EQ(std::chrono::nanoseconds(1000U).count(), executionManifest.GetTimerResolution().count());

    ASSERT_TRUE(executionManifest.GetExecutableVersion().has_value());
    EXPECT_EQ(*(executionManifest.GetExecutableVersion()), "2.3.42");

    const ExecutionStateReportingBehavior behavior = executionManifest.GetReportingBehavior();

    EXPECT_EQ(ExecutionStateReportingBehavior::kReports, behavior);

    ara::core::Vector<std::uint32_t> shallRunOnVec = executionManifest.GetCoreAffinityShallRunOn();
    ASSERT_EQ(shallRunOnVec.size(), 2);
    EXPECT_EQ(shallRunOnVec[0], 2);
    EXPECT_EQ(shallRunOnVec[1], 3);

    ara::core::Vector<std::uint32_t> shallNotRunOnVec = executionManifest.GetCoreAffinityShallNotRunOn();
    ASSERT_EQ(shallNotRunOnVec.size(), 1);
    EXPECT_EQ(shallNotRunOnVec[0], 70);

    ASSERT_TRUE(executionManifest.IsPreMapped());

    const ara::core::Vector<StartupConfig>& startupConfigs = executionManifest.GetStartupConfigs();
    EXPECT_EQ(2U, startupConfigs.size());

    const StartupConfig& firstConfig = startupConfigs[0];
    EXPECT_EQ(1U, firstConfig.GetExecutionDependencies().size());
    EXPECT_STREQ("network_init.Terminated", firstConfig.GetExecutionDependencies()[0].c_str());

    EXPECT_EQ(1U, firstConfig.GetMachineStates().size());
    EXPECT_STREQ("Driving", firstConfig.GetMachineStates()[0].c_str());

    EXPECT_EQ(0U, firstConfig.GetFunctionGroupStates().size());

    const ara::core::Optional<std::uint64_t> firstMemoryUsage = firstConfig.GetMemoryUsage();
    ASSERT_TRUE(firstMemoryUsage.has_value());
    EXPECT_EQ(*firstMemoryUsage, 32768);

    EXPECT_STREQ("Resource group 1", firstConfig.GetResourceGroup().c_str());

    EXPECT_STREQ("Round Robin", firstConfig.GetSchedulingPolicy().c_str());

    EXPECT_EQ(12, firstConfig.GetSchedulingPriority());

    const ara::exec::internal::config::EnterExitTimeout& firstEnterExitTimeout = firstConfig.GetEnterExitTimeout();
    ASSERT_TRUE(firstEnterExitTimeout.GetEnterTimeout().has_value());
    EXPECT_EQ(std::chrono::nanoseconds(1000001), *(firstEnterExitTimeout.GetEnterTimeout()));
    EXPECT_EQ(std::chrono::nanoseconds(1000002), firstEnterExitTimeout.GetExitTimeout());

    EXPECT_EQ(2U, firstConfig.GetArguments().size());
    EXPECT_STREQ("-l", firstConfig.GetArguments()[0].c_str());
    EXPECT_STREQ("use_lack", firstConfig.GetArguments()[1].c_str());

    const StartupConfig& secondConfig = startupConfigs[1];
    EXPECT_EQ(1U, secondConfig.GetExecutionDependencies().size());
    EXPECT_STREQ("network_init.Terminated", secondConfig.GetExecutionDependencies()[0].c_str());

    EXPECT_EQ(0, secondConfig.GetMachineStates().size());

    EXPECT_EQ(1U, secondConfig.GetFunctionGroupStates().size());
    EXPECT_STREQ("Pedestrian_Protection", secondConfig.GetFunctionGroupStates()[0].name.c_str());
    EXPECT_STREQ("StateA", secondConfig.GetFunctionGroupStates()[0].state.c_str());

    const ara::core::Optional<std::uint64_t> secondMemoryUsage = secondConfig.GetMemoryUsage();
    EXPECT_FALSE(secondMemoryUsage.has_value());

    EXPECT_STREQ("Resource group 1", secondConfig.GetResourceGroup().c_str());

    EXPECT_STREQ("Real Time", secondConfig.GetSchedulingPolicy().c_str());

    EXPECT_EQ(8, secondConfig.GetSchedulingPriority());

    const ara::exec::internal::config::EnterExitTimeout& secondEnterExitTimeout = secondConfig.GetEnterExitTimeout();
    ASSERT_TRUE(secondEnterExitTimeout.GetEnterTimeout().has_value());
    EXPECT_EQ(std::chrono::nanoseconds(1000003), *(secondEnterExitTimeout.GetEnterTimeout()));
    EXPECT_EQ(std::chrono::nanoseconds(1000004), secondEnterExitTimeout.GetExitTimeout());

    EXPECT_EQ(2U, secondConfig.GetArguments().size());
    EXPECT_STREQ("-l", secondConfig.GetArguments()[0].c_str());
    EXPECT_STREQ("use_magic", secondConfig.GetArguments()[1].c_str());
}

TEST(ExecExecutionManifestTest, NonReportingProcess)
{
    ara::exec::internal::config::ExecutionManifest executionManifest("execution_manifest_non_reporting_test.json", {});

    const ExecutionStateReportingBehavior behavior = executionManifest.GetReportingBehavior();

    EXPECT_EQ(ExecutionStateReportingBehavior::kDoesNotReport, behavior);

    EXPECT_EQ(executionManifest.GetExecutableVersion(), ara::core::nullopt);
}

TEST(ExecExecutionManifestTest, ReportingProcess)
{
    ara::exec::internal::config::ExecutionManifest executionManifest("execution_manifest_reporting_test.json", {});

    const ExecutionStateReportingBehavior behavior = executionManifest.GetReportingBehavior();

    EXPECT_EQ(ExecutionStateReportingBehavior::kReports, behavior);
}

/// Test that
/// - a configured ExecutionError is extracted correctly from the Execution Manifest,
/// - non-configured ExecutionError is processed correctly to default executionError value 1.
/// Examplary Execution Manifest contains two StartupConfigurations, one with an ExecutionError and one without.
TEST(ExecExecutionManifestTest, ExecutionError)
{
    ara::exec::internal::config::ExecutionManifest executionManifest("execution_manifest_execution_error.json", {});

    const ara::core::Vector<StartupConfig> startupConfigs = executionManifest.GetStartupConfigs();
    ASSERT_EQ(startupConfigs.size(), 2);

    std::uint32_t executionErrorConfig1 = startupConfigs[0].executionError_;
    EXPECT_EQ(executionErrorConfig1, 5);

    std::uint32_t executionErrorConfig2 = startupConfigs[1].executionError_;
    EXPECT_EQ(executionErrorConfig2, 1);
}

/// Test that
/// - affiliation "CUSTOM_CLUSTER" is recognized correctly.
/// - affiliation "STATE_MANAGEMENT" (specified) is recognized correctly.
/// - non-configured affiliation is correctly recognized as an empty string.
/// The three examplary Execution Manifests have affiliations to "CUSTOM_CLUSTER", "STATE_MANAGEMENT" and no
/// affiliation.
TEST(ExecExecutionManifestTest, FunctionClusterAffiliation)
{
    ara::exec::internal::config::ExecutionManifest executionManifestCustomConfigured(
        "execution_manifest_function_cluster_affiliation_configured.json", {});

    ara::exec::internal::config::ExecutionManifest executionManifestNotConfigured(
        "execution_manifest_function_cluster_affiliation_not_configured.json", {});

    ara::exec::internal::config::ExecutionManifest executionManifestStateManagementConfigured(
        "execution_manifest_function_cluster_affiliation_StateManagement.json", {});

    const ara::core::String functionClusterAffiliationCustomConfigured
        = executionManifestCustomConfigured.GetFunctionClusterAffiliation();
    const ara::core::String functionClusterAffiliationNotConfigured
        = executionManifestNotConfigured.GetFunctionClusterAffiliation();
    const ara::core::String functionClusterAffiliationStateManagement
        = executionManifestStateManagementConfigured.GetFunctionClusterAffiliation();

    EXPECT_EQ(functionClusterAffiliationCustomConfigured, "CUSTOM_CLUSTER");
    EXPECT_EQ(functionClusterAffiliationNotConfigured, ara::core::String());
    EXPECT_EQ(functionClusterAffiliationStateManagement, "STATE_MANAGEMENT");
}

/// Test that
/// - for termination_behavior "PROCESS-IS-SELF-TERMINATING", this string is read from the Execution Manifest,
///- for termination_behavior "PROCESS-IS-NOT-SELF-TERMINATING", this string is read,
/// - for non-configured termination_behavior, an empty string is read.
/// The example Execution Manifest contains three StartupConfigs with two of them containing termination_behavior.
TEST(ExecExecutionManifestTest, TerminationBehavior)
{
    ara::exec::internal::config::ExecutionManifest executionManifest(
        "execution_manifest_termination_behavior.json", {});

    const ara::core::Vector<StartupConfig> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_EQ(startupConfigs.size(), 3);

    const ara::core::String terminationBehaviorConfig1 = startupConfigs[0].terminationBehaviorString_;
    const ara::core::String terminationBehaviorConfig2 = startupConfigs[1].terminationBehaviorString_;
    const ara::core::String terminationBehaviorConfig3 = startupConfigs[2].terminationBehaviorString_;

    EXPECT_EQ(terminationBehaviorConfig1, "PROCESS-IS-SELF-TERMINATING");
    EXPECT_EQ(terminationBehaviorConfig2, "PROCESS-IS-NOT-SELF-TERMINATING");
    EXPECT_EQ(terminationBehaviorConfig3, ara::core::String());
}
