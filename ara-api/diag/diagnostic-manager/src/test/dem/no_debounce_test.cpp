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

#include "events/no_debounce.h"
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
    "dtcMemMapPath": ""
  }
})..");
const auto g_noDebounceConfig = StringToPropertyTree(R"..({
  "id": 0,
  "type": 2
})..");

struct NoDebounceTestFixture : ara::diag::internal::test::DiagBaseTest
{
    event::DebounceManager::Ptr debounce_manager_;
    boost::property_tree::ptree event_config_;
    event::DemEvent::Ptr ev_;

    virtual void SetUp()
    {
        event_config_.put<int>("cmwDiagEventSvcInstId", 100);
        event_config_.put<int>("cmwDiagEventNotifcnSvcInstId", 200);
        event_config_.put<int>("agingCycleCounterThreshold", 7);
        event_config_.put<int>("fccThreshold", 2);
        event_config_.put<bool>("agingAllowed", false);
        event_config_.put<bool>("provideEventStatusChangeNotification", false);

        ev_ = std::make_shared<event::DemEvent>(event_config_, g_noDebounceConfig);

        event::DemDtc::Ptr dtc = std::make_shared<event::DemDtc>(g_dtcConfig);

        ev_->RegisterDtc(dtc);
        dtc->SetEvent(ev_);

        debounce_manager_ = ev_->GetDebounceManager();
    }
};

TEST_F(NoDebounceTestFixture, shouldHandlePrepassedCorrectly)
{
    int8_t actual = 0;

    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrepassed);

    actual = debounce_manager_->GetFaultDetectionCounter();
    EXPECT_EQ(-128, actual);
}

TEST_F(NoDebounceTestFixture, shouldHandlePassedCorrectly)
{
    int8_t actual = 0;

    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPassed);

    actual = debounce_manager_->GetFaultDetectionCounter();
    EXPECT_EQ(-128, actual);
}

TEST_F(NoDebounceTestFixture, shouldHandlePrefailedCorrectly)
{
    int8_t actual = 0;

    debounce_manager_->IndicateReportedStatus(MonitorActionType::kPrefailed);

    actual = debounce_manager_->GetFaultDetectionCounter();
    EXPECT_EQ(127, actual);
}

TEST_F(NoDebounceTestFixture, shouldHandleFailedCorrectly)
{
    int8_t actual = 0;

    debounce_manager_->IndicateReportedStatus(MonitorActionType::kFailed);

    actual = debounce_manager_->GetFaultDetectionCounter();
    EXPECT_EQ(127, actual);
}

TEST_F(NoDebounceTestFixture, shouldResetDebounceStatus)
{
    int8_t actual = 0;
    debounce_manager_->IndicateReportedStatus(MonitorActionType::kFailed);
    EXPECT_EQ(127, debounce_manager_->GetFaultDetectionCounter());

    debounce_manager_->ResetDebounceStatus();

    actual = debounce_manager_->GetFaultDetectionCounter();
    EXPECT_EQ(0, actual);
}

TEST_F(NoDebounceTestFixture, shouldResetOnOperationCycleChange)
{
    int8_t actual = 0;
    debounce_manager_->IndicateReportedStatus(MonitorActionType::kFailed);
    EXPECT_EQ(127, debounce_manager_->GetFaultDetectionCounter());

    debounce_manager_->ResetOnOperationCycleChange();

    actual = debounce_manager_->GetFaultDetectionCounter();
    EXPECT_EQ(0, actual);
}

} /* namespace dem */
} /* namespace diag */
} /* namespace ara */
