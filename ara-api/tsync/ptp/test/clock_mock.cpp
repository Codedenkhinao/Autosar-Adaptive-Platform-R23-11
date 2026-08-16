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

#include "clock_mock.h"
#include "ara/tsync/ptp/clock.h"
#include "ara/core/string.h"
#include <chrono>
#include <functional>

namespace ara
{
namespace tsync
{
namespace ptp
{
std::function<std::chrono::nanoseconds(const std::chrono::nanoseconds& syncEgressTimestamp)>
    SyncEgressToSynchronizedMasterTimeCallback;
std::function<std::chrono::nanoseconds(const std::chrono::nanoseconds& syncIngressTimestamp)>
    SyncIngressToSynchronizedSlaveTimeCallback;
std::function<void(const std::chrono::nanoseconds& ptpOffset)> SetSynchronizedSlaveTimeCallback;

ClockMock::ClockMock()
{
    SyncEgressToSynchronizedMasterTimeCallback = [this](const std::chrono::nanoseconds& syncEgressTimestamp) {
        return this->SyncEgressToSynchronizedMasterTime(syncEgressTimestamp);
    };
    SyncIngressToSynchronizedSlaveTimeCallback = [this](const std::chrono::nanoseconds& syncIngressTimestamp) {
        return this->SyncIngressToSynchronizedSlaveTime(syncIngressTimestamp);
    };
    SetSynchronizedSlaveTimeCallback
        = [this](const std::chrono::nanoseconds& ptpOffset) { return this->SetSynchronizedSlaveTime(ptpOffset); };
}

std::chrono::nanoseconds Clock::SyncEgressToSynchronizedMasterTime(const std::chrono::nanoseconds& syncEgressTimestamp)
{
    return SyncEgressToSynchronizedMasterTimeCallback(syncEgressTimestamp);
}

std::chrono::nanoseconds Clock::SyncIngressToSynchronizedSlaveTime(const std::chrono::nanoseconds& syncIngressTimestamp)
{
    return SyncIngressToSynchronizedSlaveTimeCallback(syncIngressTimestamp);
}

void Clock::SetSynchronizedSlaveTime(const std::chrono::nanoseconds& ptpOffset)
{
    SetSynchronizedSlaveTime(ptpOffset);
}

Clock::Clock(PtpClockType, const ara::core::InstanceSpecifier&)
{ }

Clock::~Clock() = default;

}  // namespace ptp
}  // namespace tsync
}  // namespace ara
