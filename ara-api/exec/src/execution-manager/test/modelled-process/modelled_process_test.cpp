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
#include "ara/exec/internal/modelled_process.h"
#include "ara/exec/execution_client.h"
#include "posix_interface_mock.h"

std::uint8_t executionStateReturnValue_ = -1;

namespace test
{
using namespace ara::exec::internal;
using ::testing::Eq;

class EmModelledProcessTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        executionStateReturnValue_ = -1;
    }
};

/// Test that
/// - constructor of class ModelledProcess correctly processes the arguments and the Execution Manifest handed over
/// to it.
/// - public Set functions of class ModelledProcess work properly.
/// Test data and an examplary Execution Manifest are used to create a ModelledProcess instance.
/// Verify that the attributes are set correctly.
/// Verify that public Set functions work properly.
TEST(ExecModelledProcessTest, ExtractionStateManagementAffiliation)
{
    config::ExecutionManifest executionManifest("mp_execution_manifest_statemanagement.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();
    ASSERT_EQ(startupConfigs.size(), 2);

    ModelledProcess process1("/opt/DummyApplication/",
        "/opt/DummyApplication/bin/DummyApplication",
        "DummyApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>());

    EXPECT_EQ(process1.GetName(), "DummyApplication");
    EXPECT_EQ(process1.GetFunctionClusterAffiliation(), "STATE_MANAGEMENT");
    EXPECT_EQ(process1.GetExecutionError(), 1);
    EXPECT_EQ(process1.GetState(), ProcessState::kIdle);
    EXPECT_EQ(process1.GetTerminationCause(), TerminationCause::kNormalExit);
    EXPECT_EQ(process1.GetNumberOfRestartAttempts(), 0);
    EXPECT_TRUE(process1.IsPlatformApp());
    EXPECT_EQ(process1.GetConfigShortName(), "Config #1");

    ModelledProcess process2("/opt/DummyApplication/",
        "/opt/DummyApplication/bin/DummyApplication",
        "DummyApplication",
        executionManifest,
        startupConfigs[1],
        ara::core::Vector<ara::core::String>{});
    EXPECT_EQ(process2.GetExecutionError(), 42);
}

/// Further tests of class ModelledProcess with other process data and Execution Manifest entries.
TEST(ExecModelledProcessTest, ExtractionCustomClusterAffiliation)
{
    config::ExecutionManifest executionManifest("mp_execution_manifest_custom_affil_restart_attempts.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();
    ASSERT_EQ(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{});

    EXPECT_EQ(process.GetFunctionClusterAffiliation(), "CUSTOM_CLUSTER");
    EXPECT_EQ(process.GetNumberOfRestartAttempts(), 5);
}

TEST(ExecModelledProcessTest, ForkReturnTrue)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();

    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(true));
    EXPECT_TRUE(process.Start());
}

TEST(ExecModelledProcessTest, InvokeStartMultipleTimes)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();

    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(true));
    EXPECT_TRUE(process.Start());
    EXPECT_FALSE(process.Start());
}

TEST(ExecModelledProcessTest, ForkReturnFalse)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();

    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);
    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(-1));
    EXPECT_FALSE(process.Start());
}

TEST(ExecModelledProcessTest, SWS_EM_01402)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    config::ExecutionManifest executionManifest("does_not_report.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(true));
    EXPECT_EQ(process.GetState(), ProcessState::kIdle);
    EXPECT_EQ(process.Start(), true);
    EXPECT_EQ(process.GetState(), ProcessState::kRunning);
}

TEST(ExecModelledProcessTest, SWS_EM_01003)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(true));
    EXPECT_EQ(process.GetState(), ProcessState::kIdle);
    EXPECT_EQ(process.Start(), true);
    EXPECT_EQ(process.GetState(), ProcessState::kStarting);
}

TEST(ExecModelledProcessTest, ProcessStateSuccess)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(true));

    EXPECT_EQ(process.GetState(), ProcessState::kIdle);
    EXPECT_EQ(process.Start(), true);
    EXPECT_EQ(process.GetState(), ProcessState::kStarting);
    process.ProcessExecutionStateReport();
    EXPECT_EQ(process.GetState(), ProcessState::kRunning);
    EXPECT_CALL(*posix_interface, kill).WillOnce(testing::Return(0));
    process.Term();
    EXPECT_EQ(process.GetState(), ProcessState::kTerminating);
    EXPECT_CALL(*posix_interface, kill).WillOnce(testing::Return(-1));
    process.Kill();
    EXPECT_EQ(process.GetState(), ProcessState::kTerminated);
}

