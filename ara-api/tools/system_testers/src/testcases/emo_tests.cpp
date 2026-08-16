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

#define WITH_PRINTS 1

#include <thread>  // NOLINT - no unapproved header for used compiler
#include <chrono>  // NOLINT - no unapproved header for used compiler
#include <cstring>
#include <iostream>
#include <list>

#include "diagnostic_tester.h"
#include "gtest/gtest.h"
#include "tester_utils.h"
#include "dlt_message_wrapper.h"
#include "dlt_tester.h"
#include "dlt_tester_utils.h"

using APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::SessionType;
using APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::TesterPresentSubFunction;
using APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::RoutineServiceSubFunction;

using APD::SYSTEMTEST::FRAMEWORK::DLT::DltMessageWrapper;
using APD::SYSTEMTEST::FRAMEWORK::DLT::DltTester;
using APD::SYSTEMTEST::FRAMEWORK::DLT::LogLevel;

namespace APD
{
namespace SYSTEMTEST
{
namespace TESTCASES
{
namespace EMO
{

/// for both MachineStateRemoteControl and DLT
/// @brief IP address as string of ECU
constexpr auto kIpAddressEcu1 = "192.168.7.12";

/// for State Manager & Diag service
constexpr uint16_t StateManagerService = 13u;
/// @brief Test Context ID for DFLT (default)
constexpr auto contextIdDflt = "DFLT";
/// @brief Test Application ID for StateManager App
constexpr auto applicationIdSMApp = "STMR";
/// @brief Test Application ID for StateManager App
constexpr auto applicationIdEXEC = "EXEC";
/// @brief Test Context ID for StateManager
constexpr auto contextIdEM = "EM";

/// @brief Time (in milliseconds) to wait after diag connection
constexpr uint16_t waitTime = 2000u;

/// @brief Time (in milliseconds) to wait after requested machine state change
constexpr uint16_t waitAfterMachineStateChange = 4000u;

/// @brief struct for EMOApp
typedef struct
{
    const std::string appId;
    const std::string ctxId;
    uint8_t logLevel;
} emoappLogSetting;

std::string systemTestFG
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/SystemTestFunctionGroup";
std::string systemTestFG1
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/SystemTestFunctionGroup1";
std::string systemTestFG2
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/SystemTestFunctionGroup2";

namespace SystemTestFG
{
std::string off = "Off";
// std::string startup = "Startup";
std::string stc1_driving = "STC_EMO_00001_Driving";
std::string stc1_parking = "STC_EMO_00001_Parking";
std::string stc1_shutdown = "STC_EMO_00001_Shutdown";
std::string stc1_startup = "STC_EMO_00001_Parking";
std::string stc1_restart = "STC_EMO_00001_Restart";
std::string stc2_startup = "STC_EMO_00002_Startup";
std::string stc2_driving = "STC_EMO_00002_Driving";
std::string stc2_shutdown = "STC_EMO_00002_Shutdown";
std::string stc3_startup = "STC_EMO_00003_Startup";
std::string stc3_driving = "STC_EMO_00003_Driving";
std::string stc3_parking = "STC_EMO_00003_Parking";
std::string stc3_shutdown = "STC_EMO_00003_Shutdown";
std::string stc4_startup = "STC_EMO_00004_Startup";
std::string stc4_driving = "STC_EMO_00004_Driving";
std::string stc4_parking = "STC_EMO_00004_Parking";
std::string stc4_shutdown = "STC_EMO_00004_Shutdown";
std::string stc4_restart = "STC_EMO_00004_Restart";
// add FGState
}  // namespace SystemTestFG

namespace SystemTestFG1
{
std::string off = "Off";
std::string stc2_running = "STC_EMO_00002_Running";
std::string stc2_fallback = "STC_EMO_00002_Fallback";
std::string stc2_diag = "STC_EMO_00002_Diag";
std::string stc4_on = "STC_EMO_00004_On";
std::string stc4_activate = "STC_EMO_00004_Activate";
}  // namespace SystemTestFG1

namespace SystemTestFG2
{
std::string off = "Off";
std::string stc2_on = "STC_EMO_00002_On";
std::string stc2_activate = "STC_EMO_00002_Activate";
std::string stc4_on = "STC_EMO_00004_On";
}  // namespace SystemTestFG2

/// @brief Contains system test for Execution Management.
class EMOTest : public ::testing::Test
{
protected:
    /// @brief Constructor
    /// @return none
    EMOTest()
    { }

    /// @brief Destructor
    /// @return none
    virtual ~EMOTest()
    { }

    /// @brief Initialization for the test cases
    ///
    /// @return none
    void SetUp()
    { }

