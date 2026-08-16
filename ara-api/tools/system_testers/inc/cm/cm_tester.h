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

namespace APD
{
namespace SYSTEMTEST
{
namespace TESTCASES
{
namespace CM
{
using APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::SessionType;
using APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::RoutineServiceSubFunction;

using namespace APD::SYSTEMTEST::COMMON_CONFIGS;
using namespace APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS;

/** Enumerator with Subfunctions of the TesterPresent service */
enum TesterPresentSubFunction : uint8_t
{
    ZeroSubFunction = 0x00u,
    ZeroSubFunctionSuppressPosRsp = 0x80u
};

/** Routine ID to start the service */
constexpr uint16_t ST_CMApp01Service = 11u;
constexpr uint16_t ST_CMApp09Service = 15u;
constexpr uint16_t ST_CMApp10Service = 16u;
constexpr uint16_t ST_CMApp11Service = 17u;
constexpr uint16_t ST_CMApp12Service = 18u;
constexpr uint16_t ST_CMApp13Service = 19u;
constexpr uint16_t ST_CMApp14Service = 20u;
/** Routine ID to start the service on the State Manager App */
constexpr uint16_t StateManagerService = 13u;

/** Routine ID for DID */
constexpr uint16_t kDID_CMApp02 = 9u;
constexpr uint16_t kDID_CMApp03 = 10u;
constexpr uint16_t kDID_CMApp10 = 16u;
constexpr uint16_t kDID_CMApp11 = 17u;
constexpr uint16_t kDID_CMApp13 = 19u;
constexpr uint16_t kDID_CMApp14 = 20u;
// constexpr uint16_t kDID_CMApp05ECU2 = 13u;

/// @brief Time (in milliseconds) to wait after requested machine state change
constexpr uint16_t wait1Second = 1000u;
constexpr uint16_t wait2Seconds = 2000u;
constexpr uint16_t wait3Seconds = 3000u;

// STRAT
constexpr uint8_t CM1_OFFER_SERVICE1 = 1u;
constexpr uint8_t CM9_OFFER_SERVICE5 = 1u;
constexpr uint8_t CM12_OFFER_SERVICE6 = 1u;
constexpr uint8_t CM10_UNSUBSCRIBE_SERVICE5 = 1u;
constexpr uint8_t CM11_UNSUBSCRIBE_SERVICE5 = 1u;
constexpr uint8_t CM13_UNSUBSCRIBE_SERVICE6 = 1u;
constexpr uint8_t CM14_UNSUBSCRIBE_SERVICE6 = 1u;

const std::string start00001StateEcu1
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/"
      "SystemTestFunctionGroup.STS_CM_00001";
const std::string end00001StateEcu1
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/SystemTestFunctionGroup.Off";
const std::string start00003StateEcu1
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/"
      "SystemTestFunctionGroup.STS_CM_00003";
const std::string end00003StateEcu1
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/SystemTestFunctionGroup.Off";
const std::string start00004StateEcu1
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/"
      "SystemTestFunctionGroup.STS_CM_00004";
const std::string end00004StateEcu1
    = "/apd/Machines/testSuiteEcu1Machine/FunctionGroupSets/testSuiteEcu1FunctionGroups/SystemTestFunctionGroup.Off";
const std::string start00001StateEcu2
    = "/apd/Machines/testSuiteEcu2Machine/FunctionGroupSets/testSuiteEcu2FunctionGroups/"
      "SystemTestFunctionGroup.STS_CM_00001";
const std::string end00001StateEcu2
    = "/apd/Machines/testSuiteEcu2Machine/FunctionGroupSets/testSuiteEcu2FunctionGroups/SystemTestFunctionGroup.Off";
const std::string start00003StateEcu2
    = "/apd/Machines/testSuiteEcu2Machine/FunctionGroupSets/testSuiteEcu2FunctionGroups/"
      "SystemTestFunctionGroup.STS_CM_00003";
const std::string end00003StateEcu2
    = "/apd/Machines/testSuiteEcu2Machine/FunctionGroupSets/testSuiteEcu2FunctionGroups/SystemTestFunctionGroup.Off";
const std::string start00004StateEcu2
    = "/apd/Machines/testSuiteEcu2Machine/FunctionGroupSets/testSuiteEcu2FunctionGroups/"
      "SystemTestFunctionGroup.STS_CM_00004";
const std::string end00004StateEcu2
    = "/apd/Machines/testSuiteEcu2Machine/FunctionGroupSets/testSuiteEcu2FunctionGroups/SystemTestFunctionGroup.Off";
/** Enumeration of SubscriptionState */
enum SubscriptionState : uint8_t
{
    kSubscribed,
    kNotSubscribed,
    kSubscriptionPending
};

/**
 * Contains the integration tests for UDS services in the APD.
 */
class CMTest : public ::testing::Test
{
protected:
    /** Constructor
     *
     * \return          none
     */
    CMTest()
    { }

    /** Destructor
     *
     * \return          none
     */
    virtual ~CMTest()
    { }

    /** Initialization for the test cases
     *
     * \return          none
     */
    virtual void SetUp()
    { }

    /** Deinitialization for the test cases
     *
     * \return          none
     */
    virtual void TearDown()
    {
        diagTest1.Disconnect();
        diagTest2.Disconnect();
    }

    APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::DiagnosticTester diagTest1;
    APD::SYSTEMTEST::FRAMEWORK::DIAGNOSTICS::DiagnosticTester diagTest2;
};

}  // namespace CM
}  // namespace TESTCASES
}  // namespace SYSTEMTEST
}  // namespace APD
