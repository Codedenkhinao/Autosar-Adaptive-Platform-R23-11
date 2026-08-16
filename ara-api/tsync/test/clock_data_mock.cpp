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

#include "clock_data_mock.h"
#include "ara/tsync/internal/time_base_type.h"
#include "ara/core/instance_specifier.h"
#include <functional>

namespace ara
{
namespace tsync
{
namespace internal
{
namespace
{
std::function<bool(ara::core::InstanceSpecifier)> configureReadWriteCallback;
std::function<bool(ara::core::InstanceSpecifier)> configureReadOnlyCallback;
std::function<std::uint8_t(void)> getUpdateCounterCallback;
std::function<SynchronizationStatus(void)> getSyncStatusFlagCallback;
std::function<std::int64_t(void)> getLatestClockUpdateCallback;
std::function<std::int64_t(void)> getLatestClockValueCallback;
std::function<void(const std::int64_t updateTimePoint, const std::int64_t clockValue)> setLatestClockValueCallback;
std::function<void(const std::uint8_t updateCounter)> setUpdateCounterCallback;
std::function<void(const SynchronizationStatus& syncStatusFlag)> setSyncStatusFlagCallback;
std::function<void(void)> lockCallback;
std::function<void(void)> unlockCallback;
}  // namespace

ClockDataMock::ClockDataMock()
{
    configureReadWriteCallback = [this](ara::core::InstanceSpecifier instanceSpecifier) {
        return this->ConfigureReadWrite(instanceSpecifier);
    };
    configureReadOnlyCallback
        = [this](ara::core::InstanceSpecifier instanceSpecifier) { return this->ConfigureReadOnly(instanceSpecifier); };
    getUpdateCounterCallback = [this](void) { return this->GetUpdateCounter(); };
    getSyncStatusFlagCallback = [this](void) { return this->GetSyncStatusFlag(); };
    getLatestClockUpdateCallback = [this](void) { return this->GetLatestClockUpdate(); };
    getLatestClockValueCallback = [this](void) { return this->GetLatestClockValue(); };
    setLatestClockValueCallback = [this](const std::int64_t updateTimePoint, const std::int64_t clockValue) {
        return this->SetLatestClockValue(updateTimePoint, clockValue);
    };
    setUpdateCounterCallback = [this](std::uint8_t updateCounter) { return this->SetUpdateCounter(updateCounter); };
    setSyncStatusFlagCallback
        = [this](const SynchronizationStatus& syncStatusFlag) { return this->SetSyncStatusFlag(syncStatusFlag); };
    lockCallback = [this]() { return this->lock(); };
    unlockCallback = [this]() { return this->unlock(); };
}

std::uint8_t ClockDataImpl::GetUpdateCounter() const
{
    return getUpdateCounterCallback();
}

SynchronizationStatus ClockDataImpl::GetSyncStatusFlag() const
{
    return getSyncStatusFlagCallback();
}

std::int64_t ClockDataImpl::GetLatestClockUpdate() const
{
    return getLatestClockUpdateCallback();
}

std::int64_t ClockDataImpl::GetLatestClockValue() const
{
    return getLatestClockValueCallback();
}

void ClockDataImpl::SetLatestClockValue(const std::int64_t updateTimePoint, const std::int64_t clockValue)
{
    return setLatestClockValueCallback(updateTimePoint, clockValue);
}

void ClockDataImpl::SetUpdateCounter(const std::uint8_t updateCounter)
{
    return setUpdateCounterCallback(updateCounter);
}

void ClockDataImpl::SetSyncStatusFlag(const SynchronizationStatus& syncStatusFlag)
{
    return setSyncStatusFlagCallback(syncStatusFlag);
}

void ClockDataImpl::lock()
{
    return lockCallback();
}

void ClockDataImpl::unlock()
{
    return unlockCallback();
}

template <>
bool ClockDataImpl::Configure<std::true_type>(const ara::core::InstanceSpecifier& instanceSpecifier)
{
    return configureReadWriteCallback(instanceSpecifier);
}

template <>
bool ClockDataImpl::Configure<std::false_type>(const ara::core::InstanceSpecifier& instanceSpecifier)
{
    return configureReadOnlyCallback(instanceSpecifier);
}

ClockDataImpl::ClockDataImpl() = default;
ClockDataImpl::~ClockDataImpl() = default;

}  // namespace internal
} /* namespace tsync */
} /* namespace ara */
