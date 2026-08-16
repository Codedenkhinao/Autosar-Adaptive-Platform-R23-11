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
/// @brief   System Test cases for CM
/// @note    Project: Adaptive Platform Test Applications
/// @ingroup System_Test
///

#include <thread>  // NOLINT - no unapproved header for used compiler
#include <chrono>  // NOLINT - no unapproved header for used compiler
#include <thread>  // NOLINT - no unapproved header for used compiler
#include <cstring>
#include <iostream>
#include <cstdint>
#include <initializer_list>
#include <vector>
#include <diagnostic_tester.h>
#include <gtest/gtest.h>
#include <gtest/internal/gtest-internal.h>
#include <common_configs.h>
#include <tester_utils.h>
#include <uds_error_code.h>
#include <uds_services.h>
#include <multi_byte_type.h>

#include "cm_tester.h"
#include "tester_utils.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace TESTCASES
{
namespace CM
{

TEST_F(CMTest, STS_CM_00001)
{
    bool rv = false;
    bool ecu1ConnectionState = false;
    bool ecu2ConnnectionState = false;
    bool ecu1ExtendedDiagnosticSession = false;
    bool ecu2ExtendedDiagnosticSession = false;

    std::vector<uint8_t> routineServiceResult;
    std::vector<uint8_t> routineServiceInput;

    std::vector<uint8_t> CMApp02readSubscription;
    std::vector<uint8_t> CMApp03readSubscription;

    /// @test Step 0 - Pre-conditions
    /// @test Substep 2 - CMApp01 on ECU1 offers Service1 and CMApp02 on ECU2 call Service1.

    //==================== ecu1 Connect ==========================================
    ecu1ConnectionState = diagTest1.Connect(kIpAddressEcu1);
    EXPECT_TRUE(ecu1ConnectionState);

    std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
    //==================== ecu1ExtendedDiagnosticSession ==========================================
    if (ecu1ConnectionState) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    /// @test Step 1 - Request change of Function Group State SystemTestFunctionGroup to [STS_CM_00001] for ECU1

    //==================== SM will be called to change state. ST_CMApp01 and ST_CMApp03 will start.====================
    if (rv && ecu1ExtendedDiagnosticSession) {
        routineServiceResult.clear();
        routineServiceInput.clear();
        for (uint8_t i = 0; i < start00001StateEcu1.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(start00001StateEcu1.at(i)));
        }

        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
    }

    /// @test Step 2 - Request service [CMService01]

    //==================== ST_CMApp01 OFFER SERVICE1 ==========================================
    if (ecu1ConnectionState && ecu1ExtendedDiagnosticSession) {
        routineServiceResult.clear();
        routineServiceInput.clear();
        routineServiceInput.push_back(CM1_OFFER_SERVICE1);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, ST_CMApp01Service, &routineServiceInput, &routineServiceResult);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    }

    /// @test Step 4 - Get service [CMService01] availability state

    //==================== ST_CMApp03 FIND SERVICE1 CALL SERVICE1  ==========================================
    if (ecu1ConnectionState) {
        rv = diagTest1.ReadDid(kDID_CMApp03, &CMApp03readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_EQ(SubscriptionState::kSubscribed, static_cast<uint8_t>(CMApp03readSubscription.at(0)));
    }

    //==================== ecu2 Connect ==========================================

    ecu2ConnnectionState = diagTest2.Connect(kIpAddressEcu2);
    EXPECT_TRUE(ecu2ConnnectionState);

    //==================== ecu2ExtendedDiagnosticSession ==========================================

    if (ecu2ConnnectionState) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    /// @test Step 5 - Request change of Function Group State SystemTestFunctionGroup to [STS_CM_00001] for ECU2

    //==================== SM will be called to change state. ST_CMApp02 will start.====================
    if (rv && ecu2ExtendedDiagnosticSession) {
        routineServiceResult.clear();
        routineServiceInput.clear();
        for (uint8_t i = 0; i < start00001StateEcu2.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(start00001StateEcu2.at(i)));
        }
        rv = diagTest2.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
    }

    /// @test Step 6 - Request service [CMService01]

    //==================== ST_CMApp02 FIND SERVICE1 CALL SERVICE1  ==========================================
    if (ecu2ConnnectionState) {
        rv = diagTest2.ReadDid(kDID_CMApp02, &CMApp02readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_EQ(SubscriptionState::kSubscribed, static_cast<uint8_t>(CMApp02readSubscription.at(0)));
    }

    //==================== ecu1ExtendedDiagnosticSession ==========================================

    if (ecu1ConnectionState) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // SM will be called to change state. ST_CMApp01 and ST_CMApp03 will close
    if (rv && ecu1ExtendedDiagnosticSession) {
        routineServiceResult.clear();
        routineServiceInput.clear();
        for (uint8_t i = 0; i < end00001StateEcu1.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(end00001StateEcu1.at(i)));
        }

        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
    }

    //==================== ecu2ExtendedDiagnosticSession ==========================================

    if (ecu2ConnnectionState) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // SM will be called to change state. ST_CMApp02 will close
    if (rv && ecu2ExtendedDiagnosticSession) {
        routineServiceResult.clear();
        routineServiceInput.clear();
        for (uint8_t i = 0; i < end00001StateEcu2.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(end00001StateEcu2.at(i)));
        }

        rv = diagTest2.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
    }

    //==================== CloseDiagnosticSession ==========================================

    ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::Default);
    EXPECT_TRUE(ecu1ExtendedDiagnosticSession);

    ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::Default);
    EXPECT_TRUE(ecu2ExtendedDiagnosticSession);

    std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));

    TearDown();
}

