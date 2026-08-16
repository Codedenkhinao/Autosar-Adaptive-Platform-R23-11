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

#include "events/counter_debounce.h"
#include "dem/events/dem_dtc.h"
#include "dem/events/dem_event.h"
#include "events/dtc_status_handler.h"
#include "dem/service_skeleton/dtc_information_impl.h"
#include "dem/types/std_types.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

namespace ara
{
namespace diag
{
namespace dem
{

const auto g_dtcConfig = StringToPropertyTree(R"..({
  "id": 1,
  "udsDtcValue": 18,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/CounterBasedDebounceTest"
  }
})..");

struct CounterBasedDebounceTestFixture : ara::diag::internal::test::DiagBaseTest
{
    event::DebounceManager::Ptr debounce_manager_;
    boost::property_tree::ptree event_config_;
    boost::property_tree::ptree debounce_algorithm_;
    event::DemEvent::Ptr ev;

    void SetUpConfig()
    {
        event_config_.put<int>("id", 0);
        event_config_.put<int>("cmwDiagEventSvcInstId", 100);
        event_config_.put<int>("cmwDiagEventNotifcnSvcInstId", 200);
        event_config_.put<std::string>("name", "event0");
        event_config_.put<int>("agingCycleCounterThreshold", 7);
        event_config_.put<int>("fccThreshold", 2);
        event_config_.put<bool>("agingAllowed", false);
        event_config_.put<bool>("provideEventStatusChangeNotification", false);

        debounce_algorithm_ = StringToPropertyTree(R"..({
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
    }

    virtual void SetUp()
    {
        SetUpConfig();

        ev = std::make_shared<event::DemEvent>(event_config_, debounce_algorithm_);

        event::DemDtc::Ptr dtc = std::make_shared<event::DemDtc>(g_dtcConfig);

        ev->RegisterDtc(dtc);
        dtc->SetEvent(ev);

        debounce_manager_ = ev->GetDebounceManager();
    }
};

class CBDTFWithDoubledThresholds : public CounterBasedDebounceTestFixture
{
    virtual void SetUp()
    {
        SetUpConfig();

        debounce_algorithm_.put<int>("counterFailedThreshold", 255);
        debounce_algorithm_.put<int>("counterPassedThreshold", -256);

        ev = std::make_shared<event::DemEvent>(event_config_, debounce_algorithm_);

        event::DemDtc::Ptr dtc = std::make_shared<event::DemDtc>(g_dtcConfig);

        ev->RegisterDtc(dtc);
        dtc->SetEvent(ev);

        debounce_manager_ = ev->GetDebounceManager();
    }
};

class CBDTFWithHalvedThresholds : public CounterBasedDebounceTestFixture
{
    virtual void SetUp()
    {
        SetUpConfig();

        debounce_algorithm_.put<int>("counterFailedThreshold", 63);
        debounce_algorithm_.put<int>("counterPassedThreshold", -64);

        ev = std::make_shared<event::DemEvent>(event_config_, debounce_algorithm_);

        event::DemDtc::Ptr dtc = std::make_shared<event::DemDtc>(g_dtcConfig);

        ev->RegisterDtc(dtc);
        dtc->SetEvent(ev);

        debounce_manager_ = ev->GetDebounceManager();
    }
};

TEST_F(CounterBasedDebounceTestFixture, SimpleCounterTest)
{
    EXPECT_EQ(0, debounce_manager_->GetFaultDetectionCounter());

    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrepassed);

    EXPECT_EQ(-3, debounce_manager_->GetFaultDetectionCounter());

    /* Reset on operation cycle status change */
    debounce_manager_->ResetOnOperationCycleChange();

    EXPECT_EQ(0, debounce_manager_->GetFaultDetectionCounter());

    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrefailed);

    EXPECT_EQ(23, debounce_manager_->GetFaultDetectionCounter());
}

TEST_F(CounterBasedDebounceTestFixture, CounterPassedThresholdReached)
{
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    EXPECT_EQ(0x50, ev->GetDtc()->GetStatus().Get());
    EXPECT_EQ(0x40, ev->GetStatus().Get());

    /* force fault detection counter to reach counterPassedThreshold */
    for (int idx = 0; idx < 43; idx++) {
        debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrepassed);
    }

    /* expect event is called and status is changed */
    EXPECT_EQ(0x00, ev->GetDtc()->GetStatus().Get());
    EXPECT_EQ(0x00, ev->GetStatus().Get());

    EXPECT_EQ(-128, debounce_manager_->GetFaultDetectionCounter());

    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrepassed);

    EXPECT_EQ(-128, debounce_manager_->GetFaultDetectionCounter());
}

