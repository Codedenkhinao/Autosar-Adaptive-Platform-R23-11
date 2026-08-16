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

#include "dem/types/debouncing_state.h"

#include "gtest/gtest.h"

#include "ara/diag/impl_type_monitoractiontype.h"
using ara::diag::MonitorActionType;

namespace ara
{
namespace diag
{
namespace dem
{

TEST(DebouncingStateTest, FdcIsZero)
{
    int8_t fdc = 0;
    DebouncingState aDebouncingState(fdc, false);
    DebouncingState anotherDebouncingState(fdc, true);
    uint8_t expected = 0;

    uint8_t anActual = aDebouncingState.Get();
    uint8_t anotherActual = anotherDebouncingState.Get();

    ASSERT_EQ(anActual, expected);
    ASSERT_EQ(anotherActual, expected);
}

TEST(DebouncingStateTest, FdcIsZeroAndPrefailedReported)
{
    int8_t fdc = 0;
    DebouncingState aDebouncingState(fdc, false, MonitorActionType::kPrefailed);
    DebouncingState anotherDebouncingState(fdc, true, MonitorActionType::kPrefailed);
    uint8_t expected = 1;

    uint8_t anActual = aDebouncingState.Get();
    uint8_t anotherActual = anotherDebouncingState.Get();

    ASSERT_EQ(anActual, expected);
    ASSERT_EQ(anotherActual, expected);
}

TEST(DebouncingStateTest, FdcIsZeroAndPrepassedReported)
{
    int8_t fdc = 0;
    DebouncingState aDebouncingState(fdc, false, MonitorActionType::kPrepassed);
    DebouncingState anotherDebouncingState(fdc, true, MonitorActionType::kPrepassed);
    uint8_t expected = 4;

    uint8_t anActual = aDebouncingState.Get();
    uint8_t anotherActual = anotherDebouncingState.Get();

    ASSERT_EQ(anActual, expected);
    ASSERT_EQ(anotherActual, expected);
}

TEST(DebouncingStateTest, FdcMeansFailed)
{
    int8_t fdc = 127;
    DebouncingState aDebouncingState(fdc, false);
    DebouncingState anotherDebouncingState(fdc, true);
    uint8_t expected = 2;

    uint8_t anActual = aDebouncingState.Get();
    uint8_t anotherActual = anotherDebouncingState.Get();

    ASSERT_EQ(anActual, expected);
    ASSERT_EQ(anotherActual, expected);
}

TEST(DebouncingStateTest, FdcMeansPassed)
{
    int8_t fdc = -128;
    DebouncingState aDebouncingState(fdc, false);
    DebouncingState anotherDebouncingState(fdc, true);
    uint8_t anExpected = 8;
    uint8_t anotherExpected = 24;

    uint8_t anActual = aDebouncingState.Get();
    uint8_t anotherActual = anotherDebouncingState.Get();

    ASSERT_EQ(anActual, anExpected);
    ASSERT_EQ(anotherActual, anotherExpected);
}

TEST(DebouncingStateTest, FdcMeansPrefailed)
{
    int8_t fdc = 64;
    DebouncingState aDebouncingState(fdc, false);
    DebouncingState anotherDebouncingState(fdc, true);
    uint8_t expected = 1;

    uint8_t anActual = aDebouncingState.Get();
    uint8_t anotherActual = anotherDebouncingState.Get();

    ASSERT_EQ(anActual, expected);
    ASSERT_EQ(anotherActual, expected);
}

TEST(DebouncingStateTest, FdcMeansPrepassed)
{
    int8_t fdc = -64;
    DebouncingState aDebouncingState(fdc, false);
    DebouncingState anotherDebouncingState(fdc, true);
    uint8_t expected = 4;

    uint8_t anActual = aDebouncingState.Get();
    uint8_t anotherActual = anotherDebouncingState.Get();

    ASSERT_EQ(anActual, expected);
    ASSERT_EQ(anotherActual, expected);
}

}  // namespace dem
}  // namespace diag
}  // namespace ara
