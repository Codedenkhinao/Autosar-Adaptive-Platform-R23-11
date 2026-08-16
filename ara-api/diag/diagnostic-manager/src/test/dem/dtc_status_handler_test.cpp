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

#include "events/dtc_status_handler.h"
#include "dem/types/dtc_status.h"

#include "ara/diag/impl_type_monitoractiontype.h"

#include "gtest/gtest.h"
#include "diag_base_test.h"

using ara::diag::dem::types::DTCStatus;
using ara::diag::dem::types::DTCStatusBit;
using ara::diag::MonitorActionType;

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

struct DTCStatusHandlerTestFixture : ara::diag::internal::test::DiagBaseTest
{
    DTCStatusHandlerTestFixture()
        : dtcStatusHandler_([](const types::DTCStatus dtcStatus) {
            (void)dtcStatus;
            return;
        })
    { }

    DTCStatusHandler dtcStatusHandler_;
};

TEST_F(DTCStatusHandlerTestFixture, GetStatus)
{
    // arrange
    DTCStatus expected;

    // act
    DTCStatus actual = dtcStatusHandler_.GetStatus();

    // assert
    ASSERT_EQ(actual.Get(), expected.Get());
}

TEST_F(DTCStatusHandlerTestFixture, SetStatusToPassedThresholdReached)
{
    // arrange
    DTCStatus initial;
    DTCStatus expected;
    expected.Reset(DTCStatusBit::kTestFailed);
    expected.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);

    // act
    dtcStatusHandler_.SetStatus(MonitorActionType::kPassed, true);

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(DTCStatusHandlerTestFixture, SetStatusToPassedThresholdNotReached)
{
    // arrange
    DTCStatus initial;
    DTCStatus expected;
    expected.Reset(DTCStatusBit::kTestFailed);
    expected.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);

    // act
    dtcStatusHandler_.SetStatus(MonitorActionType::kPassed, false);

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(DTCStatusHandlerTestFixture, SetStatusToFailedThresholdReached)
{
    // arrange
    DTCStatus initial;
    DTCStatus expected;
    expected.Set(DTCStatusBit::kTestFailed);
    expected.Set(DTCStatusBit::kTestFailedThisOperationCycle);
    expected.Set(DTCStatusBit::kPendingDTC);
    expected.Set(DTCStatusBit::kConfirmedDTC);
    expected.Set(DTCStatusBit::kTestFailedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);

    // act
    dtcStatusHandler_.SetStatus(MonitorActionType::kFailed, true);

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(DTCStatusHandlerTestFixture, SetStatusToFailedThresholdNotReached)
{
    // arrange
    DTCStatus initial;
    DTCStatus expected;
    expected.Set(DTCStatusBit::kTestFailed);
    expected.Set(DTCStatusBit::kTestFailedThisOperationCycle);
    expected.Set(DTCStatusBit::kPendingDTC);
    expected.Set(DTCStatusBit::kTestFailedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);

    // act
    dtcStatusHandler_.SetStatus(MonitorActionType::kFailed, false);

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(DTCStatusHandlerTestFixture, ResetThresholdReached)
{
    // arrange
    DTCStatus initial;
    DTCStatus expected;
    expected.Reset(DTCStatusBit::kTestFailed);
    expected.Set(DTCStatusBit::kTestFailedThisOperationCycle);
    expected.Set(DTCStatusBit::kPendingDTC);
    expected.Set(DTCStatusBit::kConfirmedDTC);
    expected.Set(DTCStatusBit::kTestFailedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);
    // We want to first set at least the TestFailed status bit, then see whether ONLY kTestFailed was reset
    dtcStatusHandler_.SetStatus(MonitorActionType::kFailed, true);

    // act
    dtcStatusHandler_.Reset();

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(DTCStatusHandlerTestFixture, ResetThresholdNotReached)
{
    // arrange
    DTCStatus initial;
    DTCStatus expected;
    expected.Reset(DTCStatusBit::kTestFailed);
    expected.Set(DTCStatusBit::kTestFailedThisOperationCycle);
    expected.Set(DTCStatusBit::kPendingDTC);
    expected.Set(DTCStatusBit::kTestFailedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);
    // We want to first set at least the TestFailed status bit, then see whether ONLY kTestFailed was reset
    dtcStatusHandler_.SetStatus(MonitorActionType::kFailed, false);

    // act
    dtcStatusHandler_.Reset();

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(DTCStatusHandlerTestFixture, ClearThresholdReached)
{
    // arrange
    DTCStatus expected;
    // We want to first set some status bits, then see whether Clear() worked
    dtcStatusHandler_.SetStatus(MonitorActionType::kFailed, true);

    // act
    dtcStatusHandler_.Clear();

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
}

TEST_F(DTCStatusHandlerTestFixture, ClearThresholdNotReached)
{
    // arrange
    DTCStatus expected;
    // We want to first set some status bits, then see whether Clear() worked
    dtcStatusHandler_.SetStatus(MonitorActionType::kFailed, false);

    // act
    dtcStatusHandler_.Clear();

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
}

TEST_F(DTCStatusHandlerTestFixture, OpCycleStartedStatusChangeThresholdReached)
{
    // arrange
    DTCStatus initial;
    DTCStatus expected;
    expected.Reset(DTCStatusBit::kTestFailed);
    expected.Reset(DTCStatusBit::kTestFailedThisOperationCycle);
    expected.Set(DTCStatusBit::kPendingDTC);
    expected.Set(DTCStatusBit::kConfirmedDTC);
    expected.Set(DTCStatusBit::kTestFailedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    expected.Set(DTCStatusBit::kTestNotCompletedThisOperationCycle);
    // We want to first set as much bits as possible
    dtcStatusHandler_.SetStatus(MonitorActionType::kFailed, true);

    // act
    dtcStatusHandler_.OpCycleStartedStatusChange();

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(DTCStatusHandlerTestFixture, OpCycleStartedStatusChangeThresholdNotReached)
{
    // arrange
    DTCStatus initial;
    DTCStatus expected;
    expected.Reset(DTCStatusBit::kTestFailed);
    expected.Reset(DTCStatusBit::kTestFailedThisOperationCycle);
    expected.Set(DTCStatusBit::kPendingDTC);
    expected.Set(DTCStatusBit::kTestFailedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    expected.Set(DTCStatusBit::kTestNotCompletedThisOperationCycle);
    // We want to first set as much bits as possible
    dtcStatusHandler_.SetStatus(MonitorActionType::kFailed, false);

    // act
    dtcStatusHandler_.OpCycleStartedStatusChange();

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(DTCStatusHandlerTestFixture, OpCycleStoppedStatusChange)
{
    // arrange
    DTCStatus expected;

    // act
    dtcStatusHandler_.OpCycleStoppedStatusChange();

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
}

TEST_F(DTCStatusHandlerTestFixture, ProcessEndOfOperationCycleThresholdReached)
{
    // arrange
    DTCStatus initial;
    DTCStatus expected;
    expected.Set(DTCStatusBit::kTestFailed);
    expected.Set(DTCStatusBit::kTestFailedThisOperationCycle);
    expected.Reset(DTCStatusBit::kPendingDTC);
    expected.Reset(DTCStatusBit::kConfirmedDTC);
    expected.Set(DTCStatusBit::kTestFailedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);
    // We want to first set as much bits as possible
    dtcStatusHandler_.SetStatus(MonitorActionType::kFailed, true);

    // act
    dtcStatusHandler_.ProcessEndOfOperationCycle(true);

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

TEST_F(DTCStatusHandlerTestFixture, ProcessEndOfOperationCycleThresholdNotReached)
{
    // arrange
    DTCStatus initial;
    DTCStatus expected;
    expected.Set(DTCStatusBit::kTestFailed);
    expected.Set(DTCStatusBit::kTestFailedThisOperationCycle);
    expected.Reset(DTCStatusBit::kPendingDTC);
    expected.Set(DTCStatusBit::kTestFailedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
    expected.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);
    dtcStatusHandler_.SetStatus(MonitorActionType::kFailed, false);

    // act
    dtcStatusHandler_.ProcessEndOfOperationCycle(false);

    // assert
    DTCStatus actual = dtcStatusHandler_.GetStatus();
    ASSERT_EQ(actual.Get(), expected.Get());
    // some change should have been made
    ASSERT_NE(actual.Get(), initial.Get());
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
