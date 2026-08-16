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

#include <fstream>
#include <cstdlib>

#include "gtest/gtest.h"

#include "ara/diag/impl_type_monitoractiontype.h"
using ara::diag::MonitorActionType;
#include "ara/diag/impl_type_operationcyclestatetype.h"
using ara::diag::OperationCycleStateType;

#include "dem/events/dem_event.h"
using ara::diag::dem::event::DemEvent;
#include "dem/events/dem_dtc.h"
using ara::diag::dem::event::DemDtc;
#include "events/dtc_status_handler.h"
#include "dem/service_skeleton/dtc_information_impl.h"
#include "dem/events/event_related_data/diagnostic_freeze_frame.h"
using ara::diag::dem::eventdata::DiagnosticFreezeFrame;
#include "dem/config/did_configuration.h"
using ara::diag::dem::eventdata::DidConfiguration;

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

class TestDemEvent : public DemEvent
{
public:
    using DemEvent::DemEvent;
    virtual ~TestDemEvent() = default;

    auto FailureCounter() const
    {
        return failure_cycle_counter_;
    }

    auto AgingCounter() const
    {
        return aging_counter_;
    }

    auto AgingThreshold() const
    {
        return aging_cycle_counter_threshold_;
    }
};

const auto g_noDebounceConfig = StringToPropertyTree(R"..({
  "id": 0,
  "type": 2
})..");
const auto g_eventCfg = StringToPropertyTree(R"..({
  "id": 0,
  "cmwDiagEventSvcInstId": 100,
  "cmwDiagEventNotifcnSvcInstId": 200,
  "name": "event0",
  "agingCycleCounterThreshold": 7,
  "fccThreshold": 2,
  "agingAllowed": true,
  "provideEventStatusChangeNotification": false,
  "DiagnosticCommonProps": {
    "memoryEntryStorageTrigger": 0
  }
})..");
const auto g_dtcCfg = StringToPropertyTree(R"..({
  "id": 0,
  "cmwDtcInfoSvcInstId": 10,
  "udsDtcValue": 112233,
  "freezeFrameRef": 0,
  "diagnosticTroubleCodeProps": {
    "maxNumberFreezeFrameRecords": 1,
    "dtcMemMapPath": "/opt/DiagnosticManager/var/test_DTC_0"
  }
})..");

struct AgingTestFixture : ara::diag::internal::test::DiagBaseTest
{
    std::shared_ptr<TestDemEvent> ev;
    DemDtc::Ptr dtc;
    DiagnosticFreezeFrame::Ptr dff_ptr;
    DidConfiguration::Ptr did_ptr;

    AgingTestFixture()
        : ev(std::make_shared<TestDemEvent>(g_eventCfg, g_noDebounceConfig))
    { }

    virtual void SetUp()
    {
        std::ofstream myfile;
        myfile.open(g_dtcCfg.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath"), std::ios::out);
        myfile.write("0", 1);  // memory mapping handler needs file size >= 1
        myfile.close();

        /* setup event and DTC relations */
        dtc = std::make_shared<DemDtc>(g_dtcCfg);
        dff_ptr = std::make_shared<DiagnosticFreezeFrame>(1);
        /* add two dummy DID's */
        dff_ptr->addDidRef(std::make_shared<DidConfiguration>(StringToPropertyTree(R"..({
          "didId": 1,
          "didSize": 1,
          "representsVin": false
        })..")));
        dff_ptr->addDidRef(std::make_shared<DidConfiguration>(StringToPropertyTree(R"..({
          "didId": 2,
          "didSize": 1,
          "representsVin": false
        })..")));
        dtc->SetFFRef(dff_ptr);

        dtc->SetEvent(ev);
        ev->RegisterDtc(dtc);
    }
};

/*
 * Tests based on UDS ISO DTCAgingCounter example
 * */
TEST_F(AgingTestFixture, UdsAgingExample)
{
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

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
    EXPECT_EQ(0x40, ev->GetStatus().Get());

    // simulate reporting of a FAILED testResult
    ev->SetEventStatus(MonitorActionType::kFailed);

    // aging counter is still 0
    EXPECT_EQ(ev->AgingCounter(), 0);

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
    EXPECT_EQ(0x03, ev->GetStatus().Get());

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);

    EXPECT_EQ(ev->FailureCounter(), 1u);

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    ev->SetEventStatus(MonitorActionType::kFailed);

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    // aging counter is still 0
    EXPECT_EQ(ev->AgingCounter(), 0u);
    /*
     * 0 TF		0
     * 1 TFTOC	0
     * 2 PDTC		1
     * 3 CDTC		1
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	1
     * 7 WIR		0
     *  */
    EXPECT_EQ(0x6c, ev->GetDtc()->GetStatus().Get());
    EXPECT_EQ(0x40, ev->GetStatus().Get());

    /*
     * In the previous operation cycle no test has failed -> aging counter should
     * be incremented
     * */
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    // aging counter here is incremented
    EXPECT_EQ(ev->AgingCounter(), 1u);

    /*
     * 0 TF		0
     * 1 TFTOC	0
     * 2 PDTC	    0
     * 3 CDTC	    1
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	1
     * 7 WIR	    0
     *  */
    EXPECT_EQ(0x68, ev->GetDtc()->GetStatus().Get());
    EXPECT_EQ(0x40, ev->GetStatus().Get());

    /*
     * In this operation cycle there will be a passed test result so at the end of
     * it, aging counter should be incremented
     *  */
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    ev->SetEventStatus(MonitorActionType::kPassed);

    // aging counter should increment again
    EXPECT_EQ(ev->AgingCounter(), 2u);

    /*
     * 0 TF		0
     * 1 TFTOC	0
     * 2 PDTC		0
     * 3 CDTC		1
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	0
     * 7 WIR		0
     *  */
    EXPECT_EQ(0x28, ev->GetDtc()->GetStatus().Get());
    EXPECT_EQ(0x00, ev->GetStatus().Get());

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);
}

TEST_F(AgingTestFixture, AgingCriteriaSatisfied)
{
    int expected_ag_counter_value = -1;

    /* First operation cycle a failed test result is reported */
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    ev->SetEventStatus(MonitorActionType::kFailed);

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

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
    ev->SetEventStatus(MonitorActionType::kFailed);

    /* Expect that now CDTC is set */
    EXPECT_EQ(0x2F, ev->GetDtc()->GetStatus().Get());
    EXPECT_EQ(0x03, ev->GetStatus().Get());

    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);

    /* restart multiple operation cycles with no test resuts until aging criteria is fulfilled */
    for (int idx = 0; idx < ev->AgingThreshold(); idx++) {
        ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

        expected_ag_counter_value++;
        EXPECT_EQ(ev->AgingCounter(), expected_ag_counter_value);

        ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);
    }

    /*
     * 0 TF		0
     * 1 TFTOC	0
     * 2 PDTC		0
     * 3 CDTC		0 -> bit reset on aging criteria fulfillment
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	1
     * 7 WIR		0
     *  */
    EXPECT_EQ(0x60, ev->GetDtc()->GetStatus().Get());
    EXPECT_EQ(0x40, ev->GetStatus().Get());

    EXPECT_EQ(ev->AgingCounter(), ev->AgingThreshold());
}
