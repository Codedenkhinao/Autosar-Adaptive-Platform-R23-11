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

#include "ara/tsync/ptp/clock.h"
#include "ara/tsync/synchronized_time_base_provider.h"
#include "ara/tsync/synchronized_time_base_consumer.h"
#include "ara/tsync/timestamp.h"
#include "ara/core/instance_specifier.h"
#include <chrono>
#include <memory>

namespace ara
{
namespace tsync
{
namespace ptp
{
Clock::Clock(const PtpClockType clockType, const ara::core::InstanceSpecifier& instanceSpecifier)
{
    if (clockType == PtpClockType::kPtpMaster)
        SynchronizedMasterClock = std::make_unique<ara::tsync::SynchronizedTimeBaseConsumer>(instanceSpecifier);
    else if (clockType == PtpClockType::kPtpSlave)
        SynchronizedSlaveClock = std::make_unique<ara::tsync::SynchronizedTimeBaseProvider>(instanceSpecifier);
}

Clock::~Clock() = default;

std::chrono::nanoseconds Clock::SyncEgressToSynchronizedMasterTime(const std::chrono::nanoseconds& syncEgressTimestamp)
{
    // Store the difference between the Synchronized clock and the PHC clock used by the device driver
    std::chrono::time_point<PhcClock> phcNow = PhcClock::now();
    ara::tsync::Timestamp synchronizedMasterTimeNow = SynchronizedMasterClock->GetCurrentTime();

    // SYNC Egress timestamps are usually based on PHC (System clock), so scale them to the corresponding
    // Synchronized clock
    return (syncEgressTimestamp
        - std::chrono::duration_cast<std::chrono::nanoseconds>(
            phcNow.time_since_epoch() - synchronizedMasterTimeNow.time_since_epoch()));
}

std::chrono::nanoseconds Clock::SyncIngressToSynchronizedSlaveTime(const std::chrono::nanoseconds& syncIngressTimestamp)
{
    // Store the difference between PTP Master's Synchronized Slave clock and the PHC clock used by the device driver
    std::chrono::time_point<PhcClock> phcNow = PhcClock::now();
    ara::tsync::Timestamp synchronizedSlaveTimeNow = SynchronizedSlaveClock->GetCurrentTime();

    // SYNC Egress timestamps are usually based on PHC (System clock), so scale them to the corresponding
    // Synchronized clock
    return (syncIngressTimestamp
        - std::chrono::duration_cast<std::chrono::nanoseconds>(
            phcNow.time_since_epoch() - synchronizedSlaveTimeNow.time_since_epoch()));
}

void Clock::SetSynchronizedSlaveTime(const std::chrono::nanoseconds& ptpOffset)
{
    SynchronizedSlaveClock->SetTime(ara::tsync::Timestamp(SynchronizedSlaveClock->GetCurrentTime() + ptpOffset));
}

} /* namespace ptp */
} /* namespace tsync */
} /* namespace ara */
