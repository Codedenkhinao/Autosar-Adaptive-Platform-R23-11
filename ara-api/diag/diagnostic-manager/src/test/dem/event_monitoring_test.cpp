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

#include <deque>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "ara/diag/impl_type_initmonitorreasontype.h"
using ara::diag::InitMonitorReasonType;
#include "ara/diag/impl_type_monitoractiontype.h"
using ara::diag::MonitorActionType;
#include "ara/diag/impl_type_operationcyclestatetype.h"
using ara::diag::OperationCycleStateType;
#include "dem/condition/enable_condition_group.h"
#include "dem/condition/enable_condition.h"
#include "dem/events/dem_dtc.h"
#include "dem/events/dem_event.h"
#include "events/dtc_status_handler.h"
#include "dem/service_skeleton/dtc_information_impl.h"
#include "dem/events/diagnostic_monitor.h"
#include "dem/opcycle/operation_cycle.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;
#include "dem/types/event_status.h"
#include "ara/core/result.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

using boost::property_tree::ptree;
using dem::opcycle::OperationCycle;
using condition::EnableConditionGroup;
using condition::EnableCondition;
using ::testing::Mock;
using ::testing::Eq;
using ::testing::Return;
using ::testing::_;
using ::testing::SaveArg;
using ::testing::StrictMock;

class MonitorActionEventStub : public DiagnosticMonitor::MonitorAction
{
public:
    MOCK_METHOD1(Subscribe, ara::core::Result<void>(std::size_t));
    MOCK_METHOD0(GetFreeSampleCount, size_t());

    virtual ~MonitorActionEventStub() = default;

    bool IsSubscribed() const override
    {
        return isSubscribed_;
    }

    void SetMonitorActionType(MonitorActionType type)
    {
        container.clear();
        container.push_back(ara::com::make_sample_ptr<MonitorActionType>(type));
    }

    virtual ara::core::Result<void> SetReceiveHandler(ara::com::EventReceiveHandler handler) override
    {
        receiveHandler_ = handler;
        return {};
    }

    // Override methods only so that this class is not abstract
    ara::com::SubscriptionState GetSubscriptionState() const override
    { }
    void Unsubscribe() override
    { }
    ara::core::Result<void> UnsetReceiveHandler() override
    {
        return {};
    }
    ara::core::Result<void> SetSubscriptionStateChangeHandler(ara::com::SubscriptionStateChangeHandler) override
    {
        return {};
    }
    void UnsetSubscriptionStateChangeHandler() override
    { }
    ara::core::Result<size_t> GetNewSamples(DiagnosticMonitor::MonitorAction::NewSamplesCallback&& fun, size_t)
    {
        fun(ara::com::make_sample_ptr<const MonitorActionType>(*container.back()));
        return 0;
    }

    using DataContainer = std::deque<pointer_type>;
    DataContainer container;

    bool isSubscribed_ = false;
    std::function<void()> receiveHandler_;
    MonitorActionType monitorAction = MonitorActionType::kPassed;
};

class DiagnosticMonitorMock : public DiagnosticMonitor
{
public:
    DiagnosticMonitorMock()
        : DiagnosticMonitor()
    { }

    virtual ~DiagnosticMonitorMock() = default;

    MOCK_METHOD1(InitMonitor, void(InitMonitorReasonType));

    ara::core::Optional<std::reference_wrapper<MonitorAction>> GetMonitorActionEvent() override
    {
        if (!serviceReady) {
            return ara::core::nullopt;
        }

        MonitorAction& monitorActionRef = monitorActionEvent_;
        return std::ref(monitorActionRef);
    }

    void StartFindProxy() override
    { }

    void SimulateServiceAvailabilityChange(bool serviceAvailable)
    {
        serviceReady = serviceAvailable;
        DiagnosticMonitor::Notify(serviceReady);
    }

    void SimulateMonitorActionEvent()
    {
        monitorActionEvent_.receiveHandler_();
    }

    bool IsReady() override
    {
        return serviceReady;
    }

    StrictMock<MonitorActionEventStub> monitorActionEvent_;
    bool serviceReady = false;
};

const auto g_cgConfig = StringToPropertyTree(R"..({
  "id": 0,
  "group": [
    false,
    false
  ]
})..");
const auto g_opCycleConfig = StringToPropertyTree(R"..({
  "id": 0,
  "cmwOpCycleSvcInstId": 1000,
  "name": "op"
})..");
const auto g_dtcConfig = StringToPropertyTree(R"..({
  "id": 1,
  "udsDtcValue": 18,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": ""
  }
})..");
const auto g_eventConfig = StringToPropertyTree(R"..({
  "id": 1,
  "cmwDiagEventSvcInstId": 100,
  "cmwDiagEventNotifcnSvcInstId": 200,
  "name": "event0",
  "agingCycleCounterThreshold": 7,
  "fccThreshold": 2,
  "agingAllowed": true,
  "provideEventStatusChangeNotification": false,
  "eventClearAllowed": "always"
})..");

struct EventMonitoringTestFixture : ara::diag::internal::test::DiagBaseTest
{
public:
    EventMonitoringTestFixture()
        : dtc_(std::make_shared<DemDtc>(g_dtcConfig))
        , event_(std::make_shared<DemEvent>(g_eventConfig))
        , operationCycle_(std::make_shared<OperationCycle>(g_opCycleConfig))
        , conditionGroup_(std::make_shared<EnableConditionGroup>(g_cgConfig))
        , monitorMock_(std::make_shared<DiagnosticMonitorMock>())
    { }

    virtual ~EventMonitoringTestFixture() = default;

