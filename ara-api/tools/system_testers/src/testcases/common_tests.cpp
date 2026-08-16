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

/**
 * @brief   System Test cases for diagnostic services
 * @note    Project: Adaptive Platform Test Applications
 * @ingroup System_Test
 */

#include <diagnostic_tester.h>
#include <gtest/gtest.h>
#include <gtest/internal/gtest-internal.h>

#include <common_configs.h>
#include <tester_utils.h>
#include <uds_error_code.h>
#include <uds_services.h>
#include <multi_byte_type.h>

#include <chrono>  // NOLINT - no unapproved header for used compiler
#include <cstdint>
#include <initializer_list>
#include <thread>  // NOLINT - no unapproved header for used compiler
#include <vector>

namespace APD
{
namespace SYSTEMTEST
{
namespace TESTCASES
{
namespace COMMON
{

using APD::SYSTEMTEST::UTILS::execCommand;
using APD::SYSTEMTEST::COMMON_CONFIGS::kIpAddressEcu1;
using APD::SYSTEMTEST::COMMON_CONFIGS::kIpAddressEcu2;

/** Waiting time between tests (e.g. for Extended Diagnostic Sessions to time out) */
constexpr uint8_t kSecondsToSleepBetweenTests = 5u;

/**
 * Contains the integration tests for UDS services in the ADP.
 */
class CommonTest : public ::testing::Test
{
protected:
    /** Constructor
     *
     * @return          none
     */
    CommonTest()
    {
        // std::cout << "Dignostic Test ctor.";
    }

    /** Destructor
     *
     * @return          none
     */
    virtual ~CommonTest()
    { }

    /** Initialization for the test cases
     *
     * @return          none
     */
    virtual void SetUp()
    {
        /** Wait for a possible Extended Diagnostic Sessions to time out. */
        std::this_thread::sleep_for(std::chrono::seconds(kSecondsToSleepBetweenTests));
    }

    /** Deinitialization for the test cases
     *
     * @return          none
     */
    virtual void TearDown()
    {
        /* Make sure reception thread is closed properly */
        diagT1.Disconnect();
        diagT2.Disconnect();
    }

    /** Testframework instance for UDS communication with ECU1 */
    APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::DiagnosticTester diagT1;
    /** Testframework instance for UDS communication with ECU2 */
    APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::DiagnosticTester diagT2;
};

/**
 * Connectivity check with network level
 */
TEST_F(CommonTest, ConnectivityTest_Ping)
{
    /** @pre - Connectivity check by ping command */
    std::string cmd = "ping -c 3 " + static_cast<std::string>(kIpAddressEcu1);
    int8_t rv = execCommand(cmd);
    ASSERT_EQ(rv, EXIT_SUCCESS);
    if (rv != EXIT_SUCCESS) {
        T_UTILS_PRINT("Please check following.\n- ECU1 is online?\n- LAN cable is connected correctly?");
    }

    /** @pre - Connectivity check by ping command */
    cmd = "ping -c 3 " + static_cast<std::string>(kIpAddressEcu2);
    rv = execCommand(cmd);
    ASSERT_EQ(rv, EXIT_SUCCESS);
    if (rv != EXIT_SUCCESS) {
        T_UTILS_PRINT("Please check following.\n- ECU2 is online?\n- LAN cable is connected correctly?");
    }
}

/**
 * Connectivity check via DoIP
 */
TEST_F(CommonTest, ConnectivityTest_doIP)
{
    /** @pre - Connect to ECU */
    bool rv = diagT1.Connect(kIpAddressEcu1);
    ASSERT_TRUE(rv);

    if (!rv) {
        T_UTILS_PRINT("Couldn't confirm connecting to ECU1 via doIP. Please check Diagnostic Manager is running.");
    }

    rv = diagT2.Connect(kIpAddressEcu2);
    ASSERT_TRUE(rv);
    if (!rv) {
        T_UTILS_PRINT("Couldn't confirm connecting to ECU2 via doIP. Please check Diagnostic Manager is running.");
    }

    // finally - Disconnect from ECUs */
    TearDown();
}

} /* namespace COMMON */
} /* namespace TESTCASES */
} /* namespace SYSTEMTEST */
} /* namespace APD */