    /// @brief Deinitialization for the test cases
    ///
    /// @return none
    void TearDown()
    { }

    /// @brief function for check EMOApp starts
    bool checkAppStartMessage(emoappLogSetting app)
    {
        std::list<DltMessageWrapper> messageList;
        logTester.GetMessageList(&messageList, app.appId, app.ctxId, app.logLevel, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            if (s.find("EMOApp " + app.ctxId + " starts") != std::string::npos) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                return true;
            }
        }
        return false;
    }

    /// @brief function for check EMOApp shutdown
    bool checkAppShutdownMessage(emoappLogSetting app)
    {
        std::list<DltMessageWrapper> messageList;
        logTester.GetMessageList(&messageList, app.appId, app.ctxId, app.logLevel, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            if (s.find("EMOApp " + app.ctxId + " shutdown") != std::string::npos) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                return true;
            }
        }
        return false;
    }

    void pushFGState2queue(std::vector<uint8_t>* routineServiceInput,
        const std::string& fg_name,
        const std::string& state_name)
    {
        std::string req_state = fg_name + "." + state_name;
        for (uint8_t i = 0; i < req_state.size(); i++) {
            routineServiceInput->push_back(static_cast<uint8_t>(req_state.at(i)));
        }
    };

    std::string FGStateTransitionMsg(const std::string& fg_name, const std::string& state_name)
    {
        return "State " + fg_name + "." + state_name + " successfully activated.";
    };

    /// @brief function for check EMOApp pid
    int checkPIDMessage(emoappLogSetting app, const std::string& type)
    {
        std::list<DltMessageWrapper> messageList;
        logTester.GetMessageList(&messageList, app.appId, app.ctxId, app.logLevel, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            if (s.find("EMOApp " + app.ctxId + " " + type + " = ") != std::string::npos) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                int buf = s.find("EMOApp " + app.ctxId + " " + type + " = ") + 19;
                if (s[buf] == '-') {
                    return -1;
                } else {
                    return std::stoi(s.substr(buf, 1));
                }
            }
        }
        return 0;
    }

    /// @brief function for check Sche
    bool checkSchedPolicyMessage(emoappLogSetting app, const std::string& policy)
    {
        std::list<DltMessageWrapper> messageList;
        logTester.GetMessageList(&messageList, app.appId, app.ctxId, app.logLevel, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            if (s.find("EMOApp " + app.ctxId + " scheduring policy") != std::string::npos) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                int buf = s.find("EMOApp " + app.ctxId + " scheduring policy") + 31;
                if (s.substr(buf) == policy) {
                    return true;
                }
            }
        }
        return false;
    }

    /// @brief function for check Sche
    bool checkSchedPriorityMessage(emoappLogSetting app, int priority)
    {
        std::list<DltMessageWrapper> messageList;
        logTester.GetMessageList(&messageList, app.appId, app.ctxId, app.logLevel, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            if (s.find("EMOApp " + app.ctxId + " scheduring priority") != std::string::npos) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                int buf = s.find("EMOApp " + app.ctxId + " scheduring priority") + 33;
                if (stoi(s.substr(buf)) == priority) {
                    return true;
                }
            }
        }
        return false;
    }

    /// @brief Testframework instance for logging communication with ECU
    APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::DiagnosticTester diagTest1;

    /// @brief Testframework instance for logging communication with ECU
    DltTester logTester;
};

emoappLogSetting stc1_app2 = {"EM12", "CTX2", LogLevel::Info};

emoappLogSetting stc1_app3 = {"EM13", "CTX3", LogLevel::Info};

emoappLogSetting stc1_app4 = {"EM14", "CTX4", LogLevel::Info};

emoappLogSetting stc1_app5 = {"EM15", "CTX5", LogLevel::Info};

emoappLogSetting stc1_emoapps[] = {stc1_app2, stc1_app3, stc1_app4, stc1_app5};

emoappLogSetting stc2_app2 = {"EM22", "CTX2", LogLevel::Info};

emoappLogSetting stc2_app3 = {"EM23", "CTX3", LogLevel::Info};

emoappLogSetting stc2_app4 = {"EM24", "CTX4", LogLevel::Info};

emoappLogSetting stc2_app5 = {"EM25", "CTX5", LogLevel::Info};

emoappLogSetting stc2_app6 = {"EM26", "CTX6", LogLevel::Info};

emoappLogSetting stc2_emoapps[] = {stc2_app2, stc2_app3, stc2_app4, stc2_app5, stc2_app6};

emoappLogSetting stc3_app2 = {"EM32", "CTX2", LogLevel::Info};