    void SetUp()
    {
        dtc_->SetEvent(event_);
        operationCycle_->RegisterEvent(event_);

        event_->RegisterDtc(dtc_);
        event_->RegisterDiagnosticMonitor(monitorMock_);
        event_->RegisterEnableConditionGroup(conditionGroup_);
    }

    void SetCondition(unsigned int index, bool value)
    {
        EnableCondition& condition = conditionGroup_->GetConditions()[index];
        condition.SetCondition(value);
    }

    void ExpectSubscriptionToMonitorActionEvent()
    {
        EXPECT_CALL(monitorMock_->monitorActionEvent_, Subscribe(_)).Times(1);
    }

    void SetupDiagnosticMonitorWithEvent(MonitorActionType event)
    {
        monitorMock_->monitorActionEvent_.SetMonitorActionType(event);
        SetupDiagnosticMonitor();
    }

    void SetupDiagnosticMonitor()
    {
        ExpectSubscriptionToMonitorActionEvent();
        monitorMock_->SimulateServiceAvailabilityChange(true);
        monitorMock_->monitorActionEvent_.isSubscribed_ = true;
    }

    void StartOperationCycle()
    {
        EXPECT_CALL(*monitorMock_, InitMonitor(InitMonitorReasonType::kRestart)).Times(1);
        event_->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);
    }

    void SetTFEventStatus()
    {
        event_->SetDebouncedStatus(MonitorActionType::kFailed);
    }

    DemDtc::Ptr dtc_;
    DemEvent::Ptr event_;
    OperationCycle::Ptr operationCycle_;
    EnableConditionGroup::Ptr conditionGroup_;
    StrictMock<std::shared_ptr<DiagnosticMonitorMock>> monitorMock_;
};

TEST_F(EventMonitoringTestFixture, SubscriptionToMonitorActionEvent)
{
    ExpectSubscriptionToMonitorActionEvent();

    monitorMock_->SimulateServiceAvailabilityChange(true);

    EXPECT_TRUE(Mock::VerifyAndClearExpectations(monitorMock_.get()));
}

TEST_F(EventMonitoringTestFixture, AvoidResubscriptionToMonitorActionEvent)
{
    SetupDiagnosticMonitor();

    monitorMock_->SimulateServiceAvailabilityChange(true);

    EXPECT_TRUE(Mock::VerifyAndClearExpectations(monitorMock_.get()));
}

TEST_F(EventMonitoringTestFixture, ResetEventStatusForResetTestFailedEvent)
{
    StartOperationCycle();
    SetupDiagnosticMonitorWithEvent(MonitorActionType::kResetTestFailed);
    SetTFEventStatus();
    EXPECT_TRUE(event_->GetStatus().Get(types::EventStatusBit::kTestFailed));

    monitorMock_->SimulateMonitorActionEvent();

    EXPECT_TRUE(Mock::VerifyAndClearExpectations(monitorMock_.get()));

    ASSERT_FALSE(event_->GetStatus().Get(types::EventStatusBit::kTestFailed));
}

TEST_F(EventMonitoringTestFixture, IgnoreMonitorActionEventIfOperationCycleNotStarted)
{
    SetupDiagnosticMonitorWithEvent(MonitorActionType::kPassed);
    types::EventStatus statusBefore = event_->GetStatus();

    monitorMock_->SimulateMonitorActionEvent();

    // EXPECT_TRUE(Mock::VerifyAndClearExpectations(&(monitorMock_->monitorActionEvent_)));
    EXPECT_TRUE(Mock::VerifyAndClearExpectations(monitorMock_.get()));

    // event status remains unchanged
    EXPECT_EQ(event_->GetStatus(), statusBefore);
}

TEST_F(EventMonitoringTestFixture, InitMonitorAfterClearDtc)
{
    EXPECT_CALL(*monitorMock_, InitMonitor(Eq(InitMonitorReasonType::kClear))).Times(1);

    ClearDtcErrorCode ret = dtc_->Clear();

    ASSERT_EQ(ret, ClearDtcErrorCode::kSuccessful);
}

TEST_F(EventMonitoringTestFixture, InitMonitorAfterOpCycleStart)
{
    EXPECT_CALL(*monitorMock_, InitMonitor(Eq(InitMonitorReasonType::kRestart))).Times(1);

    operationCycle_->SetOperationCycleState(OperationCycleStateType::kStart);
}

TEST_F(EventMonitoringTestFixture, InitMonitorAfterOpCycleReStart)
{
    EXPECT_CALL(*monitorMock_, InitMonitor(Eq(InitMonitorReasonType::kRestart))).Times(1);
    operationCycle_->SetOperationCycleState(OperationCycleStateType::kStart);
    operationCycle_->SetOperationCycleState(OperationCycleStateType::kEnd);

    EXPECT_CALL(*monitorMock_, InitMonitor(Eq(InitMonitorReasonType::kRestart))).Times(1);
    operationCycle_->SetOperationCycleState(OperationCycleStateType::kStart);
}

TEST_F(EventMonitoringTestFixture, InitMonitorConditionGroupFulfilled)
{
    SetCondition(0, true);
    EXPECT_CALL(*monitorMock_, InitMonitor(Eq(InitMonitorReasonType::kReenabled))).Times(1);

    SetCondition(1, true);
}

TEST_F(EventMonitoringTestFixture, InitMonitorConditionGroupNotFulfilled)
{
    SetCondition(0, true);

    // Assert: InitMonitor is not called since the group is not fulfilled
    // Will fail if it is called since we are using a StrictMock
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
