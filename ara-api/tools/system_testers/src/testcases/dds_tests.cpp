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

#include <string>
#include <thread>
#include <chrono>
#include <stdint.h>
#include <gtest/gtest.h>
#include <iostream>

#include "tester_utils.h"
#include "dds1_test_app.h"
#include "dds2_test_app.h"
#include "dds3_test_app.h"

#include "diagnostic_tester.h"

/// @brief   System Testcases for DDS
/// @note    Project: Adaptive Platform Test Applications
/// @ingroup System_Test

#define SERVER_PORT1 16001U
#define SERVER_PORT2 16002U
#define SERVER_PORT3 16003U

#define SERVER_ADDR1 "192.168.7.12"
#define SERVER_ADDR2 "192.168.7.14"

using APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::SessionType;
using APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::RoutineServiceSubFunction;
using SYSTEMTEST::FRAMEWORK::DDS::Dds01TestApp;
using SYSTEMTEST::FRAMEWORK::DDS::Dds02TestApp;
using SYSTEMTEST::FRAMEWORK::DDS::Dds03TestApp;

namespace APD
{
namespace SYSTEMTEST
{
namespace TESTCASES
{
namespace DDS
{

enum TesterPresentSubFunction : uint8_t
{
    ZeroSubFunction = 0x00u,
    ZeroSubFunctionSuppressPosRsp = 0x80u
};

constexpr uint16_t StateManagerService = 13u;
constexpr uint16_t waitTime = 2500u;

// DDSApp01 utils

constexpr uint8_t OFFER_DDSSERVICE1 = 0u;
constexpr uint8_t OFFER_DDSSERVICE2 = 1u;
constexpr uint8_t OFFER_DDSSERVICE3 = 2u;
constexpr uint8_t OFFER_DDSSERVICE4 = 3u;
constexpr uint8_t OFFER_DDSSERVICE5 = 4u;

constexpr uint8_t SEND_DDSSERVICE1 = 5u;
constexpr uint8_t SEND_DDSSERVICE2 = 6u;

constexpr uint8_t STOP_DDSSERVICE1 = 7u;
constexpr uint8_t STOP_DDSSERVICE2 = 8u;
constexpr uint8_t STOP_DDSSERVICE3 = 9u;
constexpr uint8_t STOP_DDSSERVICE4 = 10u;
constexpr uint8_t STOP_DDSSERVICE5 = 11u;

constexpr uint8_t UPDATE_DDSSERVICE3 = 14u;

// DDSApp02,03 utils

constexpr uint8_t FIND_DDSSERVICE1 = 0u;
constexpr uint8_t FIND_DDSSERVICE2 = 1u;
constexpr uint8_t FIND_DDSSERVICE3 = 2u;
constexpr uint8_t FIND_DDSSERVICE4 = 3u;
constexpr uint8_t FIND_DDSSERVICE5 = 4u;

constexpr uint8_t CALL_DDSSERVICE4 = 5u;
constexpr uint8_t CALL_DDSSERVICE5 = 6u;

constexpr uint8_t STOPSENDING_SERVICE1 = 12u;
constexpr uint8_t STOPSENDING_SERVICE2 = 13u;

constexpr uint8_t SUBSCRIBE_DDSSERVICE1 = 14u;
constexpr uint8_t SUBSCRIBE_DDSSERVICE2 = 15u;
constexpr uint8_t SUBSCRIBE_DDSSERVICE3 = 16u;

constexpr uint8_t GETVALUE_DDSSERVICE3 = 17u;
constexpr uint8_t SETVALUE_DDSSERVICE3 = 18u;

constexpr uint8_t REQUEST_RESULTS_TC1 = 20u;
constexpr uint8_t REQUEST_RESULTS_TC2_1 = 21u;
constexpr uint8_t REQUEST_RESULTS_TC2_2 = 31u;
constexpr uint8_t REQUEST_RESULTS_TC3 = 22u;
constexpr uint8_t REQUEST_RESULTS_TC4 = 23u;

std::string startStateEcu1_t1
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/"
      "SystemTestFunctionGroup.STS_DDS_00001";
std::string startStateEcu2_t1
    = "/apd/Machines/testSuiteEcu2Machine/FunctionGroupSets/testSuiteEcu2FunctionGroups/"
      "SystemTestFunctionGroup.STS_DDS_00001";
std::string startStateEcu1_t2
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/"
      "SystemTestFunctionGroup.STS_DDS_00002";
std::string startStateEcu2_t2
    = "/apd/Machines/testSuiteEcu2Machine/FunctionGroupSets/testSuiteEcu2FunctionGroups/"
      "SystemTestFunctionGroup.STS_DDS_00002";
std::string startStateEcu1_t3
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/"
      "SystemTestFunctionGroup.STS_DDS_00003";
std::string startStateEcu2_t3
    = "/apd/Machines/testSuiteEcu2Machine/FunctionGroupSets/testSuiteEcu2FunctionGroups/"
      "SystemTestFunctionGroup.STS_DDS_00003";
std::string startStateEcu1_t4
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/"
      "SystemTestFunctionGroup.STS_DDS_00004";
std::string startStateEcu2_t4
    = "/apd/Machines/testSuiteEcu2Machine/FunctionGroupSets/testSuiteEcu2FunctionGroups/"
      "SystemTestFunctionGroup.STS_DDS_00004";
std::string endStateEcu1
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/SystemTestFunctionGroup.Off";
std::string endStateEcu2
    = "/apd/Machines/testSuiteEcu2Machine/FunctionGroupSets/testSuiteEcu2FunctionGroups/SystemTestFunctionGroup.Off";

/// Contains the integration tests for DDS services in the ADP.
class DDSTest : public ::testing::Test
{
public:
    /// @brief DDS test constructor.
    DDSTest();
    /// @brief DDS test destructor.
    virtual ~DDSTest();