emoappLogSetting stc3_app3 = {"EM33", "CTX3", LogLevel::Info};

emoappLogSetting stc3_app4 = {"EM34", "CTX4", LogLevel::Info};

emoappLogSetting stc3_app5 = {"EM35", "CTX5", LogLevel::Info};

emoappLogSetting stc3_emoapps[] = {stc3_app2, stc3_app3, stc3_app4, stc3_app5};

emoappLogSetting stc4_app2 = {"EM42", "CTX2", LogLevel::Info};

emoappLogSetting stc4_app3 = {"EM43", "CTX3", LogLevel::Info};

emoappLogSetting stc4_app4 = {"EM44", "CTX4", LogLevel::Info};

emoappLogSetting stc4_app5 = {"EM45", "CTX5", LogLevel::Info};

emoappLogSetting stc4_emoapps[] = {stc4_app2, stc4_app3, stc4_app4, stc4_app5};

///
/// @brief Test case STS_EMO_00001 application process startup
///
/// @note
///
///
TEST_F(EMOTest, STS_EMO_00001)
{
    /// @test Step0-0 - Preparation of test (Connect to ECU1 and setup diag service)
    bool rv = false;
    bool ecu1DiagConnnectionState = false;
    bool ecu1LogConnnectionState = false;
    bool ecu1ExtendedDiagnosticSession;
    std::vector<uint8_t> routineServiceResult;
    std::vector<uint8_t> routineServiceInput;
    std::list<DltMessageWrapper> messageList;

    ecu1DiagConnnectionState = diagTest1.Connect(kIpAddressEcu1);
    ASSERT_TRUE(ecu1DiagConnnectionState);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
    ASSERT_TRUE(ecu1ExtendedDiagnosticSession);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
    ASSERT_TRUE(rv);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    ecu1LogConnnectionState = logTester.Connect(kIpAddressEcu1);
    ASSERT_TRUE(ecu1LogConnnectionState);
    for (auto&& app : stc1_emoapps) {
        rv = logTester.SetLogLevel(app.appId, app.ctxId, app.logLevel);
        ASSERT_TRUE(rv);
    }

    /// @test Step0-1 change state SystemFG to startup
    if (rv && ecu1DiagConnnectionState && ecu1LogConnnectionState) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG, SystemTestFG::stc1_startup);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG, SystemTestFG::stc1_startup)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
        EXPECT_TRUE(rv);
    }

    /// @test Step1&2 - Request change of Machine State to Parking for ECU1.
    logTester.ClearLogMessages();
    routineServiceInput.clear();
    pushFGState2queue(&routineServiceInput, systemTestFG, SystemTestFG::stc1_parking);
    rv = diagTest1.RoutineService(
        RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
    EXPECT_TRUE(rv);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

    logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
    for (DltMessageWrapper m : messageList) {
        std::string s = m.GetText();
        rv = (s.find(FGStateTransitionMsg(systemTestFG, SystemTestFG::stc1_parking)) != std::string::npos);
        if (rv) {
            T_UTILS_PRINT("Detected log: \"" + s + "\"");
            break;
        }
    }
    EXPECT_TRUE(rv);

    if (rv && ecu1LogConnnectionState) {
        /// @test Step3 check not EMOApp02 running
        EXPECT_TRUE(!checkAppStartMessage(stc1_app2));

        /// @test Step4 check not EMOApp03 running
        EXPECT_TRUE(!checkAppStartMessage(stc1_app3));

        /// @test Step5 check not EMOApp04 running
        EXPECT_TRUE(!checkAppStartMessage(stc1_app4));

        /// @test Step6 check not EMOApp05 running
        EXPECT_TRUE(!checkAppStartMessage(stc1_app5));
    }

    /// @test Step7&8 - Request change of Machine State to Driving for ECU1.
    if (rv && ecu1DiagConnnectionState && ecu1LogConnnectionState) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG, SystemTestFG::stc1_driving);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG, SystemTestFG::stc1_driving)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
        EXPECT_TRUE(rv);
    }

    if (rv && ecu1LogConnnectionState) {
        /// @test Step9 check EMOApp02 starts
        EXPECT_TRUE(checkAppStartMessage(stc1_app2));

        /// @test Step10 check EMOApp03 starts
        EXPECT_TRUE(checkAppStartMessage(stc1_app3));

        /// @test Step11 check EMOApp04 starts
        EXPECT_TRUE(checkAppStartMessage(stc1_app4));

        /// @test Step12 check EMOApp05 starts
        EXPECT_TRUE(checkAppStartMessage(stc1_app5));
    }

    /// Step final - Request change of all SystemFGState to Off for ECU1.
    /// @test Step final-0 SystemFG to off
    if (ecu1DiagConnnectionState && ecu1ExtendedDiagnosticSession) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG, SystemTestFG::off);
        diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG, SystemTestFG::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
    }
    /// @test Step final-2 SystemFG1 to Off
    if (ecu1ExtendedDiagnosticSession) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG1, SystemTestFG1::off);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG1, SystemTestFG1::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
    }
    /// @test Step final-3 SystemFG2 to Off
    if (ecu1DiagConnnectionState && ecu1ExtendedDiagnosticSession) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG2, SystemTestFG2::off);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG2, SystemTestFG2::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
    }
    logTester.Disconnect();
    diagTest1.Disconnect();
}

