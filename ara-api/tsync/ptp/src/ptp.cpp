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

#include "ara/tsync/ptp/ptp.h"
#include "ara/tsync/ptp/ptp_config.h"
#include "ara/tsync/ptp/message.h"
#include "ara/tsync/ptp/message_type.h"
#include "ara/tsync/ptp/sync_message.h"
#include "ara/tsync/ptp/follow_up_message.h"
#include "ara/tsync/ptp/raw_socket.h"
#include "ara/tsync/ptp/clock.h"
#include "ara/tsync/ptp/utils.h"
#include "ara/tsync/synchronized_time_base_status.h"
#include "ara/log/logger.h"
#include "ara/core/instance_specifier.h"
#include <chrono>
#include <memory>
#include <cstdint>
#include <cstring>
#include <array>

namespace ara
{
namespace tsync
{
namespace ptp
{
PTP::PTP(const struct PtpConfiguration& config)
    : ptpConfig_(config)
    , syncMsgSequenceNumber_(0)
    , syncMsgEgressTimestamp_(0)
    , syncMsgIngressTimestamp_(0)
    , slaveClockOffset_(0)
    , receivedPtpGlobalTime_(0)
{
    // Setup a raw socket for PTP messages transmission and reception
    rawSock_ = std::make_unique<RawSocket>(ptpConfig_.networkInterface);

    // If configured as PTP Master, create the SYNC/FOLLOW_UP messages for transmission and enable Tx timestamping flags
    // If configured as PTP Slave, only enable Rx timestamping flags. The SYNC/FOLLOW_UP messages will be created on
    // reception
    if (ptpConfig_.ptpMaster) {
        ptpLogger_.LogInfo() << "ara_tsync_daemon configured to act as PTP Master";
        // Enable Tx Timestamping for the PTP messages
        rawSock_->ConfigureTxTimestamping(ptpConfig_.hardwareTimestamping);

        // Create the SYNC and FOLLOW_UP messages
        /// TODO: Propagation delay measurement using PDELAY_REQ, PDELAY_RESP & PDELAY_RESP_FOLLOW_UP messages
        std::uint64_t sourceMac = rawSock_->GetMacAddress();
        syncMsg_
            = std::make_unique<SyncMessage>(ptpConfig_.globalTimeTxPeriod, ptpConfig_.messageCompliance, sourceMac);
        followUpMsg_
            = std::make_unique<FollowUpMessage>(ptpConfig_.globalTimeTxPeriod, ptpConfig_.messageCompliance, sourceMac);

        // Create a clock object to perform clock conversions such as PHC time to Synchronized time
        clock_ = std::make_unique<Clock>(
            PtpClockType::kPtpMaster, ara::core::InstanceSpecifier(ptpConfig_.instanceSpecifier));

         ptpLogger_.LogInfo() << "ara_tsync_daemon configured to act as PTP Master DONE";
    } else {
        ptpLogger_.LogInfo() << "ara_tsync_daemon configured to act as PTP Slave";
        /// Enable Rx Timestamping for the PTP messages
        rawSock_->ConfigureRxTimestamping(ptpConfig_.hardwareTimestamping);

        // Create a clock object to perform clock conversions such as PHC time to Synchronized time
        clock_ = std::make_unique<Clock>(
            PtpClockType::kPtpSlave, ara::core::InstanceSpecifier(ptpConfig_.instanceSpecifier));
        ptpLogger_.LogInfo() << "ara_tsync_daemon configured to act as PTP Slave DONE";
    }
}

void PTP::PtpBusSetGlobalTime(const std::chrono::nanoseconds& ptpOffset)
{
    clock_->SetSynchronizedSlaveTime(ptpOffset);
}

/// @uptrace{PRS_TS_00140}
const std::chrono::nanoseconds& PTP::GetPtpClockOffset()
{
    // Store the Slave's local clock at SYNC Ingress before calculating the new PTP offset for Precision Measurment
    // The precision measurement calculates the difference between the PTP Master's clock at SYNC Egress and PTP Slave's
    // clock at SYNC Ingress
    // TODO: Global Time Precision Measurement extension
    if (ptpConfig_.precisionMeasurement) {
        std::chrono::nanoseconds slaveClockPrecisionMeasurement
            = clock_->SyncIngressToSynchronizedSlaveTime(syncMsgIngressTimestamp_) + slaveClockOffset_;
        // Output messages for debugging
        ptpLogger_.LogInfo() << "ara_tsync_daemon Precision Measurement: PTP SYNC/FOLLOW_UP Sequence ID: "
                             << followUpMsg_->GetSequenceNumber();
        ptpLogger_.LogInfo() << "ara_tsync_daemon Precision Measurement: Precise Origin Timestamp: "
                             << followUpMsg_->GetPreciseOriginTimestamp().count();
        ptpLogger_.LogInfo() << "ara_tsync_daemon Precision Measurement: Master Clock Sync Egress: "
                             << receivedPtpGlobalTime_.count();
        ptpLogger_.LogInfo() << "ara_tsync_daemon Precision Measurement: Slave Clock Sync Ingress: "
                             << slaveClockPrecisionMeasurement.count();
        ptpLogger_.LogInfo() << "ara_tsync_daemon Precision Measurement: Master-Slave clock difference: "
                             << receivedPtpGlobalTime_.count() - slaveClockPrecisionMeasurement.count();
    }

    // The PTP Offset is Global Time at Master Sync Egress (Precise Origin Timestamp) + Correction Field + Local time at
    // Slave Sync Ingress + propagation delay
    // TODO: Propagation delay measurement using PDELAY_REQ, PDELAY_RESP & PDELAY_RESP_FOLLOW_UP messages
    slaveClockOffset_ = (receivedPtpGlobalTime_ - clock_->SyncIngressToSynchronizedSlaveTime(syncMsgIngressTimestamp_))
        + std::chrono::milliseconds(static_cast<int>(ptpConfig_.globalTimePropagationDelay * 1000));

    return slaveClockOffset_;
}

/// @uptrace{PRS_TS_00023}
void PTP::ReadPtpSyncMessage()
{
    // Read the PTP SYNC message from the socket
    std::array<std::uint8_t, Message::kBiggestPtpPayload + Message::kEthernetHeaderLength> ptpMsgRxBuffer = {0};
    std::chrono::nanoseconds messageIngressTimestamp = rawSock_->ReceiveMessage(ptpMsgRxBuffer, 0);
    std::unique_ptr<Message> receivedMessage = std::make_unique<Message>(ptpMsgRxBuffer);

    if (receivedMessage->GetMessageType() == MessageType::kSync) {
        // Store the SYNC Ingress and sequence number for later use
        syncMsgIngressTimestamp_ = messageIngressTimestamp;
        std::unique_ptr<SyncMessage> receivedSyncMessage(static_cast<SyncMessage*>(receivedMessage.release()));
        syncMsg_ = std::move(receivedSyncMessage);
        syncMsgSequenceNumber_ = syncMsg_->GetSequenceNumber();

        ptpLogger_.LogInfo() << "ReadPtpSyncMessage is kSync";
    }

    ptpLogger_.LogInfo() << "ReadPtpSyncMessage procedure executed";
}

/// @uptrace{PRS_TS_00023}
void PTP::ReadPtpFollowUpMessage()
{
    // Read the PTP FOLLOW_UP message from the socket
    std::array<std::uint8_t, Message::kBiggestPtpPayload + Message::kEthernetHeaderLength> ptpMsgRxBuffer = {0};
    rawSock_->ReceiveMessage(ptpMsgRxBuffer, 0);
    std::unique_ptr<Message> receivedMessage = std::make_unique<Message>(ptpMsgRxBuffer);

    if (receivedMessage->GetMessageType() == MessageType::kFollowUp) {
        std::unique_ptr<FollowUpMessage> receivedFollowUpMsg(static_cast<FollowUpMessage*>(receivedMessage.release()));
        followUpMsg_ = std::move(receivedFollowUpMsg);
        receivedPtpGlobalTime_ = followUpMsg_->GetPreciseOriginTimestamp() + followUpMsg_->GetCorrectionField().tNs_;
    }

    ptpLogger_.LogInfo() << "ReadPtpFollowUpMessage procedure executed";
}

/// @uptrace{PRS_TS_00050}
void PTP::WritePtpSyncMessage()
{
    syncMsg_->SetSequenceNumber(++syncMsgSequenceNumber_);

    // Send the SYNC MESSAGE and read the SYNC Egress from the device driver
    // Enable timestamping for the SYNC Message (last argument)
    rawSock_->SendMessage(syncMsg_->Data(), 0, syncMsg_->GetMessageLength() + Message::kEthernetHeaderLength, true);

    // Read the Tx timestamps sent by the device driver in the error message queue and store the SYNC Egress for later
    // use
    if (rawSock_->IsEgressTimestampReady()) {
        std::array<std::uint8_t, Message::kBiggestPtpPayload + Message::kEthernetHeaderLength> buffer = {0};
        // Read the SYNC Egress from the Message error queue
        syncMsgEgressTimestamp_ = rawSock_->ReceiveMessage(buffer, MSG_ERRQUEUE);
    }

    ptpLogger_.LogInfo() << "PtpSyncMessage written.";
}

/// @uptrace{PRS_TS_00050}
/// @uptrace{PRS_TS_00018}
void PTP::WritePtpFollowUpMessage()
{
    followUpMsg_->SetSequenceNumber(syncMsgSequenceNumber_);
    syncMsgEgressTimestamp_ = clock_->SyncEgressToSynchronizedMasterTime(syncMsgEgressTimestamp_);
    followUpMsg_->SetPreciseOriginTimestamp(syncMsgEgressTimestamp_);

    // Send the FOLLOW_UP MESSAGE with the Precise Origin Timestamp and Correction Field
    // Tx Timestamps are not required for the FOLLOW_UP Message, hence disable it (last argument)
    rawSock_->SendMessage(
        followUpMsg_->Data(), 0, followUpMsg_->GetMessageLength() + Message::kEthernetHeaderLength, false);

    ptpLogger_.LogInfo() << "PtpFollowUpMessage written.";
}

} /* namespace ptp */
} /* namespace tsync */
} /* namespace ara */
