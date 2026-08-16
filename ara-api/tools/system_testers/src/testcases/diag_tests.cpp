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

///
/// @brief   System Test cases for Diagnostic
/// @note    Project: Adaptive Platform Test Applications
/// @ingroup System_Test
///

#include <thread>  // NOLINT - no unapproved header for used compiler
#include <chrono>  // NOLINT - no unapproved header for used compiler
#include <cstring>
#include <iostream>

#include "diagnostic_tester.h"
#include "gtest/gtest.h"
#include "tester_utils.h"

using APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::SessionType;
using APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::SessionType;
using APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::RoutineServiceSubFunction;

namespace APD
{
namespace SYSTEMTEST
{
namespace TESTCASES
{
namespace DIAG
{

enum TesterPresentSubFunction : uint8_t
{
    ZeroSubFunction = 0x00u,
    ZeroSubFunctionSuppressPosRsp = 0x80u
};

constexpr uint16_t StateManagerService = 13u;

constexpr uint16_t waitTime = 2000u;
/// @brief IP address as string of ECU1
constexpr auto kIpAddressEcu1 = "192.168.7.12";
/// @brief Data identifier for numDIAGTestresult
constexpr uint16_t kDIDNumDIAGTestResult = 33u;
/// @brief Add to Result Data
constexpr uint8_t kAddValue = 0x03u;

std::string startState
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/CMTestCase1FG.On";
std::string endState
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/CMTestCase1FG.Shutdown";

/// @brief Contains system test for DIAG System Tests.
class DIAGTest : public ::testing::Test
{
protected:
    /// @brief Constructor
    /// @return none
    DIAGTest()
    { }

    /// @brief Destructor
    /// @return none
    virtual ~DIAGTest()
    { }

    /// @brief Initialization for the test cases
    /// @return none
    virtual void SetUp()
    { }

    /// @brief Deinitialization for the test cases
    /// @return none
    virtual void TearDown()
    { }

    /// @brief Testframework instance for UDS communication with ECU1
    APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::DiagnosticTester diagTest1;
};

///
/// @brief Test case STS_DIAG_00001<br>
/// Utilization of Diagnostic service ReadDataByIdentifier
/// (0x22) by external Tester via UDS messages over DoIP.
/// @par Information for understanding implemention from specitication
/// - Configuration Parameters
///  - [Diagnostic Tester] is "diag_tests.cpp" in this implementaion..
///  - [DIAGApp01] is DIAGApp01.
///  - In this test, Test Steps are executed automatically and just get the results.
/// @par Deviation from system test specification
/// - Non
/// @par Test result
/// - First time	:initValue
/// - Secound time 	:initValue + 0x03
/// - Third time	:initValue + 0x03 + 0x03

TEST_F(DIAGTest, STS_DIAG_00001)
{
    std::vector<uint8_t> receivedData;
    uint8_t initValue;
    uint8_t addedValue;
    bool ecu1ExtendedDiagnosticSession = false;

    // @test Step1 - Connect to ECU1
    bool rv = diagTest1.Connect(kIpAddressEcu1);

    std::vector<uint8_t> routineServiceResult;
    std::vector<uint8_t> routineServiceInput;

    ASSERT_TRUE(rv);

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    // Extend Session
    if (rv) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
        rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and diagApp01 will start
    if (rv && ecu1ExtendedDiagnosticSession) {

        for (uint8_t i = 0; i < startState.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(startState.at(i)));
        }

        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    if (rv) {

        rv = diagTest1.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

        // @test Step3 - Read value
        rv = diagTest1.ReadDid(kDIDNumDIAGTestResult, &receivedData);

        EXPECT_TRUE(rv);

        initValue = (uint8_t)receivedData[0];

        T_UTILS_PRINT("[TestResult1]:" + std::to_string(initValue));

        std::this_thread::sleep_for(std::chrono::milliseconds(2000u));

        // @test Step5 - Read value + delta
        rv = diagTest1.ReadDid(kDIDNumDIAGTestResult, &receivedData);

        EXPECT_TRUE(rv);

        addedValue = (uint8_t)receivedData[0];

        // @test Step9 - Check value + delta
        EXPECT_TRUE(addedValue == (initValue + kAddValue));

        T_UTILS_PRINT("[TestResult2]:" + std::to_string(addedValue));

        std::this_thread::sleep_for(std::chrono::milliseconds(2000u));

        // @test Step5 - Read value + delta + delta
        rv = diagTest1.ReadDid(kDIDNumDIAGTestResult, &receivedData);

        EXPECT_TRUE(rv);

        addedValue = (uint8_t)receivedData[0];

        // @test Step9 - Check value + delta + delta
        EXPECT_TRUE(addedValue == (initValue + kAddValue + kAddValue));

        T_UTILS_PRINT("[TestResult3]:" + std::to_string(addedValue));

        // Extend Session
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
        rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

        // StateManager Service wil be called to change state and diagApp01 will close
        if (rv && ecu1ExtendedDiagnosticSession) {

            routineServiceInput.clear();

            for (uint8_t i = 0; i < endState.size(); i++) {
                routineServiceInput.push_back(static_cast<uint8_t>(endState.at(i)));
            }

            rv = diagTest1.RoutineService(RoutineServiceSubFunction::StartRoutine,
                StateManagerService,
                &routineServiceInput,
                &routineServiceResult);
            EXPECT_TRUE(rv);
            std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
        }

        rv = diagTest1.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // disconnect to ECU1
    diagTest1.Disconnect();
}

}  // namespace DIAG
}  // namespace TESTCASES
}  // namespace SYSTEMTEST
}  // namespace APD
