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

#ifndef ARA_TSYNC_PTP_MESSAGE_H
#define ARA_TSYNC_PTP_MESSAGE_H

#include "ara/tsync/ptp/correction_field.h"
#include "ara/tsync/ptp/message_type.h"
#include <array>
#include <vector>

namespace ara
{
namespace tsync
{
namespace ptp
{
/// @brief The Parent class for PTP Messages
///
/// @uptrace{PRS_TS_00061}
class Message
{
public:
    static constexpr std::uint8_t kEthernetHeaderLength = 14;
    static constexpr std::uint8_t kPtpHeaderLength = 44;
    static constexpr std::uint8_t kBiggestPtpPayload = 76;
    static constexpr std::uint16_t kEtherType = 0x88F7;
    static constexpr std::uint64_t kPtpDestinationAddress = 0x0180C200000E;
    static constexpr std::uint8_t kPtpTransportSpecific = 0x10;  // 10.5.2.2.1 transportSpecific in IEEE 802.1AS-2011
    static constexpr std::uint8_t kPtpVersion = 0x02;  // 10.5.2.2.3 versionPTP in IEEE 802.1AS-2011

    /// @brief The default Message constructor
    Message() = default;

    /// @brief This constructor is used for constructing PTP messages to be sent by the PTP Master
    Message(const std::uint64_t sourceMac);

    /// @brief This constructor is used for storing the PTP messages received by the PTP Slave
    ///
    /// @param data The array that should store the received PTP message
    Message(std::array<std::uint8_t, kBiggestPtpPayload + kEthernetHeaderLength> data);

    /// @brief The default Message destructor
    ~Message() = default;

    /// @brief Sets the destination mac address for the Ethernet frame
    void SetDestinationMac();

    /// @brief  Sets the source mac address for the Ethernet frame
    ///
    /// @param clockIdentity Specifies the source mac address in IEEE EUI-64 format
    void SetSourceMac(const std::uint8_t* sourceMac);

    /// @brief Sets the L2 Frame EtherType for the SYNC and FOLLOW_UP headers
    void SetEtherType();

    /// @brief Sets the transportSpecific message field value for the SYNC and FOLLOW_UP headers
    void SetTransportSpecific();

    /// @brief Sets the messageType for the SYNC and FOLLOW_UP headers
    ///
    /// @param message_type Indicates if the PTP Message is SYNC, Follow_Up, PDelay_Req, PDelay_Resp or
    /// PDelay_Resp_Follow_Up
    void SetMessageType(MessageType messageType);

    /// @brief Sets the PTP version to version "2"
    void SetVersionPTP();

    /// @brief Sets the length of the SYNC and FOLLOW_UP messages
    ///
    /// @param messageLength Indicates the length of the message in bytes
    void SetMessageLength(std::uint16_t messageLength);

    /// @brief Sets the Time Domain number
    ///
    /// @param domainNumber Indicates the time domain number starting from 0
    void SetDomainNumber(std::uint8_t domainNumber);

    /// @brief Sets the flags that specify if the message is a Two Step PTP message or not
    ///
    /// @param octet0 twoStep flag - See Chapter 11.4.2.3 Flags (Octet2) in IEEE 802.1AS-2011
    /// @param octet1 ptpTimeScale flag - See Chapter 10.5.2.2.6 Flags (Octet2) in IEEE 802.1AS-2011
    void SetFlags(std::uint8_t octet0, std::uint8_t octet1);

    /// @brief Sets the correction value that indicates the difference between preciseOriginTimestamp
    /// and the local clock's value when the SYNC Message is sent
    ///
    /// @param correction_field The correction value in fractional nanoseconds
    void SetCorrectionField(CorrectionField correctionField);

    /// @brief Sets the IEEE 802 MAC address of the source in "Canonical" order(IEEE EUI-64 format)
    /// See Chapter 8.5.2.2 clockIdentity in IEEE 802.1AS-2011
    ///
    /// @param clockIdentity Specifies the source mac address in IEEE EUI-64 format
    void SetClockIdentity(const std::uint8_t* clockIdentity);

    /// @brief Sets the port number of the time-aware end station
    /// See Chapter 8.5.2.3 Port number in IEEE 802.1AS-2011
    ///
    /// @param sourcePortNumber The port number of the egress port on which
    /// the message is sent
    void SetSourcePortNumber(std::uint16_t sourcePortNumber);

