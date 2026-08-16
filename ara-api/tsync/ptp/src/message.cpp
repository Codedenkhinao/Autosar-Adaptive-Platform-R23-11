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

#include "ara/tsync/ptp/message.h"
#include "ara/tsync/ptp/utils.h"
#include <cstring>
#include <cmath>  // To calculate LogMessageInterval

namespace ara
{
namespace tsync
{
namespace ptp
{
Message::Message(const std::uint64_t sourceMac)
    : data_{}
    , ethernetHeaderOffset_(kEthernetHeaderLength)
{
    /// @uptrace{PRS_TS_00028}
    /// @uptrace{PRS_TS_00181}
    SetDestinationMac();
    SetSourceMac(reinterpret_cast<const std::uint8_t*>(&sourceMac));
    SetEtherType();
    SetTransportSpecific();
    SetVersionPTP();
}

Message::Message(std::array<std::uint8_t, kBiggestPtpPayload + kEthernetHeaderLength> data)
    : data_(data)
    , ethernetHeaderOffset_(kEthernetHeaderLength)
{ }

void Message::SetDestinationMac()
{
    std::uint64_t destinationMac{kPtpDestinationAddress};
    MemcpyHostToNetwork(data_.data(), &destinationMac, 6);
}

void Message::SetSourceMac(const std::uint8_t* sourceMac)
{
    MemcpyHostToNetwork(data_.data() + 6, sourceMac, 6);
}

void Message::SetEtherType()
{
    std::uint16_t etherType{kEtherType};
    MemcpyHostToNetwork(data_.data() + 12, &etherType, 2);
}

void Message::SetTransportSpecific()
{
    data_[ethernetHeaderOffset_ + 0] = kPtpTransportSpecific;
}

void Message::SetMessageType(MessageType messageType)
{
    data_[ethernetHeaderOffset_ + 0] &= 0xF0;
    data_[ethernetHeaderOffset_ + 0] |= static_cast<std::underlying_type<MessageType>::type>(messageType);
}

void Message::SetVersionPTP()
{
    data_[ethernetHeaderOffset_ + 1] = kPtpVersion;
}

void Message::SetMessageLength(std::uint16_t messageLength)
{
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 2, &messageLength, 2);
}

void Message::SetDomainNumber(std::uint8_t domainNumber)
{
    data_[ethernetHeaderOffset_ + 4] = domainNumber;
}

void Message::SetFlags(std::uint8_t octet0, std::uint8_t octet1)
{
    data_[ethernetHeaderOffset_ + 6] = octet0;
    data_[ethernetHeaderOffset_ + 7] = octet1;
}

void Message::SetCorrectionField(CorrectionField correctionField)
{
    std::int64_t tNs = correctionField.tNs_.count();
    tNs = tNs << 16;  // Scale the correction field value - See Chapter 11.4.2.4 correctionField (Integer64) in IEEE
                      // 802.1AS-2011
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 8, &tNs, 8);
}

void Message::SetClockIdentity(const std::uint8_t* clockIdentity)
{
    std::uint16_t eui_64_octet_3_4
        = 0xFFFE;  // IEEE EUI-64 format - See Chapter 8.5.2.2 clockIdentity in IEEE 802.1AS-2011
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 20, (clockIdentity + 3), 3);
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 23, &eui_64_octet_3_4, 2);
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 25, clockIdentity, 3);
}

void Message::SetSourcePortNumber(std::uint16_t sourcePortNumber)
{
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 28, &sourcePortNumber, 2);
}

void Message::SetSequenceNumber(std::uint16_t sequenceNumber)
{
    MemcpyHostToNetwork(data_.data() + ethernetHeaderOffset_ + 30, &sequenceNumber, 2);
}

void Message::SetControlField(std::uint8_t controlField)
{
    data_[ethernetHeaderOffset_ + 32] = controlField;
}

void Message::SetLogMessageInterval(float messageInterval)
{
    data_[ethernetHeaderOffset_ + 33] = static_cast<int8_t>(std::log2(messageInterval));
}

std::uint8_t Message::GetTransportSpecific() const noexcept
{
    return ((data_[ethernetHeaderOffset_ + 0] >> 4) & 0xF);
}

MessageType Message::GetMessageType() const noexcept
{
    return static_cast<MessageType>(data_[ethernetHeaderOffset_ + 0] & 0xF);
}

std::uint8_t Message::GetVersionPTP() const noexcept
{
    return (data_[ethernetHeaderOffset_ + 1] & 0xF);
}

std::uint16_t Message::GetMessageLength() const noexcept
{
    std::uint16_t retVal{0};
    MemcpyNetworkToHost(&retVal, data_.begin() + ethernetHeaderOffset_ + 2, 2);
    return retVal;
}

std::uint8_t Message::GetDomainNumber() const noexcept
{
    return data_[ethernetHeaderOffset_ + 4];
}

std::vector<std::uint8_t> Message::GetFlags() const noexcept
{
    std::vector<std::uint8_t> rxFlags;
    std::uint8_t octet0 = data_[ethernetHeaderOffset_ + 6];
    std::uint8_t octet1 = data_[ethernetHeaderOffset_ + 7];
    rxFlags.push_back(octet0);
    rxFlags.push_back(octet1);
    return rxFlags;
}

CorrectionField Message::GetCorrectionField() const noexcept
{
    CorrectionField retVal;
    std::int64_t ns{0};
    MemcpyNetworkToHost(&ns, data_.data() + ethernetHeaderOffset_ + 8, 8);
    ns = ns >> 16;  // See Chapter 11.4.2.4 correctionField (Integer64) in IEEE 802.1AS-2011
    retVal.tNs_ = std::chrono::nanoseconds(ns);
    return retVal;
}

std::uint64_t Message::GetClockIdentity() const noexcept
{
    std::uint64_t retVal{0};
    MemcpyNetworkToHost(&retVal, data_.data() + ethernetHeaderOffset_ + 20, 8);
    return retVal;
}

std::uint16_t Message::GetSourcePortNumber() const noexcept
{
    std::uint16_t retVal{0};
    MemcpyNetworkToHost(&retVal, data_.data() + ethernetHeaderOffset_ + 28, 2);
    return retVal;
}

std::uint16_t Message::GetSequenceNumber() const noexcept
{
    std::uint16_t retVal{0};
    MemcpyNetworkToHost(&retVal, data_.data() + ethernetHeaderOffset_ + 30, 2);
    return retVal;
}

std::uint8_t Message::GetControlField() const noexcept
{
    return data_[ethernetHeaderOffset_ + 32];
}

float Message::GetLogMessageInterval() const noexcept
{
    return std::exp2(static_cast<int16_t>(static_cast<int8_t>(data_[ethernetHeaderOffset_ + 33])));
}

std::uint8_t* Message::Data()
{
    return data_.data();
}

}  // namespace ptp
}  // namespace tsync
}  // namespace ara
