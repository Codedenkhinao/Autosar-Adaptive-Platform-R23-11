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

#include "dem/events/dem_dtc.h"
using ara::diag::dem::event::DemDtc;
#include "dem/events/dem_event.h"
using ara::diag::dem::event::DemEvent;
#include "events/dtc_status_handler.h"
#include "dem/service_skeleton/dtc_information_impl.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

class TestEvent : public DemEvent
{
public:
    using DemEvent::DemEvent;
    virtual ~TestEvent() = default;

    using DemEvent::ClearStatus;
};

struct UdsDTCStatusByteTestFixture : ara::diag::internal::test::DiagBaseTest
{
    boost::property_tree::ptree event_cfg;
    std::shared_ptr<TestEvent> ev;

    virtual void SetUp()
    {
        ev = std::make_shared<TestEvent>(StringToPropertyTree(R"..({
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
    }
};

TEST_F(UdsDTCStatusByteTestFixture, TestFailedScenario1)
{
    // SetOperationCycleState calls this method for associated events to the
    // respective operation cycle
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
}

TEST_F(UdsDTCStatusByteTestFixture, TestFailedScenario2)
{
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    ev->SetEventStatus(MonitorActionType::kFailed);
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);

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

TEST_F(UdsDTCStatusByteTestFixture, TestFailedScenario3)
{
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);
    ev->SetEventStatus(MonitorActionType::kFailed);
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    /*
     * 0 TF		0
     * 1 TFTOC	0
     * 2 PDTC		1
     * 3 CDTC		0
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	1
     * 7 WIR		0
     *  */
    EXPECT_EQ(0x64, ev->GetDtc()->GetStatus().Get());
}

TEST_F(UdsDTCStatusByteTestFixture, TestFailedScenario4)
{
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);
    ev->SetEventStatus(MonitorActionType::kFailed);

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);

    EXPECT_EQ(0x27, ev->GetDtc()->GetStatus().Get());

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    ev->SetEventStatus(MonitorActionType::kFailed);

    /*
     * 0 TF		1
     * 1 TFTOC	1
     * 2 PDTC		1
     * 3 CDTC		1
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	0
     * 7 WIR		0
     *  */
    EXPECT_EQ(0x2F, ev->GetDtc()->GetStatus().Get());
}

TEST_F(UdsDTCStatusByteTestFixture, TestFailedScenario5)
{
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);
    ev->SetEventStatus(MonitorActionType::kFailed);
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);
    ev->SetEventStatus(MonitorActionType::kFailed);

    ev->ClearStatus();

    /*
     * 0 TF		0
     * 1 TFTOC	0
     * 2 PDTC		0
     * 3 CDTC		0
     * 4 TNCSLC	1
     * 5 TFSLC	0
     * 6 TNCTOC	1
     * 7 WIR		0
     *  */
    EXPECT_EQ(0x50, ev->GetDtc()->GetStatus().Get());
}