TEST_F(EMOTest, STS_EMO_00002)
{

    /// @test Step0-0 - Preparation of test (Connect to ECU1 and setup diag service)
    bool rv = false;
    bool ecu1DiagConnnectionState = false;
    bool ecu1LogConnnectionState = false;
    bool ecu1ExtendedDiagnosticSession;
    std::vector<uint8_t> routineServiceResult;
    std::vector<uint8_t> routineServiceInput;
    std::list<DltMessageWrapper> messageList;

    ecu1DiagConnnectionState = diagTest1.Connect(kIpAddressEcu1);
    ASSERT_TRUE(ecu1DiagConnnectionState);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
    ASSERT_TRUE(ecu1ExtendedDiagnosticSession);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
    ASSERT_TRUE(rv);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    ecu1LogConnnectionState = logTester.Connect(kIpAddressEcu1);
    ASSERT_TRUE(ecu1LogConnnectionState);
    for (auto&& app : stc1_emoapps) {
        rv = logTester.SetLogLevel(app.appId, app.ctxId, app.logLevel);
        ASSERT_TRUE(rv);
    }

    /// @test Step0-1 change SystemFGs state to driving
    if (rv) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG, SystemTestFG::stc1_driving);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG, SystemTestFG::stc1_driving)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
        EXPECT_TRUE(rv);
    }

    if (rv && ecu1LogConnnectionState) {
        EXPECT_TRUE(checkAppStartMessage(stc1_app2));
        EXPECT_TRUE(checkAppStartMessage(stc1_app3));
        EXPECT_TRUE(checkAppStartMessage(stc1_app4));
        EXPECT_TRUE(checkAppStartMessage(stc1_app5));
    }

    /// @test Step1&2 - Request change of Machine State to Shutdown for ECU1.
    logTester.ClearLogMessages();
    routineServiceInput.clear();
    pushFGState2queue(&routineServiceInput, systemTestFG, SystemTestFG::stc1_shutdown);
    rv = diagTest1.RoutineService(
        RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
    EXPECT_TRUE(rv);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

    logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
    for (DltMessageWrapper m : messageList) {
        std::string s = m.GetText();
        rv = (s.find(FGStateTransitionMsg(systemTestFG, SystemTestFG::stc1_shutdown)) != std::string::npos);
        if (rv) {
            T_UTILS_PRINT("Detected log: \"" + s + "\"");
            break;
        }
    }
    EXPECT_TRUE(rv);

    if (rv) {
        /// @test Step3 check EMOApp02-05 shutdown
        EXPECT_TRUE(checkAppShutdownMessage(stc1_app2));
        EXPECT_TRUE(checkAppShutdownMessage(stc1_app3));
        EXPECT_TRUE(checkAppShutdownMessage(stc1_app4));
        EXPECT_TRUE(checkAppShutdownMessage(stc1_app5));
    }

    /// Step final - Request change of all SystemFGState to Off for ECU1.
    /// @test Step final-0 SystemFG to off
    if (ecu1ExtendedDiagnosticSession) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG, SystemTestFG::off);
        diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG, SystemTestFG::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
    }
    /// @test Step final-2 SystemFG1 to Off
    if (ecu1DiagConnnectionState && ecu1ExtendedDiagnosticSession) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG1, SystemTestFG1::off);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG1, SystemTestFG1::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
    }
    /// @test Step final-3 SystemFG2 to Off
    if (ecu1ExtendedDiagnosticSession) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG2, SystemTestFG2::off);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG2, SystemTestFG2::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
    }
    logTester.Disconnect();
    diagTest1.Disconnect();
}

