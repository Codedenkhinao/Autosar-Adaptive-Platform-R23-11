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

#include "boost/property_tree/ptree.hpp"
#include "gtest/gtest.h"

#include "ara/diag/impl_type_monitoractiontype.h"
using ara::diag::MonitorActionType;

#include "dem/condition/enable_condition_group.h"
#include "events/counter_debounce.h"
#include "dem/events/dem_dtc.h"
#include "dem/events/dem_event.h"
#include "events/dtc_status_handler.h"
#include "dem/service_skeleton/dtc_information_impl.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

namespace ara
{
namespace diag
{
namespace dem
{

const auto g_cgConfig = StringToPropertyTree(R"..({
  "id": 0,
  "group": [
    true,
    true
  ]
})..");
const auto g_dtcConfig = StringToPropertyTree(R"..({
  "id": 1,
  "udsDtcValue": 18,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": ""
  }
})..");
const auto g_noDebounceConfig = StringToPropertyTree(R"..({
  "id": 0,
  "type": 2
})..");
const auto g_debounceConfig = StringToPropertyTree(R"..({
  "id": 0,
  "type": 0,
  "counterDecrementStepSize": 3,
  "counterIncrementStepSize": 3,
  "counterJumpDownValue": 30,
  "counterJumpUpValue": 20,
  "counterFailedThreshold": 127,
  "counterPassedThreshold": -128,
  "counterJumpDown": true,
  "counterJumpUp": true
})..");
const auto g_eventConfig = StringToPropertyTree(R"..({
  "id": 0,
  "cmwDiagEventSvcInstId": 100,
  "cmwDiagEventNotifcnSvcInstId": 200,
  "name": "event0",
  "agingCycleCounterThreshold": 7,
  "fccThreshold": 2,
  "agingAllowed": true,
  "provideEventStatusChangeNotification": false,
  "eventClearAllowed": "always"
})..");

struct DemEventWithNoDebouncing : ara::diag::internal::test::DiagBaseTest
{
    DemEventWithNoDebouncing()
        : enableConditionGroup_(std::make_shared<condition::EnableConditionGroup>(g_cgConfig))
        , eventWithoutDebouncing_(std::make_shared<event::DemEvent>(g_eventConfig))
        , eventWithNoDebouncing_(std::make_shared<event::DemEvent>(g_eventConfig, g_noDebounceConfig))
        , debounceManagerForEventWithoutDebouncing_(eventWithoutDebouncing_->GetDebounceManager())
        , debounceManagerForEventWithNoDebouncing_(eventWithNoDebouncing_->GetDebounceManager())
    {
        eventWithoutDebouncing_->RegisterEnableConditionGroup(enableConditionGroup_);
        event::DemDtc::Ptr dtc1 = std::make_shared<event::DemDtc>(g_dtcConfig);
        eventWithoutDebouncing_->RegisterDtc(dtc1);
        dtc1->SetEvent(eventWithoutDebouncing_);

        eventWithNoDebouncing_->RegisterEnableConditionGroup(enableConditionGroup_);
        event::DemDtc::Ptr dtc2 = std::make_shared<event::DemDtc>(g_dtcConfig);
        eventWithNoDebouncing_->RegisterDtc(dtc2);
        dtc2->SetEvent(eventWithNoDebouncing_);
    }

    virtual ~DemEventWithNoDebouncing() = default;

    void IndicateReportedStatus(MonitorActionType monitorAction)
    {
        debounceManagerForEventWithoutDebouncing_->IndicateReportedStatus(monitorAction);
        debounceManagerForEventWithNoDebouncing_->IndicateReportedStatus(monitorAction);
    }

    std::pair<uint8_t, uint8_t> GetDebounceStates()
    {
        return std::pair<uint8_t, uint8_t>(
            eventWithoutDebouncing_->GetDiagnosticEventInterface().GetDebouncingOfEvent().get().debouncingState,
            eventWithNoDebouncing_->GetDiagnosticEventInterface().GetDebouncingOfEvent().get().debouncingState);
    }

    std::pair<int8_t, int8_t> GetFDCs()
    {
        return std::pair<int8_t, int8_t>(
            eventWithoutDebouncing_->GetDiagnosticEventInterface().FaultDetectionCounter().get().faultDetectionCounter,
            eventWithNoDebouncing_->GetDiagnosticEventInterface().FaultDetectionCounter().get().faultDetectionCounter);
    }

