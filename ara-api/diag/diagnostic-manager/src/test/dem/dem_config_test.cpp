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
using ::testing::HasSubstr;

#include "dem/dem_runtime_context.h"
using ara::diag::dem::runtime::DemRuntimeContext;
#include "dem/events/dem_dtc.h"
#include "events/dem_dtc_group.h"
#include "dem/events/dem_event.h"
#include "dem/service_skeleton/clear_dtc_impl.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

/*
 * Each test will validate different aspects of configuration loading
 */
auto g_config = StringToPropertyTree(R"..({
  "DebounceAlgorithms": [
    {
      "id": "0",
      "type": "0",
      "counterDecrementStepSize": "3",
      "counterIncrementStepSize": "3",
      "counterJumpDownValue": "30",
      "counterJumpUpValue": "20",
      "counterFailedThreshold": "127",
      "counterPassedThreshold": "-128",
      "counterJumpDown": "true",
      "counterJumpUp": "true"
    }
  ],
  "eventToDebounceAlgorithmMappings": [
    {
      "event": "0",
      "debounceAlgorithm": "0"
    }
  ],
  "OperationCycles": [
    {
      "id": "0",
      "cmwOpCycleSvcInstId": "100",
      "name": "opcycle1"
    }
  ],
  "Events": [
    {
      "id": "0",
      "cmwDiagEventSvcInstId": "100",
      "cmwDiagEventNotifcnSvcInstId": "200",
      "name": "event0",
      "eventClearAllowed": "requiresCallbackExecution",
      "agingCycleCounterThreshold": "4",
      "fccThreshold": "2",
      "agingAllowed": "true",
      "provideEventStatusChangeNotification": "true"
    },
    {
      "id": "1",
      "cmwDiagEventSvcInstId": "100",
      "cmwDiagEventNotifcnSvcInstId": "200",
      "name": "event1",
      "eventClearAllowed": "requiresCallbackExecution",
      "agingCycleCounterThreshold": "4",
      "fccThreshold": "2",
      "agingAllowed": "true",
      "provideEventStatusChangeNotification": "true"
    }
  ],
  "eventToOpcycleMappings": [
    {
      "event": "0",
      "opcycle": "0"
    }
  ],
  "DTC": [
    {
      "groupNumber": "1",
      "dtc": [
        {
          "id": "0",
          "cmwDtcInfoSvcInstId": "0",
          "udsDtcValue": "1122867",
          "diagnosticTroubleCodeProps": {
            "dtcMemMapPath": "/opt/DiagnosticManager/var/test_DTC_0",
            "freezeFrameRef": "1",
            "maxNumberFreezeFrameRecords": "1"
          }
        }
      ]
    },
    {
      "groupNumber": "16777215",
      "dtc": [
        {
          "id": "0",
          "cmwDtcInfoSvcInstId": "0",
          "udsDtcValue": "1122867",
          "diagnosticTroubleCodeProps": {
            "dtcMemMapPath": "/opt/DiagnosticManager/var/test_DTC_0",
            "freezeFrameRef": "1",
            "maxNumberFreezeFrameRecords": "1"
          }
        }
      ]
    }
  ],
  "DIDs": [
    {
      "didId": "0",
      "didSize": "0",
      "representsVin": "1"
    },
    {
      "didId": "1",
      "didSize": "1"
    }
  ],
  "freezeFrames": [
    {
      "recordNo": "1",
      "dids": "0x7fffce026b10",
      "update": "false",
      "trigger": "0"
    }
  ],
  "eventToDtcMappings": [
    {
      "event": "0",
      "dtcId": "0"
    }
  ],
  "enableConditionGroups": [
    {
      "id": "0",
      "group": [
        "true",
        "true"
      ]
    }
  ],
  "eventToEnableConditionGroupMapping": "",
  "ClearDTC": {
    "cmwClearDtcSvcInstId": "3000"
  },
  "DiagnosticCommonProps": {
    "clearDtcLimitation": "allSupportedDtcs"
  },
  "DiagnosticMonitors": [
    {
      "id": "0",
      "cmwDiagnosticMonitorSvcInstId": "100"
    }
  ],
  "eventToDiagnosticMonitorMappings": [
    {
      "event": "0",
      "diagnosticMonitor": "0"
    }
  ]
})..");

