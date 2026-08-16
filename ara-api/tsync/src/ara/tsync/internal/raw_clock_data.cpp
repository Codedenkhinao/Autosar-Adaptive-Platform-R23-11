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

#include "ara/tsync/internal/raw_clock_data.h"

namespace ara
{
namespace tsync
{
namespace internal
{

RawClockData::RawClockData()
    : latestClockUpdate_{0}
    , latestClockValue_{0}
    , updateCounter_{0}
    , syncStatusFlag_{0}
{ }

std::int64_t RawClockData::GetLatestClockUpdate() const
{
    return latestClockUpdate_;
}

std::int64_t RawClockData::GetLatestClockValue() const
{
    return latestClockValue_;
}

std::uint8_t RawClockData::GetUpdateCounter() const
{
    return updateCounter_;
}

std::uint32_t RawClockData::GetSyncStatusFlag() const
{
    return syncStatusFlag_;
}

void RawClockData::SetLatestClockValue(std::int64_t updateTimePoint, std::int64_t clockValue)
{
    latestClockUpdate_ = updateTimePoint;
    latestClockValue_ = clockValue;
}

void RawClockData::SetUpdateCounter(std::uint8_t updateCounter)
{
    updateCounter_ = updateCounter;
}

void RawClockData::SetSyncStatusFlag(const std::uint32_t& statusFlag)
{
    syncStatusFlag_ = statusFlag;
}

}  // namespace internal
}  // namespace tsync
}  // namespace ara