    condition::EnableConditionGroup::Ptr enableConditionGroup_;
    event::DemEvent::Ptr eventWithoutDebouncing_;
    event::DemEvent::Ptr eventWithNoDebouncing_;
    event::DebounceManager::Ptr debounceManagerForEventWithoutDebouncing_;
    event::DebounceManager::Ptr debounceManagerForEventWithNoDebouncing_;
};

struct DemEventWithCounterBasedDebouncing : ara::diag::internal::test::DiagBaseTest
{
    DemEventWithCounterBasedDebouncing()
        : enableConditionGroup_(std::make_shared<condition::EnableConditionGroup>(g_cgConfig))
        , event_(std::make_shared<event::DemEvent>(g_eventConfig, g_debounceConfig))
        , debounceManager_(event_->GetDebounceManager())
    {
        event_->RegisterEnableConditionGroup(enableConditionGroup_);
        event::DemDtc::Ptr dtc1 = std::make_shared<event::DemDtc>(g_dtcConfig);
        event_->RegisterDtc(dtc1);
        dtc1->SetEvent(event_);
    }

    virtual ~DemEventWithCounterBasedDebouncing() = default;

    condition::EnableConditionGroup::Ptr enableConditionGroup_;
    event::DemEvent::Ptr event_;
    event::DebounceManager::Ptr debounceManager_;
};

TEST_F(DemEventWithNoDebouncing, GetDebouncingOfEventWhenDebouncingHasNotTakenPlace)
{
    uint8_t expected = 0x00;

    auto debounceStates = GetDebounceStates();

    ASSERT_EQ(debounceStates.first, debounceStates.second);
    ASSERT_EQ(debounceStates.first, expected);
    ASSERT_EQ(debounceStates.second, expected);
}

TEST_F(DemEventWithNoDebouncing, GetDebouncingOfEventWhenPrefailedReported)
{
    uint8_t expected = 0x02;
    this->IndicateReportedStatus(MonitorActionType::kPrefailed);

    auto debounceStates = GetDebounceStates();

    ASSERT_EQ(debounceStates.first, debounceStates.second);
    ASSERT_EQ(debounceStates.first, expected);
    ASSERT_EQ(debounceStates.second, expected);
}

TEST_F(DemEventWithNoDebouncing, GetDebouncingOfEventWhenFailedReported)
{
    uint8_t expected = 0x02;
    this->IndicateReportedStatus(MonitorActionType::kFailed);

    auto debounceStates = GetDebounceStates();

    ASSERT_EQ(debounceStates.first, debounceStates.second);
    ASSERT_EQ(debounceStates.first, expected);
    ASSERT_EQ(debounceStates.second, expected);
}

TEST_F(DemEventWithNoDebouncing, GetDebouncingOfEventWhenPrepassedReported)
{
    uint8_t expected = 0x18;
    this->IndicateReportedStatus(MonitorActionType::kPrepassed);

    auto debounceStates = GetDebounceStates();

    ASSERT_EQ(debounceStates.first, debounceStates.second);
    ASSERT_EQ(debounceStates.first, expected);
    ASSERT_EQ(debounceStates.second, expected);
}

TEST_F(DemEventWithNoDebouncing, GetDebouncingOfEventWhenPassedReported)
{
    uint8_t expected = 0x18;
    this->IndicateReportedStatus(MonitorActionType::kPassed);

    auto debounceStates = GetDebounceStates();

    ASSERT_EQ(debounceStates.first, debounceStates.second);
    ASSERT_EQ(debounceStates.first, expected);
    ASSERT_EQ(debounceStates.second, expected);
}

TEST_F(DemEventWithCounterBasedDebouncing, GetDebouncingOfEventWhenDebouncingHasNotTakenPlace)
{
    uint8_t expected = 0x00;

    uint8_t actual = event_->GetDebouncingOfEvent();

    ASSERT_EQ(actual, expected);
}

TEST_F(DemEventWithCounterBasedDebouncing, GetDebouncingOfEventWhenPrefailedReported)
{
    uint8_t expected = 0x01;
    debounceManager_->IndicateReportedStatus(MonitorActionType::kPrefailed);

    uint8_t actual = event_->GetDebouncingOfEvent();

    ASSERT_EQ(actual, expected);
}

TEST_F(DemEventWithCounterBasedDebouncing, GetDebouncingOfEventWhenFailedReported)
{
    uint8_t expected = 0x02;
    debounceManager_->IndicateReportedStatus(MonitorActionType::kFailed);

    uint8_t actual = event_->GetDebouncingOfEvent();

    ASSERT_EQ(actual, expected);
}

