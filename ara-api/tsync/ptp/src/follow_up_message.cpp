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

#include "ara/tsync/ptp/follow_up_message.h"
#include "ara/tsync/ptp/utils.h"
#include <chrono>
#include <cstdint>

namespace ara
{
namespace tsync
{
namespace ptp
{
FollowUpMessage::FollowUpMessage(const float syncInterval, const bool messageCompliance, const std::uint64_t sourceMac)
    : Message(sourceMac)
{
    SetMessageType(MessageType::kFollowUp);
    SetMessageLength(Message::kBiggestPtpPayload);
    SetClockIdentity(reinterpret_cast<const std::uint8_t*>(&sourceMac));
    SetFlags(0, 8);  // Octet 0 is 0 for FOLLOW_UP Message, Octet 1 is 8 for all messages
    SetControlField(
        2);  // Control is 2 for FOLLOW_UP Message - See Table 11-7 — Value of control field in IEEE802.1AS-2011
    // Correction Field is the difference between the Synchronized time at SYNC Egress and Precise Origin Timestamp
    // This difference is 0 in a PTP Master and hence the field typically carries only the residence time in switches
    CorrectionField correctionField;
    correctionField.tNs_ = std::chrono::nanoseconds(0);
    SetCorrectionField(correctionField);
    SetLogMessageInterval(syncInterval);
    SetSourcePortNumber(1);  // See Chapter 8.5.2.3 Port number in IEEE 802.1AS-2011
    // TODO: AUTOSAR Format extensions
    if (messageCompliance == true)  // Implies IEEE 802.1AS Message format
    {
        /// IEEE Messages support only one Time Domain
        SetDomainNumber(0);
        IeeeTlv followUpIeeeTlv;
        std::array<std::uint8_t, 12> lastGMPhaseChange = {0};
        followUpIeeeTlv.tlvType = TLVType::kOrganizationExtension;
        followUpIeeeTlv.lengthField = 28;
        followUpIeeeTlv.organizationId = 32962;  // 0x0080c2 - See 5.3.1 Header format in AUTOSAR_PRS_TimeSyncProtocol
        followUpIeeeTlv.organizationSubType = 1;
        followUpIeeeTlv.cumulativeScaledRateOffset = 0;
        followUpIeeeTlv.gmTimeBaseIndicator = 0;
        followUpIeeeTlv.lastGMPhaseChange = lastGMPhaseChange;
        followUpIeeeTlv.scaledLastGmFreqChange = 0;
        SetTLV(followUpIeeeTlv);
    }
}

void FollowUpMessage::SetPreciseOriginTimestamp(const std::chrono::nanoseconds& preciseOriginTimestamp)
{
    // Precise timestamp is a Positive integer - See 6.3.3.4 Timestamp in IEEE 802.1AS-2011
    timespec ts = DurationToTimeSpec(preciseOriginTimestamp);
    std::uint64_t sec = static_cast<std::uint64_t>(ts.tv_sec);
    std::uint32_t nsec = static_cast<std::uint32_t>(ts.tv_nsec);
    MemcpyHostToNetwork(data_.begin() + ethernetHeaderOffset_ + 34, &sec, 6);
    MemcpyHostToNetwork(data_.begin() + ethernetHeaderOffset_ + 40, &nsec, 4);
}

void FollowUpMessage::SetTLV(const IeeeTlv& messageTlv)
{
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 44, &messageTlv.tlvType, 2);
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 46, &messageTlv.lengthField, 2);
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 48, &messageTlv.organizationId, 3);
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 51, &messageTlv.organizationSubType, 3);
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 54, &messageTlv.cumulativeScaledRateOffset, 4);
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 58, &messageTlv.gmTimeBaseIndicator, 2);
    std::memcpy(data_.data() + ethernetHeaderOffset_ + 60, &messageTlv.lastGMPhaseChange, 12);
    std::memcpy(data_.data() + ethernetHeaderOffset_ + 72, &messageTlv.scaledLastGmFreqChange, 4);
}

std::chrono::nanoseconds FollowUpMessage::GetPreciseOriginTimestamp() const noexcept
{
    timespec ts{};
    MemcpyNetworkToHost(&ts.tv_sec, data_.begin() + ethernetHeaderOffset_ + 34, 6);
    MemcpyNetworkToHost(&ts.tv_nsec, data_.begin() + ethernetHeaderOffset_ + 40, 4);
    std::chrono::nanoseconds retVal = TimespecToDuration(ts);
    return retVal;
}

IeeeTlv FollowUpMessage::GetTLV() const noexcept
{
    IeeeTlv messageTlv;
    MemcpyNetworkToHost(&messageTlv.tlvType, data_.data() + ethernetHeaderOffset_ + 44, 2);
    MemcpyNetworkToHost(&messageTlv.lengthField, data_.data() + ethernetHeaderOffset_ + 46, 2);
    MemcpyNetworkToHost(&messageTlv.organizationId, data_.data() + ethernetHeaderOffset_ + 48, 3);
    MemcpyNetworkToHost(&messageTlv.organizationSubType, data_.data() + ethernetHeaderOffset_ + 51, 3);
    MemcpyNetworkToHost(&messageTlv.cumulativeScaledRateOffset, data_.data() + ethernetHeaderOffset_ + 54, 4);
    MemcpyNetworkToHost(&messageTlv.gmTimeBaseIndicator, data_.data() + ethernetHeaderOffset_ + 58, 2);
    std::memcpy(&messageTlv.lastGMPhaseChange, data_.data() + ethernetHeaderOffset_ + 60, 12);
    std::memcpy(&messageTlv.scaledLastGmFreqChange, data_.data() + ethernetHeaderOffset_ + 72, 4);
    return messageTlv;
}

} /* namespace ptp */
} /* namespace tsync */
} /* namespace ara */