class TestRuntimeContext : public DemRuntimeContext
{
public:
    using DemRuntimeContext::DemRuntimeContext;
    virtual ~TestRuntimeContext() = default;

    auto EventsCount()
    {
        return events_.size();
    }
    auto OperationCyclesCount()
    {
        return operation_cycles_.size();
    }
    auto EnableConditionGroupsCount()
    {
        return enable_condition_groups_.size();
    }
    auto DtcGroupsCount()
    {
        return dtcGroups_.size();
    }
};

struct DemConfigTest : ara::diag::internal::test::DiagBaseTest
{ };

/*
 * Test if event configuration is loaded
 * */
TEST_F(DemConfigTest, ConfigurationLoading)
{
    ::testing::internal::CaptureStdout();

    TestRuntimeContext dem_runtime_context_{g_config};

    auto actual = ::testing::internal::GetCapturedStdout();

    /* Check if configuration data is processed accordingly */
    EXPECT_EQ(dem_runtime_context_.EventsCount(), 1u);  // expect 1 event in cfg, although two were configured
    EXPECT_THAT(actual, HasSubstr("Skipping event with id = 1 : No mapping to DTC configured in DEXT!"));

    EXPECT_EQ(dem_runtime_context_.OperationCyclesCount(), 1u);  // expect 1 operation cycle in cfg
    EXPECT_EQ(dem_runtime_context_.EnableConditionGroupsCount(), 1u);  // expect 1 operation cycle in cfg
    // default group 0xffffff is added automatically. If 0xffffff is used as an identifier the group is ignored.
    EXPECT_EQ(dem_runtime_context_.DtcGroupsCount(), 2u);
    EXPECT_EQ(dem_runtime_context_.GetDtcs().size(), 1u);
}

TEST_F(DemConfigTest, DtcInizialization)
{
    TestRuntimeContext dem_runtime_context_{g_config};

    auto dtc = dem_runtime_context_.GetDtcForUdsId(0x112233);
    ASSERT_NE(dtc, nullptr);
    ASSERT_EQ(dtc->GetValue(), 0x112233u);
    auto dtcById = dem_runtime_context_.GetDtc(0);
    ASSERT_EQ(dtc, dtcById);

    auto dtcGroup = dem_runtime_context_.GetDtcGroup(1);
    ASSERT_NE(dtcGroup, nullptr);
    ASSERT_EQ(dtcGroup->GetGroupNumber(), 1u);

    auto allDtcsGroup = dem_runtime_context_.GetDtcGroup(0xFFFFFF);
    ASSERT_NE(allDtcsGroup, nullptr);
    ASSERT_EQ(allDtcsGroup->GetGroupNumber(), 0xFFFFFFu);
    ASSERT_EQ(allDtcsGroup->GetDtcCount(), 1u);

    auto dtc0 = dtcGroup->GetDtc(0);
    ASSERT_NE(dtc0, nullptr);
    ASSERT_EQ(dtc0->GetValue(), 0x112233u);

    auto props = dem_runtime_context_.GetCommonProps();
    ASSERT_NE(props, nullptr);
    ASSERT_TRUE(props->IsClearSingleDTCAllowed());

    auto event = dem_runtime_context_.GetEvent(0);
    ASSERT_NE(event, nullptr);
    ASSERT_FALSE(event->IsClearAllowed());
}

TEST_F(DemConfigTest, GetDTCs)
{
    TestRuntimeContext context{g_config};
    // One of the DTCs will be dropped because no Event Mapping exists!
    uint8_t expectedCount = 1u;
    auto expectedDTC = context.GetDtcForUdsId(0x112233);

    auto actualDTCs = context.GetDtcs();
    uint8_t actualCount = actualDTCs.size();
    auto actualDTC = actualDTCs.at(0);

    ASSERT_GT(actualCount, 0u);
    ASSERT_EQ(actualCount, expectedCount);
    ASSERT_EQ(actualDTC, expectedDTC);
}