    /// @brief Sets the sequence number of the SYNC and Follow_Up messages
    ///
    /// @param sequenceNumber The message sequence number
    void SetSequenceNumber(std::uint16_t sequenceNumber);

    /// @brief Sets the value of the control field that indicates the type of PTP message
    /// (exists for backward compatibility with PTP verison 1)
    ///
    /// @param controlField The control value according to Table 11-7 in Chapter 11.4.2.7
    /// control (UInteger8) in IEEE 802.1AS-2011
    void SetControlField(std::uint8_t controlField);

    /// @brief Sets the Log of the mean intervals between successive SYNC
    /// and successive Follow_Up messages in seconds
    /// See Chapter 11.4.2.8 logMessageInterval (Integer8) in IEEE 802.1AS-2011
    ///
    /// @param messageInterval The message interval in seconds
    void SetLogMessageInterval(float messageInterval);

    /// @brief Gets the transportSpecific message field value for the SYNC and FOLLOW_UP headers
    ///
    /// @returns The transportSpecific value in the received PTP message
    std::uint8_t GetTransportSpecific() const noexcept;

    /// @brief Gets the messageType for the SYNC and FOLLOW_UP headers
    ///
    /// @returns The message_type of the received PTP message
    MessageType GetMessageType() const noexcept;

    /// @brief Gets the PTP version to version "2"
    ///
    /// @returns The version of the received PTP message
    std::uint8_t GetVersionPTP() const noexcept;

    /// @brief Gets the length of the SYNC and FOLLOW_UP messages
    ///
    /// @returns The length of the received PTP message
    std::uint16_t GetMessageLength() const noexcept;

    /// @brief Gets the number of the Time Domain from the received PTP message
    ///
    /// @returns Domain number
    std::uint8_t GetDomainNumber() const noexcept;

    /// @brief Gets the flags from the received PTP message that specify if the
    /// message is a Two Step PTP message or not
    /// See Chapter 11.4.2.3 Flags (Octet2) and Chapter 10.5.2.2.6 Flags (Octet2) in IEEE 802.1AS-2011
    ///
    /// @returns The twoStep and ptpTimeScale flags
    std::vector<uint8_t> GetFlags() const noexcept;

    /// @brief Gets the correction value that indicates the difference between preciseOriginTimestamp
    /// and the sender's local clock
    ///
    /// @returns The correction_field value from the received PTP message
    CorrectionField GetCorrectionField() const noexcept;

    /// @brief Gets the clock identity from the received PTP message
    /// See Chapter 8.5.2.2 clockIdentity in IEEE 802.1AS-2011
    ///
    /// @returns The clockIdentity in IEEE EUI-48 format
    std::uint64_t GetClockIdentity() const noexcept;

    /// @brief Gets the port number from the received PTP message
    /// See Chapter 8.5.2.3 Port number in IEEE 802.1AS-2011
    ///
    /// @returns The port number of the time-aware end station
    std::uint16_t GetSourcePortNumber() const noexcept;

    /// @brief Gets the sequence number of the received SYNC or Follow_Up PTP message
    ///
    /// @returns The sequence number of the current message
    std::uint16_t GetSequenceNumber() const noexcept;

    /// @brief Gets the control field value of the received PTP message
    /// See Chapter 11.4.2.7 control (UInteger8) in IEEE 802.1AS-2011
    ///
    /// @returns The control field value from the received message
    std::uint8_t GetControlField() const noexcept;

    /// @brief Gets the interval value from the received PTP message
    /// The value is sent in log, so the function computes the exponential
    /// of the received value and gives the message interval in seconds
    /// See Chapter 11.4.2.8 logMessageInterval (Integer8) in IEEE 802.1AS-2011
    ///
    /// @returns The message interval in fractional seconds
    float GetLogMessageInterval() const noexcept;

    /// @brief Returns uint8 array that stores the serialized PTP message
    ///
    /// @returns The uint8 array that stores the serialized PTP message
    std::uint8_t* Data();

protected:
    /// @brief The array that stores the serialized PTP message that is transmitted or received
    std::array<std::uint8_t, kBiggestPtpPayload + kEthernetHeaderLength> data_;

    /// @brief Specifies the offset for the Ethernet Data Link layer header
    std::uint8_t ethernetHeaderOffset_;
};

}  // namespace ptp
}  // namespace tsync
}  // namespace ara

#endif  // ARA_TSYNC_PTP_MESSAGE_H