TEST_F(CMTest, STS_CM_00003)
{
    bool ecu1ExtendedDiagnosticSession = false;
    bool ecu2ExtendedDiagnosticSession = false;
    bool rv = false;

    std::vector<uint8_t> routineServiceResult;
    std::vector<uint8_t> routineServiceInput;
    std::vector<uint8_t> CMApp10readSubscription;
    std::vector<uint8_t> CMApp11readSubscription;

    /// @test Step 1　Request change of Function Group State [SystemTestFunctionGroup] to STS_CM_00003 for [ECU1] and
    /// [ECU2].

    // Connect to ECU1
    bool ecu1ConnectionState = diagTest1.Connect(kIpAddressEcu1);
    ASSERT_TRUE(ecu1ConnectionState);

    std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));

    //==================== ecu1ExtendedDiagnosticSession ==========================================
    if (ecu1ConnectionState) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // ==========StateManager Service will be Called to change state and cmApp10 on ecu1 will start============
    if (rv && ecu1ExtendedDiagnosticSession) {
        routineServiceResult.clear();
        routineServiceInput.clear();
        for (uint8_t i = 0; i < start00003StateEcu1.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(start00003StateEcu1.at(i)));
        }

        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
    }

    // Connect to ECU2
    bool ecu2ConnectionState = diagTest2.Connect(kIpAddressEcu2);
    ASSERT_TRUE(ecu2ConnectionState);
    std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));

    //==================== ecu2ExtendedDiagnosticSession ==========================================
    if (ecu2ConnectionState) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // ==========StateManager Service will be Called to change state and cmApp09,11 on ecu2 will start============
    if (rv && ecu2ExtendedDiagnosticSession) {
        routineServiceResult.clear();
        routineServiceInput.clear();
        for (uint8_t i = 0; i < start00003StateEcu2.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(start00003StateEcu2.at(i)));
        }

        rv = diagTest2.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
    }

    /// @test Step 2 Trigger CMApp09 to Start Offering CMService05.

    //==================== ecu2ExtendedDiagnosticSession ==========================================
    if (ecu2ConnectionState) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // ============= ST_CMApp09 Offer service5 ================
    if (ecu2ConnectionState && ecu2ExtendedDiagnosticSession) {

        routineServiceResult.clear();
        routineServiceInput.clear();
        routineServiceInput.push_back(CM9_OFFER_SERVICE5);

        rv = diagTest2.RoutineService(
            RoutineServiceSubFunction::StartRoutine, ST_CMApp09Service, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    }

    /// @test Step 7 CMApp10 on ECU1 gets the current status of subscription

    //==================== Monitor state of subscription over Service05. ==========================================
    if (ecu1ConnectionState) {
        rv = diagTest1.ReadDid(kDID_CMApp10, &CMApp10readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_EQ(SubscriptionState::kSubscribed, static_cast<uint8_t>(CMApp10readSubscription.at(0)));
    }

    /// @test Step 8 CMApp05 on ECU2 gets the current status of subscription.

    //==================== Monitor state of subscription over Service05. ==========================================
    if (ecu2ConnectionState) {
        rv = diagTest2.ReadDid(kDID_CMApp11, &CMApp11readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_EQ(SubscriptionState::kSubscribed, static_cast<uint8_t>(CMApp11readSubscription.at(0)));
    }

    /// @test Step 10 send only 10 Service05
    // wait for sending Service05
    std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));

    /// @test Step 11 Poll for receiving events from CMApp09 over service Service05.
    // CMApp10 receive Service5
    if (ecu1ConnectionState) {
        rv = diagTest1.ReadDid(kDID_CMApp10, &CMApp10readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_TRUE(CMApp10readSubscription.at(1));
    }

    /// @test Step 12 Poll for receiving events from CMApp09 over service Service05.
    // CMApp11 receive Service5
    if (ecu2ConnectionState) {
        rv = diagTest2.ReadDid(kDID_CMApp11, &CMApp11readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_TRUE(CMApp11readSubscription.at(1));
    }

    /// @test Step 13 Trigger CMApp10 to Stop subscription of Service05.

    //==================== ecu1ExtendedDiagnosticSession ==========================================
    if (ecu1ConnectionState) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // ============= ST_CMApp10 unsubscribe service5 ================
    if (ecu1ConnectionState && ecu1ExtendedDiagnosticSession) {

        routineServiceResult.clear();
        routineServiceInput.clear();
        routineServiceInput.push_back(CM10_UNSUBSCRIBE_SERVICE5);

        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, ST_CMApp10Service, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    }

    /// @test Step 14 Trigger CMApp11 to Stop subscription of Service05.

    //==================== ecu2ExtendedDiagnosticSession ==========================================
    if (ecu2ConnectionState) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // ============= ST_CMApp11 unsubscribe service5 ================
    if (ecu2ConnectionState && ecu2ExtendedDiagnosticSession) {

        routineServiceResult.clear();
        routineServiceInput.clear();
        routineServiceInput.push_back(CM11_UNSUBSCRIBE_SERVICE5);

        rv = diagTest2.RoutineService(
            RoutineServiceSubFunction::StartRoutine, ST_CMApp11Service, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    }

    /// @test Step 15 Monitor state of subscription from Service05 of CMApp09.
    if (ecu1ConnectionState) {
        rv = diagTest1.ReadDid(kDID_CMApp10, &CMApp10readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_EQ(SubscriptionState::kNotSubscribed, static_cast<uint8_t>(CMApp10readSubscription.at(0)));
    }

    /// @test Step 16 Monitor state of subscription from Service05 of CMApp09.
    if (ecu2ConnectionState) {
        rv = diagTest2.ReadDid(kDID_CMApp11, &CMApp11readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_EQ(SubscriptionState::kNotSubscribed, static_cast<uint8_t>(CMApp11readSubscription.at(0)));
    }

    /// @test Step 17 Request change of Function Group State [SystemTestFunctionGroup] to Off for 2ECU1 and ECU2

    // ECU1 ExtendedDiagnosticSession
    if (ecu1ConnectionState) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // StateManager Service wil be called to change state and cmApp10 will close
    if (ecu1ConnectionState && ecu1ExtendedDiagnosticSession) {

        routineServiceInput.clear();
        routineServiceResult.clear();

        for (uint8_t i = 0; i < end00003StateEcu1.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(end00003StateEcu1.at(i)));
        }

        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    }

    // ECU2 ExtendedDiagnosticSession
    if (ecu2ConnectionState) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // StateManager Service wil be called to change state and cmApp09 and cmApp11 will close
    if (ecu2ConnectionState && ecu2ExtendedDiagnosticSession) {

        routineServiceInput.clear();
        routineServiceResult.clear();

        for (uint8_t i = 0; i < end00003StateEcu2.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(end00003StateEcu2.at(i)));
        }

        rv = diagTest2.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    }

    rv = diagTest1.SessionControl(SessionType::Default);
    EXPECT_TRUE(rv);
    rv = diagTest2.SessionControl(SessionType::Default);
    EXPECT_TRUE(rv);
    std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));

    // disconnect to ECU1
    diagTest1.Disconnect();
    // disconnect to ECU2
    diagTest2.Disconnect();
    std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
}

TEST_F(CMTest, STS_CM_00004)
{
    bool rv = false;
    bool ecu1ConnectionState = false;
    bool ecu2ConnectionState = false;
    bool ecu1ExtendedDiagnosticSession = false;
    bool ecu2ExtendedDiagnosticSession = false;

    std::vector<uint8_t> routineServiceResult;
    std::vector<uint8_t> routineServiceInput;

    std::vector<uint8_t> CMApp13readSubscription;
    std::vector<uint8_t> CMApp14readSubscription;
    std::vector<uint8_t> CMApp13readData;
    std::vector<uint8_t> CMApp14readData;

    /// @test Step 1 [CM Tester]Request change of Function Group State [SystemTestFunctionGroup] to STS_CM_00004 for
    /// [ECU1] and [ECU2].

    //==================== ecu1 Connect ==========================================
    ecu1ConnectionState = diagTest1.Connect(kIpAddressEcu1);
    EXPECT_TRUE(ecu1ConnectionState);
    std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));

    //==================== ecu1ExtendedDiagnosticSession ==========================================
    if (ecu1ConnectionState) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // ========== StateManager Service will be Called to change state and cmApp12,13 on ecu1 will start ============
    if (rv && ecu1ExtendedDiagnosticSession) {
        routineServiceResult.clear();
        routineServiceInput.clear();
        for (uint8_t i = 0; i < start00004StateEcu1.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(start00004StateEcu1.at(i)));
        }
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
    }

    //==================== ecu2 Connect ==========================================
    ecu2ConnectionState = diagTest2.Connect(kIpAddressEcu2);
    ASSERT_TRUE(ecu2ConnectionState);
    std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));

    //==================== ecu2ExtendedDiagnosticSession ==========================================
    if (ecu2ConnectionState) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // ========== StateManager Service will be Called to change state and cmApp14 on ecu2 will start ============
    if (rv && ecu2ExtendedDiagnosticSession) {
        routineServiceResult.clear();
        routineServiceInput.clear();
        for (uint8_t i = 0; i < start00004StateEcu2.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(start00004StateEcu2.at(i)));
        }
        std::cout << "log4" << std::endl;
        rv = diagTest2.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
    }

    /// @test Step 2 [CM Tester]Trigger Application [CMApp12] to Start Offering service [CMService06].

    //==================== ecu2ExtendedDiagnosticSession ==========================================
    if (ecu2ConnectionState) {
        std::cout << "log4-2" << std::endl;
        ecu2ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    //==================== ST_CMApp12 OFFER SERVICE1 ==========================================
    if (ecu1ConnectionState && ecu1ExtendedDiagnosticSession) {
        routineServiceResult.clear();
        routineServiceInput.clear();
        routineServiceInput.push_back(CM12_OFFER_SERVICE6);
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, ST_CMApp12Service, &routineServiceInput, &routineServiceResult);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
        EXPECT_TRUE(rv);
    }

    /// @test Step 7 [CMApp13]Monitor state of subscription over service [CMService06].[CMApp13] Subscribe to service
    /// [CMService06].

    //==================== Monitor state of subscription over Service06. ==========================================
    if (ecu1ConnectionState) {
        rv = diagTest1.ReadDid(kDID_CMApp13, &CMApp13readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_EQ(SubscriptionState::kSubscribed, static_cast<uint8_t>(CMApp13readSubscription.at(0)));
    }

    /// @test Step 8 [CMApp14]Monitor state of subscription over service [CMService06].

    //==================== Monitor state of subscription over Service05. ==========================================
    if (ecu2ConnectionState) {
        rv = diagTest2.ReadDid(kDID_CMApp14, &CMApp14readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_EQ(SubscriptionState::kSubscribed, static_cast<uint8_t>(CMApp14readSubscription.at(0)));
    }

    // wait for sending Service06
    std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));

    /// @test Step 11 [CMApp13]Get triggered when receiving event over service[CMService06] of application [CMApp12].
    if (ecu1ConnectionState) {
        rv = diagTest1.ReadDid(kDID_CMApp13, &CMApp13readData);
        EXPECT_TRUE(rv);
        EXPECT_TRUE(CMApp13readData.at(1));
    }

    /// @test Step 12 [CMApp14]Get triggered when receiving event over service[CMService06] of application [CMApp14].
    if (ecu2ConnectionState) {
        rv = diagTest2.ReadDid(kDID_CMApp14, &CMApp14readData);
        EXPECT_TRUE(rv);
        EXPECT_TRUE(CMApp14readData.at(1));
    }

    /// @test Step 13 [CM Tester]Trigger Application [CMApp13] to Stop subscription ofservice [CMService06].

    //==================== ecu1ExtendedDiagnosticSession ==========================================
    if (ecu1ConnectionState) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // ============= ST_CMApp13 unsubscribe service6 ================
    if (ecu1ConnectionState && ecu1ExtendedDiagnosticSession) {
        std::cout << "log11" << std::endl;
        routineServiceResult.clear();
        routineServiceInput.clear();
        routineServiceInput.push_back(CM13_UNSUBSCRIBE_SERVICE6);

        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, ST_CMApp13Service, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    }

    /// @test Step 14 [CM Tester]Trigger Application [CMApp14] to Stop subscription ofservice [CMService06].

    //==================== ecu2ExtendedDiagnosticSession ==========================================
    if (ecu2ConnectionState) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // ============= ST_CMApp11 unsubscribe service5 ================
    if (ecu2ConnectionState && ecu2ExtendedDiagnosticSession) {
        routineServiceResult.clear();
        routineServiceInput.clear();
        routineServiceInput.push_back(CM14_UNSUBSCRIBE_SERVICE6);

        rv = diagTest2.RoutineService(
            RoutineServiceSubFunction::StartRoutine, ST_CMApp14Service, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    }

    /// @test Step 15 [CMApp13]Monitor state of subscription from service [CMService06]of application [CMApp12].
    if (ecu1ConnectionState) {
        rv = diagTest1.ReadDid(kDID_CMApp13, &CMApp13readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_EQ(SubscriptionState::kNotSubscribed, static_cast<uint8_t>(CMApp13readSubscription.at(0)));
    }

    /// @test Step 16 [CMApp14]Monitor state of subscription from service [CMService06]of application [CMApp12].
    if (ecu2ConnectionState) {
        rv = diagTest2.ReadDid(kDID_CMApp14, &CMApp14readSubscription);
        EXPECT_TRUE(rv);
        EXPECT_EQ(SubscriptionState::kNotSubscribed, static_cast<uint8_t>(CMApp14readSubscription.at(0)));
    }

    /// @test Step 17 Request change of Function Group State [SystemTestFunctionGroup] to Off for 2ECU1 and ECU2

    // ============= ECU1 ExtendedDiagnosticSession ================
    if (ecu1ConnectionState) {
        ecu1ExtendedDiagnosticSession = diagTest1.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu1ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest1.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // ============= StateManager Service wil be called to change state and cmApp13 will close ================
    if (ecu1ConnectionState && ecu1ExtendedDiagnosticSession) {

        routineServiceInput.clear();
        routineServiceResult.clear();
        for (uint8_t i = 0; i < end00004StateEcu1.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(end00004StateEcu1.at(i)));
        }
        rv = diagTest1.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    }

    // ============= ECU2 ExtendedDiagnosticSession ================
    if (ecu2ConnectionState) {
        ecu2ExtendedDiagnosticSession = diagTest2.SessionControl(SessionType::ExtendedDiagnostic);
        EXPECT_TRUE(ecu2ExtendedDiagnosticSession);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
        rv = diagTest2.TesterPresent(TesterPresentSubFunction::ZeroSubFunction);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait1Second));
    }

    // ============= StateManager Service wil be called to change state and cmApp09 and cmApp11 will close
    // ================
    if (ecu2ConnectionState && ecu2ExtendedDiagnosticSession) {
        routineServiceInput.clear();
        routineServiceResult.clear();

        for (uint8_t i = 0; i < end00004StateEcu2.size(); i++) {
            routineServiceInput.push_back(static_cast<uint8_t>(end00004StateEcu2.at(i)));
        }

        rv = diagTest2.RoutineService(
            RoutineServiceSubFunction::StartRoutine, StateManagerService, &routineServiceInput, &routineServiceResult);
        EXPECT_TRUE(rv);
        std::this_thread::sleep_for(std::chrono::milliseconds(wait3Seconds));
    }

    rv = diagTest1.SessionControl(SessionType::Default);
    EXPECT_TRUE(rv);
    rv = diagTest2.SessionControl(SessionType::Default);
    EXPECT_TRUE(rv);

    std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));

    // disconnect to ECU1
    diagTest1.Disconnect();
    // disconnect to ECU2
    diagTest1.Disconnect();
    std::this_thread::sleep_for(std::chrono::milliseconds(wait2Seconds));
}
}  // namespace CM
}  // namespace TESTCASES
}  // namespace SYSTEMTEST
}  // namespace APD
