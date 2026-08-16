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

#ifndef ARA_TSYNC_PTP_RAWSOCKET_H
#define ARA_TSYNC_PTP_RAWSOCKET_H

#include "ara/tsync/ptp/message.h"
#include "ara/core/string.h"
#include <chrono>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <net/if.h>
#include <netdb.h>
#include <cstring>
#include <cstdint>
#include <memory>
#include <array>

namespace ara
{
namespace tsync
{
namespace ptp
{
///@brief Struct containing flags and record indices for reading timestamps provided by the device driver
///
/// Check Linux Timestamping documentation for details
struct SoTimestamp
{
    int txSofTimestampFlags;
    int txCmsgTimestampFlags;
    int txScmTimestampingRecordIndex;
    int rxSofTimestampFlags;
    int rxScmTimestampingRecordIndex;
};

class RawSocket
{
public:
    /// @brief RawSocket Constructor that sets up a Raw socket interface for transmission or reception
    ///
    /// @param interface The interface to bind to
    explicit RawSocket(const ara::core::StringView interface);

    /// @brief RawSocket destructor
    ~RawSocket();

    /// @brief Retrieves the MAC address of the underyling network interface
    ///
    /// @returns The MAC address as a uint64
    std::uint64_t GetMacAddress() const noexcept;

    /// @brief Configures the Tx timestamping flags using setsocketopt() and enables the SIOCGHWTSTAMP ioctl
    /// if the RawSocket object was created with hardwareTimestamping = true
    ///
    /// @param hardwareTimestamping Specifies if HW or SW timestamping should be used
    void ConfigureTxTimestamping(bool hardwareTimestamping);

    /// @brief Configures the Rx timestamping flags using setsocketopt() and adds a device driver HW filter for
    /// receiving PTP packets with a destination MAC of 01:80:C2:00:00:0E
    ///
    /// @param hardwareTimestamping Specifies if HW or SW timestamping should be used
    void ConfigureRxTimestamping(bool hardwareTimestamping);

    /// @brief Checks if the Socket is ready to read the Egress timestamp after sending a message
    ///
    /// @returns True if the socket fd is ready for reading the Egress timestamp message and throws an exception if the
    /// request results in an error
    bool IsEgressTimestampReady();

    /// @brief Reads the message from the socket and returns the control message that contains the Egress/Ingress
    /// timestamps from the device driver
    ///
    /// @param buffer Pointer to the buffer where the received socket message should be stored
    /// @param recvMsgFlags Unix socket's recvmsg flags (if any)
    /// @returns The Egress/Ingress timestamps from the device driver (in nanoseconds)
    std::chrono::nanoseconds ReceiveMessage(std::array<std::uint8_t, 90>& buffer, int recvMsgFlags);

    /// @brief Writes the message to the socket and requests the device driver for Tx timestamps
    ///
    /// @param messagePayload A pointer to the message to be sent
    /// @param flags Unix socket's sendmsg flags
    /// @param messageTimestamping Indicates if a control message header needs to be created to timestamp the message
    void SendMessage(std::uint8_t* messagePayload, int flags, std::uint16_t messageLength, bool messageTimestamping);

private:
    int rawSockFd_;  // File descriptor for the socket
    const ara::core::String networkInterface_;  // Specifies the network interface to bind to
    std::uint64_t macAddress_;  // MAC Address of the network interface
    ifreq ifMac_;  // Ioctl interface request structure
    bool hardwareTimestamp_;  // Flag specifying if hardware timestamp should be used or not
    SoTimestamp soTimestampConfig_;  // Structure specifying the flags to be configured for timestamping the messages
};

}  // namespace ptp
}  // namespace tsync
}  // namespace ara

#endif  // ARA_TSYNC_PTP_RAWSOCKET_H
