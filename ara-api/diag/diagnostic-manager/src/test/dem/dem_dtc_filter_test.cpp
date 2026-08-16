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

#include "ara/core/optional.h"
#include "ara/core/vector.h"

#include "dem/dem_runtime_context.h"
#include "dem/events/dem_dtc_filter.h"
using ara::diag::dem::event::DemDtcFilter;
#include "dem/events/dem_dtc.h"
using ara::diag::dem::event::DemDtc;
#include "events/dtc_status_handler.h"
#include "dem/types/dtc_status.h"
using ara::diag::dem::types::DTCStatus;
using ara::diag::dem::types::DTCStatusBit;
#include "dem/service_skeleton/clear_dtc_impl.h"
#include "dem/service_skeleton/dtc_information_impl.h"

#include "ara/diag/impl_type_monitoractiontype.h"
using ara::diag::MonitorActionType;

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "gtest/gtest.h"
#include "gmock/gmock.h"

namespace
{
// DEMRuntimeContext expects this in constructor
boost::property_tree::ptree kConfig = ara::diag::common::StringToPropertyTree(R"..({
    "ClearDTC": {
      "cmwClearDtcSvcInstId": 1000
    },
    "DebounceAlgorithms":[],
    "Events":[],
    "OperationCycles":[],
    "eventToOpcycleMappings":[],
    "DTC":[],
    "eventToDtcMappings":[],
    "enableConditionGroups":[],
    "eventToDebounceAlgorithmMappings":[],
    "eventToEnableConditionGroupMapping":[],
    "DIDs":[],
    "freezeFrames":[],
    "DiagnosticMonitors":[],
    "eventToDiagnosticMonitorMappings":[]
  })..");
}  // namespace

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

using testing::Return;

class DtcRuntimeContextStub : public runtime::DemRuntimeContext
{
public:
    DtcRuntimeContextStub()
        : runtime::DemRuntimeContext(kConfig)
    { }

    virtual ~DtcRuntimeContextStub()
    { }

    MOCK_CONST_METHOD0(GetDtcs, ara::core::Vector<DemDtc::Ptr>());
};

const auto g_dtcConfig1 = StringToPropertyTree(R"..({
  "id": 1,
  "udsDtcValue": 7,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/filteredDTC1"
  }
})..");
const auto g_dtcConfig2 = StringToPropertyTree(R"..({
  "id": 2,
  "udsDtcValue": 8,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/filteredDTC2"
  }
})..");
const auto g_dtcConfig3 = StringToPropertyTree(R"..({
  "id": 3,
  "udsDtcValue": 9,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/filteredDTC3"
  }
})..");

struct DtcFilterFixture : ara::diag::internal::test::DiagBaseTest
{
    DtcFilterFixture()
        : filter(context_)
        , dtc1_(std::make_shared<DemDtc>(g_dtcConfig1))
        , dtc2_(std::make_shared<DemDtc>(g_dtcConfig2))
        , dtc3_(std::make_shared<DemDtc>(g_dtcConfig3))
        , returned_({dtc1_, dtc2_, dtc3_})
    { }

    virtual ~DtcFilterFixture()
    { }

    DtcRuntimeContextStub context_;
    DemDtcFilter filter;

    DemDtc::Ptr dtc1_;
    DemDtc::Ptr dtc2_;
    DemDtc::Ptr dtc3_;
    ara::core::Vector<DemDtc::Ptr> returned_;
};

TEST_F(DtcFilterFixture, ReportAllDTCs)
{
    ara::core::Vector<DemDtc::Ptr> expected(returned_);
    uint8_t expectedCount = 3u;
    uint8_t dtcStatusMask = DTCStatus().Get();

    EXPECT_CALL(context_, GetDtcs()).WillOnce(Return(returned_));

    ara::core::Vector<DemDtc::Ptr> actual = filter.GetDTCsFilteredBy(dtcStatusMask, 0xffu);
    uint8_t actualCount = actual.size();

    ASSERT_EQ(actualCount, expectedCount);
    ASSERT_EQ(actual, expected);
}