TEST_F(EMOTest, STS_EMO_00004)
{

    /// @test Step0-0 - Preparation of test (Connect to ECU1 and setup diag service)
    bool rv = false;
    bool ecu1DiagConnnectionState = false;
    bool ecu1LogConnnectionState = false;
    bool ecu1ExtendedDiagnosticSession;
    std::vector<uint8_t> routineServiceResult;
    std::vector<uint8_t> routineServiceInput;
    std::list<DltMessageWrapper> messageList;

    ecu1DiagConnnectionState = diagTest1.Connect(kIpAddressEcu1);
    ASSERT_TRUE(ecu1DiagConnnectionState);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
    ASSERT_TRUE(ecu1ExtendedDiagnosticSession);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
    ASSERT_TRUE(rv);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    ecu1LogConnnectionState = logTester.Connect(kIpAddressEcu1);
    ASSERT_TRUE(ecu1LogConnnectionState);
    for (auto&& app : stc2_emoapps) {
        rv = logTester.SetLogLevel(app.appId, app.ctxId, app.logLevel);
        ASSERT_TRUE(rv);
    }

    /// @test Step0-1 change state SystemFG to off
    if (rv) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG, SystemTestFG::off);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG, SystemTestFG::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
        EXPECT_TRUE(rv);
    }

    /// @test Step0-2 SystemFG1 to Off
    if (rv && ecu1LogConnnectionState) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG1, SystemTestFG1::off);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG1, SystemTestFG1::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
        EXPECT_TRUE(rv);
    }

    /// @test Step0-3 change SystemFG2 to Off
    if (rv) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG2, SystemTestFG2::off);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG2, SystemTestFG2::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
        EXPECT_TRUE(rv);
    }

    /// @test Step1&2 - Request change of SystemTestFG2 to On for ECU1.
    logTester.ClearLogMessages();
    routineServiceInput.clear();
    pushFGState2queue(&routineServiceInput, systemTestFG2, SystemTestFG2::stc2_on);
    rv = diagTest1.RoutineService(
        RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
    EXPECT_TRUE(rv);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

    logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
    for (DltMessageWrapper m : messageList) {
        std::string s = m.GetText();
        rv = (s.find(FGStateTransitionMsg(systemTestFG2, SystemTestFG2::stc2_on)) != std::string::npos);
        if (rv) {
            T_UTILS_PRINT("Detected log: \"" + s + "\"");
            break;
        }
    }
    EXPECT_TRUE(rv);

    if (rv && ecu1LogConnnectionState) {
        /// @test Step3 check EMOApp05 starts
        rv = checkAppStartMessage(stc2_app5);
        EXPECT_TRUE(rv);
    }

    /// @test Step4&5 - Request change of SystemTestFG2 to Activate for ECU1.
    logTester.ClearLogMessages();
    routineServiceInput.clear();
    pushFGState2queue(&routineServiceInput, systemTestFG2, SystemTestFG2::stc2_activate);
    rv = diagTest1.RoutineService(
        RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
    EXPECT_TRUE(rv);
    std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

    logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
    for (DltMessageWrapper m : messageList) {
        std::string s = m.GetText();
        rv = (s.find(FGStateTransitionMsg(systemTestFG2, SystemTestFG2::stc2_activate)) != std::string::npos);
        if (rv) {
            T_UTILS_PRINT("Detected log: \"" + s + "\"");
            break;
        }
    }
    EXPECT_TRUE(rv);

    if (rv) {
        /// @test Step6 check EMOApp06 starts
        rv = checkAppStartMessage(stc2_app6);
        EXPECT_TRUE(rv);
    }

    /// Step final - Request change of all SystemFGState to Off for ECU1.
    /// @test Step final-0 SystemFG to off
    if (ecu1ExtendedDiagnosticSession) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG, SystemTestFG::off);
        diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG, SystemTestFG::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
    }
    /// @test Step final-2 SystemFG1 to Off
    if (ecu1DiagConnnectionState && ecu1ExtendedDiagnosticSession) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG1, SystemTestFG1::off);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG1, SystemTestFG1::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
    }
    /// @test Step final-3 SystemFG2 to Off
    if (ecu1ExtendedDiagnosticSession) {
        routineServiceInput.clear();
        pushFGState2queue(&routineServiceInput, systemTestFG2, SystemTestFG2::off);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitAfterMachineStateChange));

        logTester.GetMessageList(&messageList, applicationIdEXEC, contextIdEM, LogLevel::Info, false);
        for (DltMessageWrapper m : messageList) {
            std::string s = m.GetText();
            rv = (s.find(FGStateTransitionMsg(systemTestFG2, SystemTestFG2::off)) != std::string::npos);
            if (rv) {
                T_UTILS_PRINT("Detected log: \"" + s + "\"");
                break;
            }
        }
    }
    logTester.Disconnect();
    diagTest1.Disconnect();
}

}  // namespace EMO
}  // namespace TESTCASES
}  // namespace SYSTEMTEST
}  // namespace APD
