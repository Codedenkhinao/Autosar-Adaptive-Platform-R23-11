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

#include "ara/diag/impl_type_monitoractiontype.h"
using ara::diag::MonitorActionType;
#include "ara/diag/impl_type_operationcyclestatetype.h"
using ara::diag::OperationCycleStateType;

#include "dem/condition/enable_condition_group.h"
using ara::diag::dem::condition::EnableConditionGroup;
#include "dem/events/dem_dtc.h"
using ara::diag::dem::event::DemDtc;
#include "dem/events/dem_event.h"
using ara::diag::dem::event::DemEvent;
#include "events/dtc_status_handler.h"
#include "dem/service_skeleton/dtc_information_impl.h"
#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

class TestConditionGroup : public EnableConditionGroup
{
public:
    using EnableConditionGroup::EnableConditionGroup;

    void DisableCondition(const unsigned idx = 0)
    {
        conditions_[idx].SetCondition(false);
    }
};

struct EnableConditionTest : ara::diag::internal::test::DiagBaseTest
{ };

TEST_F(EnableConditionTest, EnableConditionTest01)
{
    auto ev = std::make_shared<DemEvent>(StringToPropertyTree(R"..({
      "id": 0,
      "cmwDiagEventSvcInstId": 100,
      "cmwDiagEventNotifcnSvcInstId": 200,
      "name": "event0",
      "agingCycleCounterThreshold": 7,
      "fccThreshold": 2,
      "agingAllowed": false,
      "provideEventStatusChangeNotification": false
    }).."));

    auto dtc = std::make_shared<DemDtc>(StringToPropertyTree(R"..({
      "id": 1,
      "udsDtcValue": 18,
      "cmwDtcInfoSvcInstId": 1000,
      "diagnosticTroubleCodeProps": {
        "dtcMemMapPath": ""
      }
    }).."));

    ev->RegisterDtc(dtc);
    dtc->SetEvent(ev);

    auto ec_group = std::make_shared<TestConditionGroup>(StringToPropertyTree(R"..({
      "id": 0,
      "group": [
        true,
        true
      ]
    }).."));

    ev->RegisterEnableConditionGroup(ec_group);

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    ev->SetEventStatus(MonitorActionType::kFailed);

    /*
     * 0 TF		1
     * 1 TFTOC	1
     * 2 PDTC		1
     * 3 CDTC		0
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	0
     * 7 WIR		0
     *  */
    EXPECT_EQ(0x27, ev->GetDtc()->GetStatus().Get());

    /* If one enable condition is false SetEventStatus should be ignored */
    ec_group->DisableCondition();

    ev->SetEventStatus(MonitorActionType::kPassed);

    /*
     * 0 TF		1
     * 1 TFTOC	1
     * 2 PDTC		1
     * 3 CDTC		0
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	0
     * 7 WIR		0
     *  */
    EXPECT_EQ(0x27, ev->GetDtc()->GetStatus().Get());
}

TEST_F(EnableConditionTest, ConditionGroupStatusChanged)
{
    auto ec_group = std::make_shared<TestConditionGroup>(StringToPropertyTree(R"..({
      "id": 0,
      "group": [
        true,
        true
      ]
    }).."));

    bool callbackHasBeenCalled = false;
    ec_group->OnEnableConditionGroupStatusChanged([&]() { callbackHasBeenCalled = true; });

    // changing a condition should trigger the callback
    ec_group->DisableCondition();

    ASSERT_TRUE(callbackHasBeenCalled);
}

TEST_F(EnableConditionTest, ConditionStatusChangedCallback)
{
    auto ec_group = std::make_shared<TestConditionGroup>(StringToPropertyTree(R"..({
      "id": 0,
      "group": [
        true,
        true
      ]
    }).."));

    bool callbackHasBeenCalled = false;
    ec_group->DisableCondition();
    ec_group->OnEnableConditionGroupStatusChanged([&]() { callbackHasBeenCalled = true; });

    ec_group->DisableCondition();

    ASSERT_FALSE(callbackHasBeenCalled);
}

TEST_F(EnableConditionTest, ConditionStatusChangeIgnoredIfGroupStatusRemains)
{
    auto ec_group = std::make_shared<TestConditionGroup>(StringToPropertyTree(R"..({
      "id": 0,
      "group": [
        true,
        true
      ]
    }).."));

    bool callbackHasBeenCalled = false;
    ec_group->DisableCondition();
    ec_group->OnEnableConditionGroupStatusChanged([&]() { callbackHasBeenCalled = true; });

    ec_group->DisableCondition(1);  // group status was already false

    ASSERT_FALSE(callbackHasBeenCalled);
}