TEST_F(EmModelledProcessTest, ExecutionStateSuccess)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(true));
    EXPECT_EQ(process.Start(), true);
    process.ProcessExecutionStateReport();
    EXPECT_EQ(executionStateReturnValue_, static_cast<std::uint8_t>(ara::exec::ExecutionStateResponseStatus::kSuccess));
}

TEST_F(EmModelledProcessTest, ExecutionStatekInvalidTransition)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(true));
    EXPECT_EQ(process.Start(), true);
    process.ProcessExecutionStateReport();
    EXPECT_EQ(executionStateReturnValue_, static_cast<std::uint8_t>(ara::exec::ExecutionStateResponseStatus::kSuccess));
    process.ProcessExecutionStateReport();
    EXPECT_EQ(executionStateReturnValue_,
        static_cast<std::uint8_t>(ara::exec::ExecutionStateResponseStatus::kInvalidTransition));
}

TEST(ExecModelledProcessTest, Term_Starting)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(true));
    process.Start();
    EXPECT_CALL(*posix_interface, kill(Eq(1), Eq(SIGTERM))).WillOnce(::testing::Return(0));
    process.Term();
}

TEST(ExecModelledProcessTest, Term_Running)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(true));
    process.Start();
    process.ProcessExecutionStateReport();
    EXPECT_CALL(*posix_interface, kill(Eq(1), Eq(SIGTERM))).WillOnce(::testing::Return(0));
    process.Term();
}

TEST(ExecModelledProcessTest, kill_Starting)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(true));

    process.Start();
    EXPECT_CALL(*posix_interface, kill(Eq(1), Eq(SIGKILL))).WillOnce(::testing::Return(0));
    process.Kill();
}

TEST(ExecModelledProcessTest, kill_Running)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    EXPECT_CALL(*posix_interface, fork).WillOnce(testing::Return(true));

    process.Start();
    process.ProcessExecutionStateReport();
    EXPECT_CALL(*posix_interface, kill(Eq(1), Eq(SIGKILL))).WillOnce(::testing::Return(0));
    process.Kill();
}

TEST(ExecModelledProcessTest, Arguments)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();

    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);
    std::string expectedPath("/opt/AnotherApplication/bin/AnotherApplication");
    std::string expectedExecutableName("AnotherApplication");
    std::string expectedFirstArgument("firstArgument");
    ON_CALL(*posix_interface, fork).WillByDefault(testing::Return(0));
    ON_CALL(*posix_interface, getpid).WillByDefault(testing::Return(1));

    ON_CALL(*posix_interface, execv)
        .WillByDefault(::testing::Invoke([&expectedPath, &expectedExecutableName, &expectedFirstArgument](
                                             const char* path, char* const argv[]) -> int {
            EXPECT_EQ(path, expectedPath);
            EXPECT_EQ(argv[0], expectedExecutableName);
            EXPECT_EQ(argv[1], expectedFirstArgument);
            return 1;
        }));
    EXPECT_DEATH(process.Start(), "Explicit Operation Abortion:");
}

TEST(ExecModelledProcessTest, ProcessEnvironment)
{
    std::shared_ptr<POSIXInterfaceMock> posix_interface = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    config::ExecutionManifest executionManifest("reporting_behaviour.json", {});
    ara::core::Vector<config::StartupConfiguration> startupConfigs = executionManifest.GetStartupConfigs();
    std::string expectedKey("PHM_CONFIGURATION");
    std::string expectedValue("/opt/PhmDemo/etc/sample_phm.json");
    ASSERT_GE(startupConfigs.size(), 1);

    ModelledProcess process("/opt/AnotherApplication/",
        "/opt/AnotherApplication/bin/AnotherApplication",
        "AnotherApplication",
        executionManifest,
        startupConfigs[0],
        ara::core::Vector<ara::core::String>{},
        posix_interface);

    ON_CALL(*posix_interface, fork).WillByDefault(testing::Return(0));
    ON_CALL(*posix_interface, getpid).WillByDefault(testing::Return(1));
    ON_CALL(*posix_interface, execv).WillByDefault(::testing::Return(1));
    ON_CALL(*posix_interface, setenv)
        .WillByDefault(
            ::testing::Invoke([&expectedKey, &expectedValue](const char* key, const char* value, int overwrite) -> int {
                EXPECT_EQ(key, expectedKey);
                EXPECT_EQ(value, expectedValue);
                return 1;
            }));
    EXPECT_DEATH(process.Start(), "Explicit Operation Abortion:");
}
}  // namespace test
