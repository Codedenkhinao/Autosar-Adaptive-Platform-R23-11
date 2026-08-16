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

#include "dem/events/event_status_handler.h"
#include "dem/types/event_status.h"

#include "ara/diag/impl_type_monitoractiontype.h"

#include "diag_base_test.h"
#include "gtest/gtest.h"

using ara::diag::dem::types::EventStatus;
using ara::diag::dem::types::EventStatusBit;
using ara::diag::MonitorActionType;

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

// arrange
struct EventStatusHandlerTestFixture : ara::diag::internal::test::DiagBaseTest
{
    EventStatusHandlerTestFixture()
        : eventStatusHandler_([](const types::EventStatus eventStatus) {
            (void)eventStatus;
            return;
        })
    { }

    EventStatusHandler eventStatusHandler_;
};

TEST_F(EventStatusHandlerTestFixture, GetStatus)
{
    // arrange
    EventStatus expected;

    // act
    EventStatus actual = eventStatusHandler_.GetStatus();

    // assert
    ASSERT_EQ(actual.Get(), expected.Get());
}

TEST_F(EventStatusHandlerTestFixture, SetStatusToPassed)
{
    // arrange
    EventStatus initial;
    EventStatus expected;
    expected.Reset(EventStatusBit::kTestFailed);
    expected.Reset(EventStatusBit::kTestFailedThisOperationCycle);
    expected.Reset(EventStatusBit::kTestNotCompletedThisOperationCycle);

    // act
    eventStatusHandler_.SetStatus(MonitorActionType::kPassed);

    // assert
    EventStatus actual = eventStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(EventStatusHandlerTestFixture, SetStatusToFailed)
{
    // arrange
    EventStatus initial;
    EventStatus expected;
    expected.Set(EventStatusBit::kTestFailed);
    expected.Set(EventStatusBit::kTestFailedThisOperationCycle);
    expected.Reset(EventStatusBit::kTestNotCompletedThisOperationCycle);

    // act
    eventStatusHandler_.SetStatus(MonitorActionType::kFailed);

    // assert
    EventStatus actual = eventStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(EventStatusHandlerTestFixture, Reset)
{
    // arrange
    EventStatus initial;
    EventStatus expected;
    expected.Reset(EventStatusBit::kTestFailed);
    expected.Set(EventStatusBit::kTestFailedThisOperationCycle);
    expected.Reset(EventStatusBit::kTestNotCompletedThisOperationCycle);
    // We want to first set at least the TestFailed status bit, then see whether ONLY kTestFailed was reset
    eventStatusHandler_.SetStatus(MonitorActionType::kFailed);

    // act
    eventStatusHandler_.Reset();

    // assert
    EventStatus actual = eventStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(EventStatusHandlerTestFixture, Clear)
{
    // arrange
    EventStatus expected;
    // We want to first set some status bits, then see whether Clear() worked
    eventStatusHandler_.SetStatus(MonitorActionType::kFailed);

    // act
    eventStatusHandler_.Clear();

    // assert
    EventStatus actual = eventStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
}

TEST_F(EventStatusHandlerTestFixture, OpCycleStartedStatusChange)
{
    // arrange
    EventStatus expected;
    // We want to first set some status bits, then see whether internal status was altered as intended, i.e. cleared.
    eventStatusHandler_.SetStatus(MonitorActionType::kFailed);

    // act
    eventStatusHandler_.OpCycleStartedStatusChange();

    // assert
    EventStatus actual = eventStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
}

TEST_F(EventStatusHandlerTestFixture, OpCycleStoppedStatusChange)
{
    // arrange
    EventStatus initial;
    EventStatus expected;
    expected.Set(EventStatusBit::kTestFailed);
    expected.Set(EventStatusBit::kTestFailedThisOperationCycle);
    expected.Reset(EventStatusBit::kTestNotCompletedThisOperationCycle);
    eventStatusHandler_.SetStatus(MonitorActionType::kFailed);
    EventStatus before = eventStatusHandler_.GetStatus();

    // act
    // Should not do anything to the status
    eventStatusHandler_.OpCycleStoppedStatusChange();

    // assert
    EventStatus actual = eventStatusHandler_.GetStatus();
    ASSERT_EQ(before.Get(), expected.Get());
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
