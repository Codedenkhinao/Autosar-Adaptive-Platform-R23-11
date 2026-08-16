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

#include <stdio.h>
#include <fstream>
#include <iostream>

#include "boost/property_tree/ptree.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "ara/core/map.h"

#include "events/dem_dtc_group.h"
#include "events/dtc_status_handler.h"
#include "common/dtc_error_code.h"
#include "dem/events/event_related_data/memory_mapping_handler.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;
#include "dem/events/dem_dtc.h"
#include "dem/events/dem_event.h"
#include "dem/service_skeleton/dtc_information_impl.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

using ::testing::Eq;
using ::testing::Return;
using ::testing::AnyOf;

const auto g_dtcGroupConfig1 = StringToPropertyTree(R"..({
  "groupNumber": 123,
  "dtc": [{
    "id": 1,
    "udsDtcValue": 18,
    "cmwDtcInfoSvcInstId": 1000,
    "diagnosticTroubleCodeProps": {
      "dtcMemMapPath": "/opt/DiagnosticManager/var/OneDtc"
    }
  }]
})..");

const auto g_dtcGroupConfig2 = StringToPropertyTree(R"..({
  "groupNumber": 123,
  "dtc": [
    {
      "id": 1,
      "udsDtcValue": 18,
      "cmwDtcInfoSvcInstId": 1000,
      "diagnosticTroubleCodeProps": {
        "dtcMemMapPath": "/opt/DiagnosticManager/var/TwoDtc"
      }
    },
    {
      "id": 2,
      "udsDtcValue": 19,
      "cmwDtcInfoSvcInstId": 1000,
      "diagnosticTroubleCodeProps": {
        "dtcMemMapPath": "/opt/DiagnosticManager/var/TwoDtc"
      }
    }
  ]
})..");

const auto g_dtcConfig1 = StringToPropertyTree(R"..({
  "id": 123,
  "udsDtcValue": 18,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/DemDtcMock"
  }
})..");
const auto g_dtcConfig2 = StringToPropertyTree(R"..({
  "id": 124,
  "udsDtcValue": 19,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/DemDtcMock"
  }
})..");

class DemDtcMock : public DemDtc
{
public:
    using DemDtc::DemDtc;

    MOCK_METHOD0(Clear, ClearDtcErrorCode());
};

struct GroupTest : ara::diag::internal::test::DiagBaseTest
{ };

TEST_F(GroupTest, CreateGroup_OneDtc)
{
    DemDtcGroup::Ptr group = std::make_shared<DemDtcGroup>(g_dtcGroupConfig1);

    ASSERT_EQ(group->GetDtcCount(), 1u);
}

TEST_F(GroupTest, CreateGroup_TwoDtc)
{
    DemDtcGroup::Ptr group = std::make_shared<DemDtcGroup>(g_dtcGroupConfig2);

    ASSERT_EQ(group->GetDtcCount(), 2u);
}

TEST_F(GroupTest, GetDtc)
{
    DemDtcGroup::Ptr group = std::make_shared<DemDtcGroup>(g_dtcGroupConfig2);

    DemDtc::Ptr dtc = group->GetDtc(1);
    DemDtc::Ptr dtc2 = group->GetDtc(2);

    ASSERT_TRUE(dtc);
    ASSERT_EQ(dtc->GetValue(), 0x000012u);
    ASSERT_TRUE(dtc2);
    ASSERT_EQ(dtc2->GetValue(), 0x000013u);
}

TEST_F(GroupTest, GetGroupNumber)
{
    DemDtcGroup::Ptr group = std::make_shared<DemDtcGroup>(g_dtcGroupConfig1);

    ASSERT_EQ(group->GetGroupNumber(), 123u);
}

TEST_F(GroupTest, IterateOverDtcs)
{
    DemDtcGroup::Ptr group = std::make_shared<DemDtcGroup>(g_dtcGroupConfig2);

    auto iterator = group->Begin();
    ASSERT_THAT(iterator->second->GetValue(), AnyOf(0x000012, 0x000013));
    ASSERT_THAT(iterator->first, AnyOf(1, 2));
    ++iterator;
    ASSERT_THAT(iterator->second->GetValue(), AnyOf(0x000012, 0x000013));
    ASSERT_THAT(iterator->first, AnyOf(1, 2));
    ++iterator;
    ASSERT_EQ(iterator, group->End());
}

TEST_F(GroupTest, ClearGroup_allSuccessful)
{
    std::shared_ptr<DemDtcMock> dtc1 = std::make_shared<DemDtcMock>(g_dtcConfig1);
    std::shared_ptr<DemDtcMock> dtc2 = std::make_shared<DemDtcMock>(g_dtcConfig2);
    ara::core::Map<int, std::shared_ptr<DemDtc>> dtcs;
    dtcs.insert(std::make_pair(123, dtc1));
    dtcs.insert(std::make_pair(124, dtc2));

    DemDtcGroup::Ptr group = std::make_shared<DemDtcGroup>(1, dtcs);
    EXPECT_CALL(*dtc1, Clear()).WillOnce(Return(ClearDtcErrorCode::kSuccessful));
    EXPECT_CALL(*dtc2, Clear()).WillOnce(Return(ClearDtcErrorCode::kSuccessful));

    ClearDtcErrorCode code = group->Clear();

    ASSERT_EQ(code, ClearDtcErrorCode::kSuccessful);
}

TEST_F(GroupTest, ClearGroup_OneDtcDoesNotAllowClear)
{
    std::shared_ptr<DemDtcMock> dtc1 = std::make_shared<DemDtcMock>(g_dtcConfig1);
    std::shared_ptr<DemDtcMock> dtc2 = std::make_shared<DemDtcMock>(g_dtcConfig2);
    ara::core::Map<int, std::shared_ptr<DemDtc>> dtcs;
    dtcs.insert(std::make_pair(123, dtc1));
    dtcs.insert(std::make_pair(124, dtc2));

    DemDtcGroup::Ptr group = std::make_shared<DemDtcGroup>(1, dtcs);
    EXPECT_CALL(*dtc1, Clear()).WillOnce(Return(ClearDtcErrorCode::kClearNotAllowed));
    EXPECT_CALL(*dtc2, Clear()).WillOnce(Return(ClearDtcErrorCode::kSuccessful));

    ClearDtcErrorCode code = group->Clear();
    //  Result should still be successful, even though one dtc was not cleared
    ASSERT_EQ(code, ClearDtcErrorCode::kSuccessful);
}

TEST_F(GroupTest, ClearGroup_AllDtcsDoNotAllowClear)
{
    std::shared_ptr<DemDtcMock> dtc1 = std::make_shared<DemDtcMock>(g_dtcConfig1);
    std::shared_ptr<DemDtcMock> dtc2 = std::make_shared<DemDtcMock>(g_dtcConfig2);
    ara::core::Map<int, std::shared_ptr<DemDtc>> dtcs;
    dtcs.insert(std::make_pair(123, dtc1));
    dtcs.insert(std::make_pair(124, dtc2));

    DemDtcGroup::Ptr group = std::make_shared<DemDtcGroup>(1, dtcs);
    EXPECT_CALL(*dtc1, Clear()).WillOnce(Return(ClearDtcErrorCode::kClearNotAllowed));
    EXPECT_CALL(*dtc2, Clear()).WillOnce(Return(ClearDtcErrorCode::kClearNotAllowed));

    ClearDtcErrorCode code = group->Clear();
    ASSERT_EQ(code, ClearDtcErrorCode::kClearNotAllowed);
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