TEST_F(DtcFilterFixture, ReportTwoTestFailedDTCs)
{
    // arrange
    ara::core::Vector<DemDtc::Ptr> expected{dtc1_, dtc3_};
    uint8_t expectedCount = 2u;
    DTCStatus mask{};
    mask.Set(DTCStatusBit::kTestFailed);
    mask.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    mask.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);
    uint8_t dtcStatusMask = mask.Get();

    EXPECT_CALL(context_, GetDtcs()).WillOnce(Return(returned_));

    dtc1_->SetStatus(MonitorActionType::kFailed, true);
    dtc3_->SetStatus(MonitorActionType::kFailed, true);

    // act
    ara::core::Vector<DemDtc::Ptr> actual = filter.GetDTCsFilteredBy(dtcStatusMask, 0xffu);
    uint8_t actualCount = actual.size();

    // assert
    ASSERT_EQ(actualCount, expectedCount);
    ASSERT_EQ(actual, expected);
}

TEST_F(DtcFilterFixture, ReportOneTestFailedDTC)
{
    // arrange
    ara::core::Vector<DemDtc::Ptr> expected{dtc2_};
    uint8_t expectedCount = 1u;
    DTCStatus mask{};
    mask.Set(DTCStatusBit::kTestFailed);
    mask.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    mask.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);
    uint8_t dtcStatusMask = mask.Get();

    EXPECT_CALL(context_, GetDtcs()).WillOnce(Return(returned_));

    dtc2_->SetStatus(MonitorActionType::kFailed, true);

    // act
    ara::core::Vector<DemDtc::Ptr> actual = filter.GetDTCsFilteredBy(dtcStatusMask, 0xffu);
    uint8_t actualCount = actual.size();

    // assert
    ASSERT_EQ(actualCount, expectedCount);
    ASSERT_EQ(actual, expected);
}

TEST_F(DtcFilterFixture, ReportsNoDtcBecauseStatusAvailabilityFilter)
{
    // arrange
    ara::core::Vector<DemDtc::Ptr> expected{};
    uint8_t expectedCount = 0u;
    DTCStatus mask{};
    mask.Set(DTCStatusBit::kTestFailed);
    mask.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    mask.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);
    uint8_t dtcStatusMask = mask.Get();

    EXPECT_CALL(context_, GetDtcs()).WillOnce(Return(returned_));

    dtc2_->SetStatus(MonitorActionType::kFailed, true);

    // act
    // although kTestFailed is set after SetStatus as in the test above,
    // no DemDtc::GetStatus() value fits the two masks together!
    ara::core::Vector<DemDtc::Ptr> actual = filter.GetDTCsFilteredBy(dtcStatusMask, 0xfeu);
    uint8_t actualCount = actual.size();

    // assert
    ASSERT_EQ(actualCount, expectedCount);
    ASSERT_EQ(actual, expected);
}

TEST_F(DtcFilterFixture, GetsDTCWithValue7)
{
    // arrange
    auto expected = dtc1_;
    uint32_t dtcValue = 7u;

    EXPECT_CALL(context_, GetDtcs()).WillOnce(Return(returned_));

    // act
    auto optionalDTC = filter.GetDTCBy(dtcValue);

    // assert
    ASSERT_TRUE(optionalDTC);

    auto actual = *optionalDTC;
    ASSERT_EQ(actual, expected);
}

TEST_F(DtcFilterFixture, GetsDTCWithValue8)
{
    // arrange
    auto expected = dtc2_;
    uint32_t dtcValue = 8u;

    EXPECT_CALL(context_, GetDtcs()).WillOnce(Return(returned_));

    // act
    auto optionalDTC = filter.GetDTCBy(dtcValue);

    // assert
    ASSERT_TRUE(optionalDTC);

    auto actual = *optionalDTC;
    ASSERT_EQ(actual, expected);
}

TEST_F(DtcFilterFixture, GetsDTCWithValue9)
{
    // arrange
    auto expected = dtc3_;
    uint32_t dtcValue = 9u;

    EXPECT_CALL(context_, GetDtcs()).WillOnce(Return(returned_));

    // act
    auto optionalDTC = filter.GetDTCBy(dtcValue);

    // assert
    ASSERT_TRUE(optionalDTC);

    auto actual = *optionalDTC;
    ASSERT_EQ(actual, expected);
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
