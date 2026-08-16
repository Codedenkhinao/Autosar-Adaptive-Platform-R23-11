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

#ifndef ARA_TSYNC_PTP_CLOCK_H
#define ARA_TSYNC_PTP_CLOCK_H

#include "ara/tsync/synchronized_time_base_provider.h"
#include "ara/tsync/synchronized_time_base_consumer.h"
#include "ara/tsync/timestamp.h"
#include "ara/core/instance_specifier.h"
#include <chrono>
#include <memory>
#include <cstdint>

namespace ara
{
namespace tsync
{

class SynchronizedTimeBaseProvider;
class SynchronizedTimeBaseConsumer;

namespace ptp
{

enum class PtpClockType : std::uint8_t
{
    kPtpMaster = 0x0,  // The TB is not synchronized until startup (inital state)
    kPtpSlave = 0x1,  // The TB was not synchronized within a certain time frame.
};

class Clock
{
public:
    Clock(const PtpClockType clockType, const ara::core::InstanceSpecifier& instanceSpecifier);
    ~Clock();

    /// The clock that is used as the Time Sync Master
    std::unique_ptr<ara::tsync::SynchronizedTimeBaseConsumer> SynchronizedMasterClock;

    /// The clock that is used as the Time Sync Slave
    std::unique_ptr<ara::tsync::SynchronizedTimeBaseProvider> SynchronizedSlaveClock;

    /// The clock that the device driver uses for Ingress/Egress timestamps
    using PhcClock = std::chrono::system_clock;

    /// @brief Converts the SYNC Egress timestamps to the corresponding Synchronized Time Base value (Global Time
    /// Master's clock)
    ///
    /// @param
    /// @returns The SYNC Egress timestamp scaled to the Synchronized Time Base's clock
    std::chrono::nanoseconds SyncEgressToSynchronizedMasterTime(const std::chrono::nanoseconds& syncEgressTimestamp);

    /// @brief Converts the SYNC Ingress timestamps to the corresponding Synchronized Time Base value (Slave's clock)
    ///
    /// @param
    /// @returns The SYNC Ingress timestamp scaled to the Synchronized Time Base's clock
    std::chrono::nanoseconds SyncIngressToSynchronizedSlaveTime(const std::chrono::nanoseconds& syncIngressTimestamp);

    /// @brief Adds the PTP offset to the Master's clock and sets its time to the new value, via the ARA::TSYNC
    /// SetTime() interface
    ///
    /// @param ptpOffset The PTP offset that should be added to the Time Master's clock
    void SetSynchronizedSlaveTime(const std::chrono::nanoseconds& ptpOffset);
};

}  // namespace ptp
}  // namespace tsync
}  // namespace ara

#endif  // ARA_TSYNC_PTP_CLOCK_H