    /// @brief Initialize test cases
    virtual void SetUp();
    /// @brief Deinitialize test cases
    virtual void TearDown();

    /// @brief Testframework instance for UDS communication with ECU1
    APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::DiagnosticTester diagTest1;
    APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::DiagnosticTester diagTest2;
};

/// @brief DDS test constructor.
DDSTest::DDSTest()
{ }

/// @brief DDS test destructor.
DDSTest::~DDSTest()
{ }

/// @brief Initialize test cases
void DDSTest::SetUp()
{ }

/// @brief Deinitialize test cases
void DDSTest::TearDown()
{ }

///
/// @brief Test case STS_DDS_00001
/// To verify that the applications are able to receive notifications as well as
/// service discovery communication work for Events.
/// @par Information for understanding implemention from specitication
/// - Configuration Parameters
///  - [SERVICE1] is "ddsApp01" in this implementation.
///  - [SERVICE2] is "ddsApp01" in this implementation.
///  - [DDS1] is "ECU1" in this implementation.
///  - [DDS2] is "ECU1" in this implementation.
///  - [DDS3] is "ECU2" in this implementation.
/// - Pre-conditions
///  - [DDS Tester] is "dds_tests.cpp" in this implementation.
/// @par Deviation from system test specification
/// none
/// @par Limitation
/// none
///
TEST_F(DDSTest, STS_DDS_00001)
{
    bool rv1 = false;
    bool rv2 = false;
    bool ecu1ExtendedDiagnosticSession = false;
    bool ecu2ExtendedDiagnosticSession = false;

    rv1 = diagTest1.Connect(SERVER_ADDR1);
    EXPECT_TRUE(rv1);

    rv2 = diagTest2.Connect(SERVER_ADDR2);
    EXPECT_TRUE(rv2);

    std::vector<uint8_t> routineServiceResult1;
    std::vector<uint8_t> routineServiceInput1;

    std::vector<uint8_t> routineServiceResult2;
    std::vector<uint8_t> routineServiceInput2;

    // Step1: [DDSTester] request the machine state change on [ECU1] and [ECU2]

    // Extend Session
    if (rv1) {
        T_UTILS_PRINT("Extend Session");
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        rv1 = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp01,02 will start
    if (rv1 && ecu1ExtendedDiagnosticSession) {
        for (uint8_t i = 0; i < startStateEcu1_t1.size(); i++) {
            routineServiceInput1.push_back(static_cast<uint8_t>(startStateEcu1_t1.at(i)));
        }

        rv1 = diagTest1.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput1,
            &routineServiceResult1);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // Extend Session
    if (rv2) {
        T_UTILS_PRINT("Extented Session");
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        rv2 = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp03 will start
    if (rv2 && ecu2ExtendedDiagnosticSession) {
        for (uint8_t i = 0; i < startStateEcu2_t1.size(); i++) {
            routineServiceInput2.push_back(static_cast<uint8_t>(startStateEcu2_t1.at(i)));
        }

        rv2 = diagTest2.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput2,
            &routineServiceResult2);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    if (rv1) {
        rv1 = diagTest1.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv1);
    }

    if (rv2) {
        rv2 = diagTest2.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv2);
    }

    Dds01TestApp ddsta1(SERVER_ADDR1, SERVER_PORT1);
    Dds02TestApp ddsta2(SERVER_ADDR1, SERVER_PORT2);
    Dds03TestApp ddsta3(SERVER_ADDR2, SERVER_PORT3);

    std::string request;
    std::string response;
    std::string expected;
    bool ret;

    /* Step2:[DDSApp01] offer the [DDSService1] */
    request = std::to_string(OFFER_DDSSERVICE1);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("OfferService1:" << request.c_str());
    EXPECT_EQ(ret, true);
    ddsta1.Disconnect();

    /* Step3:[DDSApp02] request for the service [DDSService1] */
    ///  (Find Service1 of DDSApp02)
    request = std::to_string(FIND_DDSSERVICE1);
    ret = ddsta2.Send(request + "\n");
    T_UTILS_PRINT("FindService1:" << request.c_str());
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(60000));