TEST_F(DemEventWithCounterBasedDebouncing, GetDebouncingOfEventWhenPrepassedReported)
{
    uint8_t expected = 0x04;
    debounceManager_->IndicateReportedStatus(MonitorActionType::kPrepassed);

    uint8_t actual = event_->GetDebouncingOfEvent();

    ASSERT_EQ(actual, expected);
}

TEST_F(DemEventWithCounterBasedDebouncing, GetDebouncingOfEventWhenPassedReported)
{
    uint8_t expected = 0x18;
    debounceManager_->IndicateReportedStatus(MonitorActionType::kPassed);

    uint8_t actual = event_->GetDebouncingOfEvent();

    ASSERT_EQ(actual, expected);
}

TEST_F(DemEventWithNoDebouncing, GetFaultDetectionCounterWhenDebouncingHasNotTakenPlace)
{
    int8_t expected = 0;

    auto fdcs = GetFDCs();

    ASSERT_EQ(fdcs.first, fdcs.second);
    ASSERT_EQ(fdcs.first, expected);
    ASSERT_EQ(fdcs.second, expected);
}

TEST_F(DemEventWithNoDebouncing, GetFaultDetectionCounterWhenPrefailedReported)
{
    int8_t expected = 127;
    this->IndicateReportedStatus(MonitorActionType::kPrefailed);

    auto fdcs = GetFDCs();

    ASSERT_EQ(fdcs.first, fdcs.second);
    ASSERT_EQ(fdcs.first, expected);
    ASSERT_EQ(fdcs.second, expected);
}

TEST_F(DemEventWithNoDebouncing, GetFaultDetectionCounterWhenFailedReported)
{
    int8_t expected = 127;
    this->IndicateReportedStatus(MonitorActionType::kFailed);

    auto fdcs = GetFDCs();

    ASSERT_EQ(fdcs.first, fdcs.second);
    ASSERT_EQ(fdcs.first, expected);
    ASSERT_EQ(fdcs.second, expected);
}

TEST_F(DemEventWithNoDebouncing, GetFaultDetectionCounterWhenPrepassedReported)
{
    int8_t expected = -128;
    this->IndicateReportedStatus(MonitorActionType::kPrepassed);

    auto fdcs = GetFDCs();

    ASSERT_EQ(fdcs.first, fdcs.second);
    ASSERT_EQ(fdcs.first, expected);
    ASSERT_EQ(fdcs.second, expected);
}

TEST_F(DemEventWithNoDebouncing, GetFaultDetectionCounterWhenPassedReported)
{
    int8_t expected = -128;
    this->IndicateReportedStatus(MonitorActionType::kPassed);

    auto fdcs = GetFDCs();

    ASSERT_EQ(fdcs.first, fdcs.second);
    ASSERT_EQ(fdcs.first, expected);
    ASSERT_EQ(fdcs.second, expected);
}

TEST_F(DemEventWithCounterBasedDebouncing, GetFaultDetectionCounterWhenDebouncingHasNotTakenPlace)
{
    int8_t expected = 0;

    int8_t actual = event_->GetFaultDetectionCounter();

    ASSERT_EQ(actual, expected);
}

TEST_F(DemEventWithCounterBasedDebouncing, GetFaultDetectionCounterWhenPrefailedReported)
{
    int8_t expected = 23;  // = 20 + 3 = JumpUpValue + debounce increment
    debounceManager_->IndicateReportedStatus(MonitorActionType::kPrefailed);

    int8_t actual = event_->GetFaultDetectionCounter();

    ASSERT_EQ(actual, expected);
}

TEST_F(DemEventWithCounterBasedDebouncing, GetFaultDetectionCounterWhenFailedReported)
{
    int8_t expected = 127;
    debounceManager_->IndicateReportedStatus(MonitorActionType::kFailed);

    int8_t actual = event_->GetFaultDetectionCounter();

    ASSERT_EQ(actual, expected);
}

TEST_F(DemEventWithCounterBasedDebouncing, GetFaultDetectionCounterWhenPrepassedReported)
{
    int8_t expected = -3;
    debounceManager_->IndicateReportedStatus(MonitorActionType::kPrepassed);

    int8_t actual = event_->GetFaultDetectionCounter();

    ASSERT_EQ(actual, expected);
}

TEST_F(DemEventWithCounterBasedDebouncing, GetFaultDetectionCounterWhenPassedReported)
{
    int8_t expected = -128;
    debounceManager_->IndicateReportedStatus(MonitorActionType::kPassed);

    int8_t actual = event_->GetFaultDetectionCounter();

    ASSERT_EQ(actual, expected);
}

}  // namespace dem
}  // namespace diag
}  // namespace ara
