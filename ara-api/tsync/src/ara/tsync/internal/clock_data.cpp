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

#include "ara/tsync/internal/clock_data.h"
#include "ara/tsync/synchronized_time_base_status.h"
#include "ara/tsync/internal/raw_clock_data.h"
#include "ara/tsync/internal/raw_clock.h"
#include "ara/tsync/internal/specifier_mapping.h"
#include "ara/core/instance_specifier.h"

namespace ara
{
namespace tsync
{
namespace internal
{

thread_local std::atomic_uchar ClockDataImpl::counter_{0};

ClockDataImpl::ClockDataImpl()
    : rawClock_{std::make_unique<RawClock>()}
    , rawClockData_{std::make_unique<RawClockData>()}
{ }

ClockDataImpl::~ClockDataImpl() = default;

ClockData::ClockData(ClockData&& cd) noexcept
{
    std::unique_lock<std::mutex> cdLock(cd.lock_);
    rawClock_ = std::move(cd.rawClock_);
    rawClockData_ = std::move(cd.rawClockData_);
}

ClockData& ClockData::operator=(ClockData&& cd) & noexcept
{
    std::unique_lock<std::mutex> lock(lock_, std::defer_lock);
    std::unique_lock<std::mutex> cdLock(cd.lock_, std::defer_lock);
    std::lock(lock, cdLock);
    rawClock_ = std::move(cd.rawClock_);
    rawClockData_ = std::move(cd.rawClockData_);
    return *this;
}

std::uint8_t ClockDataImpl::GetUpdateCounter() const
{
    return rawClockData_->GetUpdateCounter();
}

SynchronizationStatus ClockDataImpl::GetSyncStatusFlag() const
{
    return static_cast<SynchronizationStatus>(rawClockData_->GetSyncStatusFlag());
}

std::int64_t ClockDataImpl::GetLatestClockUpdate() const
{
    return rawClockData_->GetLatestClockUpdate();
}

std::int64_t ClockDataImpl::GetLatestClockValue() const
{
    return rawClockData_->GetLatestClockValue();
}

void ClockDataImpl::SetLatestClockValue(std::int64_t updateTimePoint, std::int64_t clockValue)
{
    dataPending_ = true;
    return rawClockData_->SetLatestClockValue(updateTimePoint, clockValue);
}

void ClockDataImpl::SetUpdateCounter(std::uint8_t updateCounter)
{
    dataPending_ = true;
    rawClockData_->SetUpdateCounter(updateCounter);
}

void ClockDataImpl::SetSyncStatusFlag(const SynchronizationStatus& statusFlag)
{
    dataPending_ = true;
    rawClockData_->SetSyncStatusFlag(static_cast<std::uint32_t>(statusFlag));
}

void ClockDataImpl::lock()
{
    if (0 == counter_) {
        lock_.lock();
        // prevent writing local modified buffer to shared resource.
        dataPending_ = false;
        // changes to the internal buffer are lost
        *rawClockData_ = rawClock_->ReadData();
    }
    ++counter_;
}

void ClockDataImpl::unlock()
{
    --counter_;
    if (0 == counter_) {
        if (dataPending_) {
            rawClock_->WriteData(*rawClockData_);
            dataPending_ = false;
        }
        lock_.unlock();
    } else if (0 < counter_) {
        return;
    } else {
        // someone called unlock() manually without locking
        counter_ = 0;
    }
}

template <>
bool ClockDataImpl::Configure<std::true_type>(const ara::core::InstanceSpecifier& instanceSpecifier)
{
    SpecifierMapping mapping;
    ara::core::String location = mapping.GetLocation(instanceSpecifier);
    return rawClock_->ConfigureReadWrite(location);
}

template <>
bool ClockDataImpl::Configure<std::false_type>(const ara::core::InstanceSpecifier& instanceSpecifier)
{
    SpecifierMapping mapping;
    ara::core::String location = mapping.GetLocation(instanceSpecifier);
    return rawClock_->ConfigureReadOnly(location);
}

}  // namespace internal
}  // namespace tsync
}  // namespace ara