    /// Response of Find  Service1 from DDSApp02
    request = std::to_string(REQUEST_RESULTS_TC1);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = " ";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "Available";
    T_UTILS_PRINT("Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    /* Step4:[DDSApp03] request for the service [DDSService2] */
    /// Find Service2 of DDSApp03
    request = std::to_string(FIND_DDSSERVICE2);
    ret = ddsta3.Send(request + "\n");
    T_UTILS_PRINT("Find Service2:" << request.c_str());
    EXPECT_EQ(ret, true);

    /// Response of Find Service from DDSApp03
    request = std::to_string(REQUEST_RESULTS_TC1);
    ret = ddsta3.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta3.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "NotAvailable";
    T_UTILS_PRINT("Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    /* Step5:[DDSApp01] Stop Offer Service [DDSService1] */
    request = std::to_string(STOP_DDSSERVICE1);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("StopOfferService1:" << request.c_str());
    EXPECT_EQ(ret, true);
    ddsta1.Disconnect();

    /* Step6:[DDSApp01] Offer Service [DDSService2] */
    /// Offer Service2(DDSApp01)
    request = std::to_string(OFFER_DDSSERVICE2);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("OfferService2:" << request.c_str());
    EXPECT_EQ(ret, true);
    ddsta1.Disconnect();

    /* Step7:[DDSApp03] request for the service [DDSService2] */
    /// Find Service2 of DDSApp02
    request = std::to_string(FIND_DDSSERVICE2);
    ret = ddsta3.Send(request + "\n");
    T_UTILS_PRINT("FindService2:" << request.c_str());
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(60000));

    /// Reseponse Find Service2 from DDSApp03
    request = std::to_string(REQUEST_RESULTS_TC1);
    ret = ddsta3.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta3.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "Available";
    T_UTILS_PRINT("Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    /* Step8:[DDSApp02] request for the service [DDSService1] */
    /// Find Service1 of DDSApp02
    request = std::to_string(FIND_DDSSERVICE1);
    ret = ddsta2.Send(request + "\n");
    T_UTILS_PRINT("FindService1:" << request.c_str());
    EXPECT_EQ(ret, true);

    /// Response Find Service1 from DDSApp02
    request = std::to_string(REQUEST_RESULTS_TC1);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "NotAvailable";
    T_UTILS_PRINT("Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    /* Step9:[DDSApp01] Stop Offer Service [DDSService2] */
    request = std::to_string(STOP_DDSSERVICE2);
    ret = ddsta2.Send(request + "\n");
    T_UTILS_PRINT("StopOfferService2:" << request.c_str());
    EXPECT_EQ(ret, true);
    ddsta1.Disconnect();

    // Extend Session
    if (rv1) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
        rv1 = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp01,02 will start
    if (rv1 && ecu1ExtendedDiagnosticSession) {
        routineServiceInput1.clear();
        for (uint8_t i = 0; i < endStateEcu1.size(); i++) {
            routineServiceInput1.push_back(static_cast<uint8_t>(endStateEcu1.at(i)));
        }

        rv1 = diagTest1.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput1,
            &routineServiceResult1);

        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // Extend Session
    if (rv2) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        rv2 = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp03 will start
    if (rv2 && ecu2ExtendedDiagnosticSession) {
        routineServiceInput2.clear();
        for (uint8_t i = 0; i < endStateEcu2.size(); i++) {
            routineServiceInput2.push_back(static_cast<uint8_t>(endStateEcu2.at(i)));
        }

        rv2 = diagTest2.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput2,
            &routineServiceResult2);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    if (rv1) {
        rv1 = diagTest1.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    if (rv2) {
        rv2 = diagTest2.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // disconnect to ecu1
    diagTest1.Disconnect();

    // disconnect to ecu2
    diagTest2.Disconnect();

    std::this_thread::sleep_for(std::chrono::milliseconds(10000));
}

///
/// @brief Test case STS_DDS_00002
/// To verify that the applications are able to subscribe for Events.
/// @par Information for understanding implemention from specitication
/// - Configuration Parameters
///  - [SERVICE1] is "ddsApp01" in this implementation.
///  - [SERVICE2] is "ddsApp01" in this implementation.
///  - [DDS1] is "ECU1" in this implementation.
///  - [DDS2] is "ECU1" in this implementation.
///  - [DDS3] is "ECU2" in this implementation.
/// - Pre-conditions
///  - [DDS Tester] is "dds_tests.cpp" in this implementation.
/// @par Deviation from system test specification
/// none
/// @par Limitation
/// none
///
TEST_F(DDSTest, STS_DDS_00002)
{
    bool rv1 = false;
    bool rv2 = false;
    bool ecu1ExtendedDiagnosticSession = false;
    bool ecu2ExtendedDiagnosticSession = false;

    std::vector<uint8_t> routineServiceResult1;
    std::vector<uint8_t> routineServiceInput1;
    std::vector<uint8_t> routineServiceResult2;
    std::vector<uint8_t> routineServiceInput2;

    rv1 = diagTest1.Connect(SERVER_ADDR1);
    EXPECT_TRUE(rv1);

    rv2 = diagTest2.Connect(SERVER_ADDR2);
    EXPECT_TRUE(rv2);

    // Extend Session
    if (rv1) {
        T_UTILS_PRINT("Extend Session");
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        rv1 = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp01,02 will start
    if (rv1 && ecu1ExtendedDiagnosticSession) {
        for (uint8_t i = 0; i < startStateEcu1_t2.size(); i++) {
            routineServiceInput1.push_back(static_cast<uint8_t>(startStateEcu1_t2.at(i)));
        }

        rv1 = diagTest1.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput1,
            &routineServiceResult1);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // Extend Session
    if (rv2) {
        T_UTILS_PRINT("Extented Session");
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        rv2 = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp03 will start
    if (rv2 && ecu2ExtendedDiagnosticSession) {
        for (uint8_t i = 0; i < startStateEcu2_t2.size(); i++) {
            routineServiceInput2.push_back(static_cast<uint8_t>(startStateEcu2_t1.at(i)));
        }

        rv2 = diagTest2.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput2,
            &routineServiceResult2);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    if (rv2) {
        rv2 = diagTest2.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv2);
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    if (rv1) {
        rv1 = diagTest1.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv1);
    }

    Dds01TestApp ddsta1(SERVER_ADDR1, SERVER_PORT1);
    Dds02TestApp ddsta2(SERVER_ADDR1, SERVER_PORT2);
    Dds03TestApp ddsta3(SERVER_ADDR2, SERVER_PORT3);

    std::string request;
    std::string response;
    std::string expected;
    bool ret;

    /* Step2:[DDSApp01] offer service [DDSService1] */
    request = std::to_string(OFFER_DDSSERVICE1);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("OfferService1:" << request.c_str());
    EXPECT_EQ(ret, true);
    ddsta1.Disconnect();

    /* Step3:[DDSApp02] request for the service DDSService1 */
    /* Step4:[DDSApp02] registers the EventReceiveHandler for Event_A and Event_B */
    request = std::to_string(FIND_DDSSERVICE1);
    ret = ddsta2.Send(request + "\n");
    T_UTILS_PRINT("FindService1:" << request.c_str());
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(40000));

    /* Step5:[DDSApp02] subscribe for the service [DDSService1] */
    request = std::to_string(SUBSCRIBE_DDSSERVICE1);
    ret = ddsta2.Send(request + "\n");
    T_UTILS_PRINT("Subscribe DDSService1:" << request.c_str());
    EXPECT_EQ(ret, true);

    /* Step6:[DDSApp02] Monitor state of subscription over [DDSService1] */
    request = std::to_string(REQUEST_RESULTS_TC2_1);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "kSubscribed";
    T_UTILS_PRINT("Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    /* Step7:[DDSApp01] send the Event_A */
    /* Step8:[DDSApp01] send the Event_B */
    request = std::to_string(SEND_DDSSERVICE1);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("Send DDSService1:" << request.c_str());
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    /* [DDSApp02] get data sent by [DDSApp01] */
    request = std::to_string(REQUEST_RESULTS_TC2_2);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "EventA data:10";
    T_UTILS_PRINT("Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    /* [DDSApp02] get data sent by [DDSApp01] */
    request = std::to_string(REQUEST_RESULTS_TC2_2);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "EventB data:250";
    T_UTILS_PRINT("Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    /* Step9:[DDSApp02] Unsubscribe fot the [DDSService1] */
    request = std::to_string(STOPSENDING_SERVICE1);
    ret = ddsta2.Send(request + "\n");
    T_UTILS_PRINT("Unsubscribe DDSService1:" << request.c_str());
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    /* Step10:[DDSApp02] Monitor state of subscription over [DDSService1] */
    request = std::to_string(REQUEST_RESULTS_TC2_1);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "kNotSubscribed";
    T_UTILS_PRINT("Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    /* Step11:[DDSApp01] StopOffer [DDSService1] */
    request = std::to_string(STOP_DDSSERVICE1);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("StopOfferService1:" << request.c_str());
    EXPECT_EQ(ret, true);
    ddsta1.Disconnect();

    /* Step12:[DDSApp01] Offer [DDSService2] */
    request = std::to_string(OFFER_DDSSERVICE2);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("OfferService2:" << request.c_str());
    EXPECT_EQ(ret, true);

    ddsta1.Disconnect();

    /* Step13:[DDSApp03] request for the service [DDSService2] */
    /* Step14:[DDSApp03] registers the EventReceiveHandler for Event_C */
    request = std::to_string(FIND_DDSSERVICE2);
    ret = ddsta3.Send(request + "\n");
    T_UTILS_PRINT("FindService2:" << request.c_str());
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(40000));

    /* Step15:[DDSApp03] subscribe for the service [DDSService2] */
    request = std::to_string(SUBSCRIBE_DDSSERVICE2);
    ret = ddsta3.Send(request + "\n");
    T_UTILS_PRINT("Subscribe DDSService2:" << request.c_str());
    EXPECT_EQ(ret, true);

    /* Step16:[DDSApp01] send the Event_C */
    request = std::to_string(SEND_DDSSERVICE2);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("Send DDSService2:" << request.c_str());
    EXPECT_EQ(ret, true);

    /* [DDSApp03] get data sent by [DDSApp01] */
    request = std::to_string(REQUEST_RESULTS_TC2_2);
    ret = ddsta3.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta3.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "EventC data:5";
    T_UTILS_PRINT("Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    /* Step17:[DDSApp01]  StopOffer [DDSService2] */
    request = std::to_string(STOP_DDSSERVICE2);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("StopOfferService2:" << request.c_str());
    EXPECT_EQ(ret, true);

    ddsta1.Disconnect();

    // Extend Session
    if (rv1) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
        rv1 = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp01,02 will start
    if (rv1 && ecu1ExtendedDiagnosticSession) {
        routineServiceInput1.clear();
        for (uint8_t i = 0; i < endStateEcu1.size(); i++) {
            routineServiceInput1.push_back(static_cast<uint8_t>(endStateEcu1.at(i)));
        }

        rv1 = diagTest1.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput1,
            &routineServiceResult1);

        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // Extend Session
    if (rv2) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        rv2 = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp03 will start
    if (rv2 && ecu2ExtendedDiagnosticSession) {
        routineServiceInput2.clear();
        for (uint8_t i = 0; i < endStateEcu2.size(); i++) {
            routineServiceInput2.push_back(static_cast<uint8_t>(endStateEcu2.at(i)));
        }

        rv2 = diagTest2.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput2,
            &routineServiceResult2);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    if (rv1) {
        rv1 = diagTest1.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    if (rv2) {
        rv2 = diagTest2.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // disconnect to ecu1
    diagTest1.Disconnect();

    // disconnect to ecu2
    diagTest2.Disconnect();
}

/// @brief Test case STS_DDS_00003
/// To verify that the applications are able to subscribe for Fields.
/// @par Information for understanding implemention from specitication
/// - Configuration Parameters
///  - [SERVICE3] is "ddsApp01" in this implementation.
///  - [DDS1] is "ECU1" in this implementation.
///  - [DDS2] is "ECU1" in this implementation.
///  - [DDS3] is "ECU2" in this implementation.
/// - Pre-conditions
///  - [DDS Tester] is "dds_tests.cpp" in this implementation.
/// @par Deviation from system test specification
/// none
/// @par Limitation
/// none
///
TEST_F(DDSTest, STS_DDS_00003)
{
    bool rv1 = false;
    bool rv2 = false;
    bool ecu1ExtendedDiagnosticSession = false;
    bool ecu2ExtendedDiagnosticSession = false;

    std::vector<uint8_t> routineServiceResult1;
    std::vector<uint8_t> routineServiceInput1;
    std::vector<uint8_t> routineServiceResult2;
    std::vector<uint8_t> routineServiceInput2;

    rv1 = diagTest1.Connect(SERVER_ADDR1);
    EXPECT_TRUE(rv1);

    rv2 = diagTest2.Connect(SERVER_ADDR2);
    EXPECT_TRUE(rv2);

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    // Extend Session
    if (rv1) {
        T_UTILS_PRINT("Extend Session");
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        rv1 = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp01,02 will start
    if (rv1 && ecu1ExtendedDiagnosticSession) {
        for (uint8_t i = 0; i < startStateEcu1_t3.size(); i++) {
            routineServiceInput1.push_back(static_cast<uint8_t>(startStateEcu1_t3.at(i)));
        }

        rv1 = diagTest1.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput1,
            &routineServiceResult1);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // Extend Session
    if (rv2) {
        T_UTILS_PRINT("Extented Session");
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        rv2 = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp03 will start
    if (rv2 && ecu2ExtendedDiagnosticSession) {
        for (uint8_t i = 0; i < startStateEcu2_t3.size(); i++) {
            routineServiceInput2.push_back(static_cast<uint8_t>(startStateEcu2_t3.at(i)));
        }

        rv2 = diagTest2.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput2,
            &routineServiceResult2);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    if (rv1) {
        rv1 = diagTest1.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv1);
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    if (rv2) {
        rv2 = diagTest2.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv2);
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    T_UTILS_PRINT("Step1:Change Machine State");
    Dds01TestApp ddsta1(SERVER_ADDR1, SERVER_PORT1);
    Dds02TestApp ddsta2(SERVER_ADDR1, SERVER_PORT2);
    Dds03TestApp ddsta3(SERVER_ADDR2, SERVER_PORT3);

    std::string request;
    std::string response;
    std::string expected;
    bool ret;

    /// Step2: [DDSApp01] register the GetHandler and SetHandler for Field_A.
    /// Step3: [DDSApp01] Initialize the Field_A and offer the service[DDSService03]
    request = std::to_string(OFFER_DDSSERVICE3);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("Step2.3:OfferService3 and Initialization of Field_A:" << request.c_str());
    EXPECT_EQ(ret, true);

    ddsta1.Disconnect();

    /// Step4: [DDSApp02] request for the [DDSService3]
    request = std::to_string(FIND_DDSSERVICE3);
    T_UTILS_PRINT("Step4:FindService3(DDSApp02):" << request.c_str());
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    /// Step5: [DDSApp03] request for the [DDSService3]
    request = std::to_string(FIND_DDSSERVICE3);
    ret = ddsta3.Send(request + "\n");
    T_UTILS_PRINT("Step5:Find Service3(DDSApp03):" << request.c_str());
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(35000));

    /// Step6: [DDSApp02] subscribe for [DDSService3]
    request = std::to_string(SUBSCRIBE_DDSSERVICE3);
    ret = ddsta2.Send(request + "\n");
    T_UTILS_PRINT("Step6:Subscribe Service3:" << request.c_str());
    EXPECT_EQ(ret, true);

    /// Step7: [DDSApp02] gets the value of Field_A over the service [DDSService3]
    request = std::to_string(GETVALUE_DDSSERVICE3);
    ret = ddsta2.Send(request + "\n");
    T_UTILS_PRINT("Step7:Request - GetValue of Field_A");
    EXPECT_EQ(ret, true);

    /// Step7: Reseponse Value from DDSApp02
    /// - should receive the initial value of Field_A
    request = std::to_string(REQUEST_RESULTS_TC3);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "0";
    T_UTILS_PRINT("Step7:Result - GetValue Of Field_A:" << response.c_str());
    EXPECT_EQ(response, expected);

    /// Step8: [DDSApp02] sets the value of Field_A over the service [DDSService3]
    request = std::to_string(SETVALUE_DDSSERVICE3);
    ret = ddsta2.Send(request + "\n");
    T_UTILS_PRINT("Step8:Request - SetValue of Field_A");
    EXPECT_EQ(ret, true);

    /// Step8: Reseponse Value from DDSApp02
    /// - should recieve the return value with the data send in set call of Field_A
    request = std::to_string(REQUEST_RESULTS_TC3);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "2000";
    T_UTILS_PRINT("Step8:Result - SetValue of Field_A:" << response.c_str());
    EXPECT_EQ(response, expected);

    /// Step9: [DDSApp01] update Value of Field_A
    request = std::to_string(UPDATE_DDSSERVICE3);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("Step9:Update Field_A Value:" << request.c_str());
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    /// Step9: Response update notification from DDSApp02
    /// - [DDSApp02] sould recieve the updated value of Field_A
    request = std::to_string(REQUEST_RESULTS_TC3);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "1234";
    T_UTILS_PRINT("Step9:Updated Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    /// Step10: [DDSApp03] gets the value of Field_A over service [DDSService3]
    request = std::to_string(GETVALUE_DDSSERVICE3);
    ret = ddsta3.Send(request + "\n");
    T_UTILS_PRINT("Step10:Request - GetValue of Field_A");
    EXPECT_EQ(ret, true);

    ///  Reseponse Value from DDSApp03
    /// - [DDSApp03] sould recieve the update value of Field_A
    request = std::to_string(REQUEST_RESULTS_TC3);
    ret = ddsta3.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta3.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "1234";
    EXPECT_EQ(response, expected);
    T_UTILS_PRINT("Step10:Result - GetValue Of Field_A:" << response.c_str());

    /// Step11: [DDSApp03] subscribe for [DDSService3]
    request = std::to_string(SUBSCRIBE_DDSSERVICE3);
    ret = ddsta3.Send(request + "\n");
    T_UTILS_PRINT("Step11:Subscribe Service3:" << request.c_str());
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    /// Step12: [DDSApp01] update Value of Field_A
    request = std::to_string(UPDATE_DDSSERVICE3);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("Step12:Update Field_A Value:" << request.c_str());
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(10000));
    /// Step12: Response update notification from DDSApp02
    ///  - [DDSApp02] and [DDSApp03] should receive the notification with updated value of Field_A
    request = std::to_string(REQUEST_RESULTS_TC3);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "5678";
    T_UTILS_PRINT("Step12:Updated Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    /// Step12: Response update notification from DDSApp03
    ///  - [DDSApp02] and [DDSApp03] should receive the notification with updated value of Field_A
    request = std::to_string(REQUEST_RESULTS_TC3);
    ret = ddsta3.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta3.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "5678";
    T_UTILS_PRINT("Step12:Updated Request Response:" << response.c_str());
    EXPECT_EQ(response, expected);

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    /// Step13: [DDSApp03]sets the value of Field_A over service [DDSService3]
    request = std::to_string(SETVALUE_DDSSERVICE3);
    ret = ddsta3.Send(request + "\n");
    T_UTILS_PRINT("Step13:Request - SetValue of Field_A");
    EXPECT_EQ(ret, true);

    /// Step13: Reseponse Value from DDSApp03
    request = std::to_string(REQUEST_RESULTS_TC3);
    ret = ddsta3.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta3.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "3000";
    T_UTILS_PRINT("Step13:Result - SetValue of Field_A:" << response.c_str());
    EXPECT_EQ(response, expected);

    /// Step13: [DDSApp02] should receive the data sent in Set call of Field_A
    request = std::to_string(GETVALUE_DDSSERVICE3);
    ret = ddsta2.Send(request + "\n");
    T_UTILS_PRINT("Request - GetValue of Field_A");
    EXPECT_EQ(ret, true);

    ///  Reseponse Value from DDSApp02
    /// - [DDSApp02] sould recieve the value of Set call of Field_A
    request = std::to_string(REQUEST_RESULTS_TC3);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "3000";
    EXPECT_EQ(response, expected);
    T_UTILS_PRINT("Result - GetValue Of Field_A:" << response.c_str());

    // Extend Session
    if (rv1) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
        rv1 = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp01,02 will start
    if (rv1 && ecu1ExtendedDiagnosticSession) {
        routineServiceInput1.clear();
        for (uint8_t i = 0; i < endStateEcu1.size(); i++) {
            routineServiceInput1.push_back(static_cast<uint8_t>(endStateEcu1.at(i)));
        }

        rv1 = diagTest1.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput1,
            &routineServiceResult1);

        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // Extend Session
    if (rv2) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        rv2 = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp03 will start
    if (rv2 && ecu2ExtendedDiagnosticSession) {
        routineServiceInput2.clear();
        for (uint8_t i = 0; i < endStateEcu2.size(); i++) {
            routineServiceInput2.push_back(static_cast<uint8_t>(endStateEcu2.at(i)));
        }

        rv2 = diagTest2.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput2,
            &routineServiceResult2);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    if (rv1) {
        rv1 = diagTest1.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    if (rv2) {
        rv2 = diagTest2.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // disconnect to ecu1
    diagTest1.Disconnect();

    // disconnect to ecu2
    diagTest2.Disconnect();
}

/// @brief Test case STS_DDS_00004
/// To verify that the applications are able to call method.
/// @par Information for understanding implemention from specitication
/// - Configuration Parameters
///  - [SERVICE4] is "ddsApp01" in this implementation.
///  - [SERVICE5] is "ddsApp01" in this implementation.
///  - [DDS1] is "ECU1" in this implementation.
///  - [DDS2] is "ECU1" in this implementation.
///  - [DDS3] is "ECU2" in this implementation.
/// - Pre-conditions
///  - [DDS Tester] is "dds_tests.cpp" in this implementation.
/// @par Deviation from system test specification
/// none
/// @par Limitation
/// none
///
TEST_F(DDSTest, STS_DDS_00004)
{
    bool rv1 = false;
    bool rv2 = false;
    bool ecu1ExtendedDiagnosticSession = false;
    bool ecu2ExtendedDiagnosticSession = false;

    std::vector<uint8_t> routineServiceResult1;
    std::vector<uint8_t> routineServiceInput1;
    std::vector<uint8_t> routineServiceResult2;
    std::vector<uint8_t> routineServiceInput2;

    rv1 = diagTest1.Connect(SERVER_ADDR1);
    EXPECT_TRUE(rv1);

    rv2 = diagTest2.Connect(SERVER_ADDR2);
    EXPECT_TRUE(rv2);

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    // Extend Session
    if (rv1) {
        T_UTILS_PRINT("Extend Session");
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        rv1 = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp01,02 will start
    if (rv1 && ecu1ExtendedDiagnosticSession) {
        for (uint8_t i = 0; i < startStateEcu1_t3.size(); i++) {
            routineServiceInput1.push_back(static_cast<uint8_t>(startStateEcu1_t3.at(i)));
        }

        rv1 = diagTest1.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput1,
            &routineServiceResult1);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // Extend Session
    if (rv2) {
        T_UTILS_PRINT("Extented Session");
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        rv2 = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp03 will start
    if (rv2 && ecu2ExtendedDiagnosticSession) {
        for (uint8_t i = 0; i < startStateEcu2_t3.size(); i++) {
            routineServiceInput2.push_back(static_cast<uint8_t>(startStateEcu2_t3.at(i)));
        }

        rv2 = diagTest2.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput2,
            &routineServiceResult2);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    if (rv1) {
        rv1 = diagTest1.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv1);
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    if (rv2) {
        rv2 = diagTest2.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv2);
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));

    T_UTILS_PRINT("Step1:Change Machine State");
    Dds01TestApp ddsta1(SERVER_ADDR1, SERVER_PORT1);
    Dds02TestApp ddsta2(SERVER_ADDR1, SERVER_PORT2);
    Dds03TestApp ddsta3(SERVER_ADDR2, SERVER_PORT3);

    std::string request;
    std::string response;
    std::string expected;
    bool ret;

    /// Step2: [DDSApp01] offer the service [DDSService4]
    request = std::to_string(OFFER_DDSSERVICE4);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("Step2:OfferService4:" << request.c_str());
    EXPECT_EQ(ret, true);

    ddsta1.Disconnect();

    /// Step3: [DDSApp02] request for the [DDSService4]
    request = std::to_string(FIND_DDSSERVICE4);
    T_UTILS_PRINT("Step3:FindService4(DDSApp02):" << request.c_str());
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(40000));

    /// Step4: [DDSApp02] receive the data synchronously by calling the Method_A over the [DDSService4]
    /// Step5: [DDSApp02] receive the data synchronously by calling the Method_B over the [DDSService4]
    request = std::to_string(CALL_DDSSERVICE4);
    T_UTILS_PRINT("Step4.5:CallService4(DDSApp02):" << request.c_str());
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    /// Step4: Reseponse Value from DDSApp02
    /// - should receive the data from Method_A
    request = std::to_string(REQUEST_RESULTS_TC4);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "METHOD_A:VehicleState-3";
    T_UTILS_PRINT("Step4:Result - Getdata from Method_A:" << response.c_str());
    EXPECT_EQ(response, expected);

    /// Step5: Reseponse Value from DDSApp02
    /// - should receive the data from Method_B
    request = std::to_string(REQUEST_RESULTS_TC4);
    ret = ddsta2.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta2.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "METHOD_B:Variant-6";
    T_UTILS_PRINT("Step4:Result - Getdata from Method_B:" << response.c_str());
    EXPECT_EQ(response, expected);

    request = std::to_string(STOP_DDSSERVICE4);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("StopOfferService4:" << request.c_str());
    EXPECT_EQ(ret, true);

    /// Step6: [DDSApp01] offer the service [DDSService5]
    request = std::to_string(OFFER_DDSSERVICE5);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("Step6:OfferService5:" << request.c_str());
    EXPECT_EQ(ret, true);

    ddsta1.Disconnect();

    /// Step7: [DDSApp03] request for the [DDSService3]
    request = std::to_string(FIND_DDSSERVICE5);
    ret = ddsta3.Send(request + "\n");
    T_UTILS_PRINT("Step7:Find Service5(DDSApp03):" << request.c_str());
    EXPECT_EQ(ret, true);

    std::this_thread::sleep_for(std::chrono::milliseconds(60000));

    /// Step8: [DDSApp03] receive the data ansynchronously by calling the Method_C over the [DDSService5]
    /// Step9: [DDSApp03] call the Method_D over the service [DDSService5]
    request = std::to_string(CALL_DDSSERVICE5);
    T_UTILS_PRINT("Step8,9:CallService5(DDSApp03):" << request.c_str());
    ret = ddsta3.Send(request + "\n");
    EXPECT_EQ(ret, true);

    /// Step8: Reseponse Value from DDSApp03
    /// - should receive the data from Method_C
    request = std::to_string(REQUEST_RESULTS_TC4);
    ret = ddsta3.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta3.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "METHOD_C: target position is 123,456,789";
    T_UTILS_PRINT("Step8:Result - Getdata from Method_C:" << response.c_str());
    EXPECT_EQ(response, expected);

    /// Ste9: Reseponse Value from DDSApp03
    /// - should receive the Method_D data
    request = std::to_string(REQUEST_RESULTS_TC4);
    ret = ddsta3.Send(request + "\n");
    EXPECT_EQ(ret, true);

    response = "";
    ret = ddsta3.Receive(response);
    EXPECT_EQ(ret, true);

    expected = "MethodD has been called";
    T_UTILS_PRINT("Step4:Result - Getdata from Method_D:" << response.c_str());
    EXPECT_EQ(response, expected);
    /* Step10:[DDSApp01]  StopOffer [DDSService4] and [DDSService5] */
    request = std::to_string(STOP_DDSSERVICE5);
    ret = ddsta1.Send(request + "\n");
    T_UTILS_PRINT("StopOfferService5:" << request.c_str());
    EXPECT_EQ(ret, true);

    ddsta1.Disconnect();

    // Extend Session
    if (rv1) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
        rv1 = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp01,02 will start
    if (rv1 && ecu1ExtendedDiagnosticSession) {
        routineServiceInput1.clear();
        for (uint8_t i = 0; i < endStateEcu1.size(); i++) {
            routineServiceInput1.push_back(static_cast<uint8_t>(endStateEcu1.at(i)));
        }

        rv1 = diagTest1.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput1,
            &routineServiceResult1);

        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // Extend Session
    if (rv2) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        rv2 = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // StateManager Service will be Called to change state and DDSApp03 will start
    if (rv2 && ecu2ExtendedDiagnosticSession) {
        routineServiceInput2.clear();
        for (uint8_t i = 0; i < endStateEcu2.size(); i++) {
            routineServiceInput2.push_back(static_cast<uint8_t>(endStateEcu2.at(i)));
        }

        rv2 = diagTest2.RoutineService(RoutineServiceSubFunction::StartRoutine,
            StateManagerService,
            &routineServiceInput2,
            &routineServiceResult2);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    if (rv1) {
        rv1 = diagTest1.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv1);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    if (rv2) {
        rv2 = diagTest2.SessionControl(SessionType::Default);
        EXPECT_TRUE(rv2);
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // disconnect to ecu1
    diagTest1.Disconnect();

    // disconnect to ecu2
    diagTest2.Disconnect();
}

} /* namespace DDS */
} /* namespace TESTCASES */
} /* namespace SYSTEMTEST */
} /* namespace APD */