TEST_F(CounterBasedDebounceTestFixture, CounterFailedThresholdReached)
{
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    EXPECT_EQ(0x50, ev->GetDtc()->GetStatus().Get());
    EXPECT_EQ(0x40, ev->GetStatus().Get());

    /* force fault detection counter to reach counterFailedThreshold */
    for (int idx = 0; idx < 43; idx++) {
        debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrefailed);
    }

    /* expect event is called and status is changed */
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

    EXPECT_EQ(127, debounce_manager_->GetFaultDetectionCounter());

    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrefailed);

    EXPECT_EQ(127, debounce_manager_->GetFaultDetectionCounter());
}

TEST_F(CounterBasedDebounceTestFixture, JumpUp)
{
    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrepassed);

    EXPECT_EQ(-3, debounce_manager_->GetFaultDetectionCounter());

    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrefailed);

    /* Expect jump modification */
    EXPECT_EQ(23, debounce_manager_->GetFaultDetectionCounter());
}

TEST_F(CounterBasedDebounceTestFixture, JumpDown)
{
    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrefailed);

    EXPECT_EQ(23, debounce_manager_->GetFaultDetectionCounter());

    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrepassed);

    /* Expect jump modification */
    EXPECT_EQ(20, debounce_manager_->GetFaultDetectionCounter());

    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrepassed);

    EXPECT_EQ(17, debounce_manager_->GetFaultDetectionCounter());
}

TEST_F(CBDTFWithDoubledThresholds, shouldCorrectlyMapToFDCWhenPrefailed)
{
    int8_t actual = 0;
    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrefailed);

    actual = debounce_manager_->GetFaultDetectionCounter();

    // Because (dc * 127) / threshold = (23 * 127) / 255 = 11 (in cpp arithm.)
    EXPECT_EQ(11, actual);
}

TEST_F(CBDTFWithDoubledThresholds, shouldCorrectlyMapToFDCWhenFailed)
{
    int8_t actual = 0;
    debounce_manager_->IndicateReportedStatus(MonitorActionType::kFailed);

    actual = debounce_manager_->GetFaultDetectionCounter();

    // Because (dc * 127) / threshold = (255 * 127) / 255 = 127 (in cpp arithm.)
    EXPECT_EQ(127, actual);
}

TEST_F(CBDTFWithDoubledThresholds, shouldCorrectlyMapToFDCWhenPrepassed)
{
    int8_t actual = 0;
    for (int i = 0; i < 5; i++) {
        debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrepassed);
    }
    // dc should be -3 * 5 = -15

    actual = debounce_manager_->GetFaultDetectionCounter();

    // Because (dc * (-128)) / threshold = ((-15) * (-128)) / 255 = -7 (in cpp arithm.)
    EXPECT_EQ(-7, actual);
}

TEST_F(CBDTFWithDoubledThresholds, shouldCorrectlyMapToFDCWhenPassed)
{
    int8_t actual = 0;
    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPassed);

    actual = debounce_manager_->GetFaultDetectionCounter();

    // Because (dc * (-128)) / threshold = (255 * (-128)) / 255 = -128 (in cpp arithm.)
    EXPECT_EQ(-128, actual);
}

TEST_F(CBDTFWithHalvedThresholds, shouldCorrectlyMapToFDCWhenPrefailed)
{
    int8_t actual = 0;
    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrefailed);

    actual = debounce_manager_->GetFaultDetectionCounter();

    // Because (dc * 127 / threshold = (23 * 127) / 255 = 11 (in cpp arithm.)
    EXPECT_EQ(46, actual);
}

TEST_F(CBDTFWithHalvedThresholds, shouldCorrectlyMapToFDCWhenFailed)
{
    int8_t actual = 0;
    debounce_manager_->IndicateReportedStatus(MonitorActionType::kFailed);

    actual = debounce_manager_->GetFaultDetectionCounter();

    // Because (dc * 127) / threshold = (255 * 127) / 255 = 127 (in cpp arithm.)
    EXPECT_EQ(127, actual);
}

TEST_F(CBDTFWithHalvedThresholds, shouldCorrectlyMapToFDCWhenPrepassed)
{
    int8_t actual = 0;
    for (int i = 0; i < 5; i++) {
        debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrepassed);
    }
    // dc should be -3 * 5 = -15

    actual = debounce_manager_->GetFaultDetectionCounter();

    // Because (dc * (-64)) / threshold = ((-15)) * (-128)) / -64 = -30 (in cpp arithm.)
    EXPECT_EQ(-30, actual);
}

TEST_F(CBDTFWithHalvedThresholds, shouldCorrectlyMapToFDCWhenPassed)
{
    int8_t actual = 0;
    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPassed);

    actual = debounce_manager_->GetFaultDetectionCounter();

    // Because (dc * (-64)) / threshold = ((-128)) * (-64)) / -64 = -128 (in cpp arithm.)
    EXPECT_EQ(-128, actual);
}

} /* namespace dem */
} /* namespace diag */
} /* namespace ara */
