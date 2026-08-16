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

#ifndef ARA_TSYNC_PTP_H
#define ARA_TSYNC_PTP_H

#include "ara/tsync/ptp/ptp_config.h"
#include "ara/tsync/ptp/message.h"
#include "ara/tsync/ptp/message_type.h"
#include "ara/tsync/ptp/raw_socket.h"
#include "ara/tsync/ptp/sync_message.h"
#include "ara/tsync/ptp/follow_up_message.h"
#include "ara/tsync/ptp/clock.h"
#include "ara/log/logger.h"
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <chrono>
#include <cstring>
#include <memory>
#include <cstdint>

namespace ara
{
namespace tsync
{
namespace ptp
{
/// @brief This class abstracts the PTP Messages and Raw Sockets by providing interfaces
/// for reading/writing serialized PTP Messages to Raw Sockets
class PTP
{
public:
    /// @brief PTP Constructor
    PTP() = default;

    /// @brief PTP Constructor that sets up a Raw socket interface for transmission or reception, creates PTP
    /// SYNC/FOLLOW_UP messages and configures the device driver to timestamp SYNC Egress/Ingress
    ///
    /// @param config struct containing the PTP configuration
    PTP(const struct PtpConfiguration& config);

    /// @brief PTP destructor
    ~PTP() = default;

    /// @brief Calculates the Slave clock's offset w.r.t the received Global Time
    /// The function also calculates the difference between the Local PTP Synchronized clock and Global time by storing
    /// the Slave's Sync Ingress before the SYNC event to facilitate measurement of the
    ///
    /// @returns The Local clock's offset to Global Time in nanoseconds
    const std::chrono::nanoseconds& GetPtpClockOffset();

    /// @brief
    ///
    void PtpBusSetGlobalTime(const std::chrono::nanoseconds& ptpOffset);

    /// @brief Reads the PTP SYNC message from the raw socket and stores the message (into syncMsg) along with the
    /// SYNC Ingress for later use
    void ReadPtpSyncMessage();

    /// @brief Reads the PTP FOLLOW_UP message from the raw socket and stores the message (into followUpMsg)
    void ReadPtpFollowUpMessage();

    /// @brief Writes the PTP SYNC message to the raw socket and stores the Master's Time at SYNC Egress along with
    /// the SYNC Egress received from the device driver via the rawSock object
    void WritePtpSyncMessage();

    /// @brief Sets the Precise Origin Timestamp and Correction Field of the FOLLOW_UP message and writes it to the raw
    /// socket via the raw_sock object
    void WritePtpFollowUpMessage();

protected:
    struct PtpConfiguration ptpConfig_;  // Provides PTP configuration parameters
    std::unique_ptr<SyncMessage>
        syncMsg_;  // SyncMessage object providing se/de-serialization functions for SYNC messages
    std::unique_ptr<FollowUpMessage>
        followUpMsg_;  // FollowUpMessage object providing se/de-serialization functions for FOLLOW_UP messages
    std::unique_ptr<RawSocket>
        rawSock_;  // RawSocket object providing interfaces for transmission/reception of the PTP messages
    std::unique_ptr<Clock> clock_;  // Clock object providing time conversion functions for scaling egress/ingress
                                    // timestamps to Synchronized time
    std::uint16_t syncMsgSequenceNumber_;  // Sequence number of the the PTP SYNC Message
    std::chrono::nanoseconds syncMsgEgressTimestamp_;  // PTP Master SYNC Egress Timestamp
    std::chrono::nanoseconds syncMsgIngressTimestamp_;  // PTP Slave SYNC Ingress Timestamp
    std::chrono::nanoseconds slaveClockOffset_;  // PTP Slave clock's offset from the PTP Master's Global Time
    std::chrono::nanoseconds receivedPtpGlobalTime_;  // The global time value in the received PTP message
    ara::log::Logger& ptpLogger_{ara::log::CreateLogger("PTP", "Context for TSYNC_PTP", ara::log::LogLevel::kVerbose)};
};

} /* namespace ptp */
} /* namespace tsync */
} /* namespace ara */

#endif  // ARA_TSYNC_PTP_H
