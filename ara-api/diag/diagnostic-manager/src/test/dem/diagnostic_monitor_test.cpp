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

#include "ara/diag/impl_type_initmonitorreasontype.h"
using ara::diag::InitMonitorReasonType;
#include "dem/events/dem_event.h"
#include "dem/events/diagnostic_monitor.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

class DiagnosticMonitorStub : public DiagnosticMonitor
{
public:
    DiagnosticMonitorStub()
        : DiagnosticMonitor()
    { }

    void InitMonitor(InitMonitorReasonType reason) override
    {
        (void)reason;
    }

    void StartFindProxy() override
    { }

    ara::core::Optional<std::reference_wrapper<MonitorAction>> GetMonitorActionEvent() override
    {
        return ara::core::nullopt;
    }

    bool IsReady() override
    {
        return isReady;
    }

    void TriggerNotify()
    {
        DiagnosticMonitor::Notify(isReady);
    }

    bool isReady = false;
};

struct DiagnosticMonitorTest : ara::diag::internal::test::DiagBaseTest
{
    DiagnosticMonitorTest()
    { }

    DiagnosticMonitorStub monitorStub_;
};

TEST_F(DiagnosticMonitorTest, InitialCallbackReceived)
{
    bool callbackCalled = false;
    monitorStub_.OnServiceAvailabilityChanged([&](bool /*serviceAvailable*/) { callbackCalled = true; });

    ASSERT_TRUE(callbackCalled);
}

TEST_F(DiagnosticMonitorTest, InitialCallbackReceivedWithProxyStatus)
{
    bool proxyStatus;

    monitorStub_.OnServiceAvailabilityChanged([&](bool proxyAvailable) { proxyStatus = proxyAvailable; });

    ASSERT_FALSE(proxyStatus);
}

TEST_F(DiagnosticMonitorTest, CallbackReceivedOnStatusChange)
{
    bool proxyStatus;
    monitorStub_.OnServiceAvailabilityChanged([&](bool proxyAvailable) { proxyStatus = proxyAvailable; });
    EXPECT_EQ(proxyStatus, false);
    monitorStub_.isReady = true;

    monitorStub_.TriggerNotify();

    ASSERT_TRUE(proxyStatus);
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
