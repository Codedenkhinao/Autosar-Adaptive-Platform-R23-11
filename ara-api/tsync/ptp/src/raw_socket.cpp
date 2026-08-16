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

#include "ara/tsync/ptp/raw_socket.h"
#include "ara/core/string.h"
#include "ara/tsync/ptp/utils.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netpacket/packet.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include <linux/sockios.h>
#include <linux/net_tstamp.h>
#include <linux/errqueue.h>
#include <unistd.h>
#include <chrono>
#include <cstring>
#include <array>

namespace ara
{
namespace tsync
{
namespace ptp
{

RawSocket::RawSocket(const ara::core::StringView interface)
    : rawSockFd_(0)
    , networkInterface_(interface)
    , macAddress_(0)
{
    // Create a RAW Socket for sending RawSocket messages
    struct sockaddr_ll sockAddressll;
    memset(&sockAddressll, 0, sizeof(sockAddressll));
    rawSockFd_ = socket(AF_PACKET, SOCK_RAW, htons(0x88f7));
    if (rawSockFd_ == -1) {
        throw std::runtime_error("[ara_tsync_daemon]: Socket creation failed - " + std::string(strerror(errno)));
    }
    sockAddressll.sll_family = AF_PACKET;
    sockAddressll.sll_ifindex = if_nametoindex(networkInterface_.c_str());
    if (sockAddressll.sll_ifindex == 0) {
        throw std::runtime_error(
            "[ara_tsync_daemon]: Unable to get network interface index - " + std::string(strerror(errno)));
    }
    sockAddressll.sll_pkttype = PACKET_MULTICAST;
    sockAddressll.sll_protocol = htons(0x88f7);
    if (bind(rawSockFd_, reinterpret_cast<struct sockaddr*>(&sockAddressll), sizeof(sockAddressll)) < 0) {
        throw std::runtime_error("[ara_tsync_daemon]: Socket binding failed - " + std::string(strerror(errno)));
    }

    // Store the Source MAC address in the macAddress member for later use
    memset(&ifMac_, 0, sizeof(ifMac_));
    strncpy(ifMac_.ifr_name, networkInterface_.c_str(), IFNAMSIZ - 1);
    if (ioctl(rawSockFd_, SIOCGIFHWADDR, &ifMac_) < 0) {
        throw std::runtime_error(
            "[ara_tsync_daemon]: Unable to get HW address of the network interface - " + std::string(strerror(errno)));
    } else {
        MemcpyNetworkToHost(&macAddress_, &ifMac_.ifr_hwaddr.sa_data, 6);
    }
}

RawSocket::~RawSocket()
{
    if (rawSockFd_ > 0) {
        close(rawSockFd_);
    }
}

std::uint64_t RawSocket::GetMacAddress() const noexcept
{
    return macAddress_;
}

void RawSocket::ConfigureTxTimestamping(bool hardwareTimestamping)
{
    // Software timestamping is used by default
    // Set the appropriate flags required for requesting Tx message timestamps from the device driver
    if (hardwareTimestamping) {
        soTimestampConfig_.txSofTimestampFlags = SOF_TIMESTAMPING_RAW_HARDWARE;
        soTimestampConfig_.txCmsgTimestampFlags = SOF_TIMESTAMPING_TX_HARDWARE;
        soTimestampConfig_.txScmTimestampingRecordIndex = 2;  // Tx HW timestamps are sent in scm_timestamping[2]
        // Enable Hardware Transmit Timestamping in the device driver
        struct hwtstamp_config hwcfg;
        memset(&hwcfg, 0, sizeof(hwcfg));
        ifMac_.ifr_data = reinterpret_cast<char*>(&hwcfg);
        hwcfg.tx_type = HWTSTAMP_TX_ON;
        hwcfg.rx_filter = HWTSTAMP_FILTER_ALL;

        if (ioctl(rawSockFd_, SIOCSHWTSTAMP, &ifMac_) != 0) {
            throw std::runtime_error(
                "[ara_tsync_daemon]: Unable to set HW TX Type and RX Filter for the network interface - "
                + std::string(strerror(errno)));
        }
    } else {
        soTimestampConfig_.txSofTimestampFlags = SOF_TIMESTAMPING_SOFTWARE;
        soTimestampConfig_.txCmsgTimestampFlags = SOF_TIMESTAMPING_TX_SOFTWARE;
        soTimestampConfig_.txScmTimestampingRecordIndex = 0;  // Tx SW timestamps are sent in scm_timestamping[0]
    }
    // SO_TIMESTAMPING enables timestamping messages on the transmission path
    if (setsockopt(rawSockFd_,
            SOL_SOCKET,
            SO_TIMESTAMPING,
            &soTimestampConfig_.txSofTimestampFlags,
            sizeof(soTimestampConfig_.txSofTimestampFlags))
        < 0) {
        throw std::runtime_error(
            "[ara_tsync_daemon]: Unable to set SO_TIMESTAMPING socket option - " + std::string(strerror(errno)));
    }
}

void RawSocket::ConfigureRxTimestamping(bool hardwareTimestamping)
{
    // Software timestamping is used by default
    // Set the appropriate flags required for requesting Tx message timestamps from the device driver
    if (hardwareTimestamping) {
        soTimestampConfig_.rxSofTimestampFlags = SOF_TIMESTAMPING_RX_HARDWARE | SOF_TIMESTAMPING_RAW_HARDWARE;
        soTimestampConfig_.rxScmTimestampingRecordIndex
            = 0;  // Rx HW timestamps, however, are sent in scm_timestamping[0]
    } else {
        soTimestampConfig_.rxSofTimestampFlags = SOF_TIMESTAMPING_RX_SOFTWARE | SOF_TIMESTAMPING_SOFTWARE;
        soTimestampConfig_.rxScmTimestampingRecordIndex = 0;  // Tx SW timestamps are sent in scm_timestamping[0]
    }
    // Add device driver HW filters for 01:80:C2:00:00:0E gPTP destination multicast address
    ifMac_.ifr_flags |= IFF_MULTICAST;
    if (ioctl(rawSockFd_, SIOCSIFFLAGS, &ifMac_) != 0) {
        throw std::runtime_error(
            "[ara_tsync_daemon]: Could not set a 01:80:C2:00:00:0E PTP destination multicast flag for the network "
            "interface - "
            + std::string(strerror(errno)));
    }

    ifMac_.ifr_hwaddr.sa_family = AF_UNSPEC;
    ifMac_.ifr_hwaddr.sa_data[0] = static_cast<char>(0x01);
    ifMac_.ifr_hwaddr.sa_data[1] = static_cast<char>(0x80);
    ifMac_.ifr_hwaddr.sa_data[2] = static_cast<char>(0xc2);
    ifMac_.ifr_hwaddr.sa_data[3] = static_cast<char>(0x00);
    ifMac_.ifr_hwaddr.sa_data[4] = static_cast<char>(0x00);
    ifMac_.ifr_hwaddr.sa_data[5] = static_cast<char>(0x0e);

    if (ioctl(rawSockFd_, SIOCADDMULTI, &ifMac_) != 0) {
        throw std::runtime_error(
            "[ara_tsync_daemon]: Unable to add a link layer multicast filter for the PTP destination multicast address "
            "- "
            + std::string(strerror(errno)));
    }
    // SO_TIMESTAMPNS enables timestamping messages on the transmission path
    if (setsockopt(rawSockFd_,
            SOL_SOCKET,
            SO_TIMESTAMPNS,
            &soTimestampConfig_.rxSofTimestampFlags,
            sizeof(soTimestampConfig_.rxSofTimestampFlags))
        < 0) {
        throw std::runtime_error(
            "[ara_tsync_daemon]: Unable to set SO_TIMESTAMPNS socket option - " + std::string(strerror(errno)));
    }
}

bool RawSocket::IsEgressTimestampReady()
{
    // Set the fd ready timeout to 500 ms
    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 500000;
    fd_set readfds, exceptfds;
    // Initialize the read and except fd sets and add the rawSockFd to the readfds and exceptfds set
    FD_ZERO(&readfds);
    FD_ZERO(&exceptfds);
    FD_SET(rawSockFd_, &readfds);
    FD_SET(rawSockFd_, &exceptfds);
    bool readFdsReady = false;

    // Monitor the rawSockFd and check if an error or a timeout occured
    if (select(rawSockFd_ + 1, &readfds, 0, &exceptfds, &tv) <= 0) {
        throw std::runtime_error("[ara_tsync_daemon]: Socket readfds error - " + std::string(strerror(errno)));
    } else {
        // If select returns true, ensure that no exception occured, i.e. exceptfds is not set
        if (FD_ISSET(rawSockFd_, &exceptfds)) {
            throw std::runtime_error(
                "[ara_tsync_daemon]: Socket exceptfds exception - " + std::string(strerror(errno)));
        } else if (FD_ISSET(rawSockFd_, &readfds)) {
            readFdsReady = true;
        }
    }
    return readFdsReady;
}

std::chrono::nanoseconds RawSocket::ReceiveMessage(std::array<std::uint8_t, 90>& buffer, int recvMsgFlags)
{
    // Initialize the Socket Msghdr to read the Sync Ingress/Egress timestamps from the kernel/device driver
    struct msghdr message;
    struct iovec dataBuffer;
    struct sockaddr_in fromAddr;
    char controlBuffer[CMSG_SPACE(
        sizeof(struct cmsghdr) * 3)];  // The size of the scm_timestamping record that provides HW timestamps is 3
    std::chrono::nanoseconds messageTimestamp;

    memset(&message, 0, sizeof(message));
    message.msg_iov = &dataBuffer;
    message.msg_iovlen = 1;
    dataBuffer.iov_base = buffer.data();
    dataBuffer.iov_len = sizeof(buffer);
    message.msg_name = reinterpret_cast<caddr_t>(&fromAddr);
    message.msg_namelen = sizeof(fromAddr);
    message.msg_control = &controlBuffer;
    message.msg_controllen = sizeof(controlBuffer);

    // Receive the message from the socket and extract the timestamp from its corresponding control message
    int res = recvmsg(rawSockFd_, &message, recvMsgFlags);

    if (res < 0) {
        throw std::runtime_error("[ara_tsync_daemon]: Receive message error - " + std::string(strerror(errno)));
    } else {
        for (struct cmsghdr* controlMessage = CMSG_FIRSTHDR(&message); controlMessage;
             controlMessage = CMSG_NXTHDR(&message, controlMessage)) {
            if ((controlMessage->cmsg_level) == SOL_SOCKET) {
                // Fetch the Sync Egress timestamp, i.e. sendmsg timestamp
                if ((controlMessage->cmsg_type) == SO_TIMESTAMPING) {
                    struct scm_timestamping* stamp = (struct scm_timestamping*)CMSG_DATA(controlMessage);
                    messageTimestamp = TimespecToDuration(stamp->ts[soTimestampConfig_.txScmTimestampingRecordIndex]);
                }
                // Fetch the Sync Ingress timestamp, i.e. recvmsg timestamp
                else if ((controlMessage->cmsg_type) == SO_TIMESTAMPNS) {
                    struct scm_timestamping* stamp = (struct scm_timestamping*)CMSG_DATA(controlMessage);
                    messageTimestamp = TimespecToDuration(stamp->ts[soTimestampConfig_.rxScmTimestampingRecordIndex]);
                }
            }
        }  // for loop
    }
    return messageTimestamp;
}

void RawSocket::SendMessage(std::uint8_t* messagePayload,
    int flags,
    std::uint16_t messageLength,
    bool messageTimestamping)
{
    // Initialize the Socket Msghdr to request the Sync Egress timestamp from the kernel/device driver
    struct msghdr message;
    struct iovec dataBuffer;
    char controlBuffer[CMSG_SPACE(sizeof(struct cmsghdr))];

    memset(&message, 0, sizeof(message));
    message.msg_iov = &dataBuffer;
    message.msg_iovlen = 1;
    dataBuffer.iov_base = messagePayload;
    dataBuffer.iov_len = messageLength;

    // Request individual timestamps for the message that is about to be transmitted
    if (messageTimestamping) {
        message.msg_control = &controlBuffer;
        message.msg_controllen = sizeof(controlBuffer);

        struct cmsghdr* controlMessage = CMSG_FIRSTHDR(&message);
        controlMessage->cmsg_level = SOL_SOCKET;
        controlMessage->cmsg_type = SO_TIMESTAMPING;
        controlMessage->cmsg_len = CMSG_LEN(sizeof(std::uint32_t));

        *((std::uint32_t*)CMSG_DATA(controlMessage)) = soTimestampConfig_.txCmsgTimestampFlags;
    }

    if (sendmsg(rawSockFd_, &message, flags) != messageLength) {
        throw std::runtime_error("[ara_tsync_daemon]: Send message error - " + std::string(strerror(errno)));
    }
}

} /* namespace ptp */
} /* namespace tsync */
} /* namespace ara */
