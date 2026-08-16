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

#ifndef ARA_TSYNC_INTERNAL_CLOCK_DATA_MOCK_H_
#define ARA_TSYNC_INTERNAL_CLOCK_DATA_MOCK_H_

#include "gmock/gmock.h"

#include "ara/tsync/internal/clock_data.h"
#include "ara/core/instance_specifier.h"
#include "ara/tsync/internal/time_base_type.h"
#include "ara/core/vector.h"
#include "ara/core/string.h"
#include "test_clock.h"

namespace ara
{
namespace tsync
{
namespace internal
{

struct RawClockData
{ };
struct RawClock
{ };

struct ClockDataMock
{
    MOCK_METHOD(bool, ConfigureReadWrite, (ara::core::InstanceSpecifier instanceSpecifier), ());
    MOCK_METHOD(bool, ConfigureReadOnly, (ara::core::InstanceSpecifier instanceSpecifier), ());
    MOCK_METHOD(std::uint8_t, GetUpdateCounter, (), (const));
    MOCK_METHOD(SynchronizationStatus, GetSyncStatusFlag, (), (const));
    MOCK_METHOD(std::int64_t, GetLatestClockUpdate, (), (const));
    MOCK_METHOD(std::int64_t, GetLatestClockValue, (), (const));
    MOCK_METHOD(void, SetLatestClockValue, (const std::int64_t updateTimePoint, const std::int64_t clockValue), ());
    MOCK_METHOD(void, SetUpdateCounter, (const std::uint8_t updateCounter), ());
    MOCK_METHOD(void, SetSyncStatusFlag, (const SynchronizationStatus& statusFlag), ());
    MOCK_METHOD(void, lock, (), ());
    MOCK_METHOD(void, unlock, (), ());

    ClockDataMock();
};
}  // namespace internal
}  // namespace tsync
}  // namespace ara

#endif  // ARA_TSYNC_INTERNAL_CLOCK_DATA_MOCK_H_
