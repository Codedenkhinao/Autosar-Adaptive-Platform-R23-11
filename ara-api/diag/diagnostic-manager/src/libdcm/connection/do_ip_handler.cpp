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

#include "do_ip_handler.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <iostream>
#include <limits>
#include <memory>
#include <string>

#include "boost/property_tree/ptree.hpp"

#include "ara/diag/uds_transport/protocol_handler.h"
using ara::diag::uds_transport::UdsTransportProtocolHandler;
#include "uds_transport/protocol_types_priv.h"
using ara::diag::uds_transport::UdsTransportProtocol;
#include "common/exception/errno_exception.h"
#include "common/exception/insufficient_buffer_size_exception.h"
#include "common/exception/no_connection_found_exception.h"
#include "do_ip_connection.h"
#include "do_ip_connection_manager.h"
#include "do_ip_packet.h"
#include "do_ip_protocol_mgr.h"
using ara::diag::dcm::connection::DoIpProtocolMgr;

using ara::diag::exception::ErrnoException;
using ara::diag::exception::InsufficientBufferSizeException;
using ara::diag::exception::NoConnectionFoundException;
using ara::diag::dcm::conversation::ConversationManager;
using namespace ara::log;

namespace
{
constexpr uint16_t kUdpDiscoveryPort = 13400;
const auto kLimitedBroadcastIp = "255.255.255.255";
DoIpProtocolMgr s_protocolMgr{};
}  // namespace

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{

DoIpHandler::DoIpHandler(ConversationManager& conversation_manager, const boost::property_tree::ptree& config)
    : UdsTransportProtocolHandler(UdsTransportProtocol::DoIp, s_protocolMgr)
    , local_ip_(config.get<std::string>("Network.local_ip").c_str())
    , tcp_port_(config.get<unsigned>("Network.TcpPort"))
    , udp_port_(config.get<unsigned>("Network.UdpPort"))
    , doip_connection_mgr_(std::make_unique<DoIpConnectionManager>(conversation_manager, config))
    , log_(CreateLogger("CONN", "connection context"))
{ }

DoIpHandler::~DoIpHandler()
{
    Stop();
}

void DoIpHandler::Start()
{
    // Create the sockets for communication

    // Set up addressing options
    in_addr local_ip{};
    inet_aton(this->local_ip_.c_str(), &local_ip);
    auto tcp_port = static_cast<in_port_t>(this->tcp_port_);
    auto udp_port = static_cast<in_port_t>(this->udp_port_);

    // Setup for Tcp socket
    {
        tcp_socket_ = socket(AF_INET, SOCK_STREAM, 0);

        if (tcp_socket_ < 0) {
            throw ErrnoException(errno);
        }

        // Set SO_REUSEADDR
        int optval{1};
        if (setsockopt(tcp_socket_, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0) {
            throw ErrnoException(errno);
        }

        struct sockaddr_in tcp_sockaddr;

        tcp_sockaddr.sin_family = AF_INET;
        tcp_sockaddr.sin_port = htons(tcp_port);
        tcp_sockaddr.sin_addr = local_ip;
        memset(&tcp_sockaddr.sin_zero, 0, 8);

        int retval{bind(tcp_socket_, reinterpret_cast<sockaddr*>(&tcp_sockaddr), sizeof(struct sockaddr_in))};

        if (retval < 0) {
            throw ErrnoException{errno};
        }

        // Accept on the Tcp socket
        retval = listen(tcp_socket_, kDoIp_Tcp_maxQueueLength);

        if (retval < 0) {
            throw ErrnoException{errno};
        }
    }

    // Setup for Udp port
    {
        udp_socket_ = socket(AF_INET, SOCK_DGRAM, 0);

        if (udp_socket_ < 0) {
            throw ErrnoException{errno};
        }

        struct sockaddr_in udp_sockaddr;

        udp_sockaddr.sin_family = AF_INET;
        udp_sockaddr.sin_port = htons(udp_port);
        udp_sockaddr.sin_addr = local_ip;
        memset(&udp_sockaddr.sin_zero, 0, 8);

        int retval{bind(udp_socket_, reinterpret_cast<sockaddr*>(&udp_sockaddr), sizeof(udp_sockaddr))};

        if (retval < 0) {
            throw ErrnoException(errno);
        }

        SendVehicleAnnouncementWhenSocketIsBound();
    }

    /* Note: Threads are spawned at the very end so that the TcpHandler is not spawned before it is clear that the Udp
     * socket was successfully set up.
     */

    // Spawn a thread to handle Tcp messages
    threads_.emplace_back(std::thread(&DoIpHandler::TcpHandler, this));
    pthread_setname_np(threads_.back().native_handle(), "TcpHandler");

    // Spawn a thread to handle Udp messages
    threads_.emplace_back(std::thread(&DoIpHandler::UdpHandler, this));
    pthread_setname_np(threads_.back().native_handle(), "UdpHandler");
}

bool DoIpHandler::IsSocketClosed(int current_errno)
{
    switch (current_errno) {
    case EBADF:
    case EINVAL:
    case ENETRESET:
    case ECONNABORTED:
    case ECONNRESET:
        // Socket closed, stop working.
        return true;
    default:
        // Actual error.
        return false;
    }
}

void DoIpHandler::TcpHandler()
{
    log_.LogInfo() << "Starting TcpHandler (Accept)";

    // Spawn an additional thread whenever an accept happens
    bool is_socket_open{true};  // TODO(PAASR-169): Rework is_socket_open to be replaced by exceptions
    while ((!exit_requested_) && is_socket_open) {
        struct sockaddr client_addr;
        socklen_t length(sizeof(struct sockaddr));
        int retval{accept(tcp_socket_, &client_addr, &length)};

        // we don't need to check if exit was requested, since if it was accept would have canceled the thread
        if (retval < 0) {
            int current_errno{errno};
            if (IsSocketClosed(current_errno)) {
                is_socket_open = false;
            } else {
                throw ErrnoException(current_errno);
            }
        } else {
            in_addr local_ip{};
            inet_aton(this->local_ip_.c_str(), &local_ip);
            struct ::in_addr remote_ip(reinterpret_cast<sockaddr_in*>(&client_addr)->sin_addr);
            DoIpConnection::Ptr connection{doip_connection_mgr_->FindOrCreateConnection_TCP(
                remote_ip, local_ip, (reinterpret_cast<sockaddr_in*>(&client_addr)->sin_port), tcp_port_)};
            if (connection == nullptr) {
                throw NoConnectionFoundException();
            } else {
                connection->AddTcpSocket(retval);
            }
        }
    }
}

void DoIpHandler::UdpHandler()
{
    log_.LogInfo() << "Starting UdpHandler (Accept)";

    bool is_socket_open(true);  // TODO(PAASR-169): Rework is_socket_open to be replaced by exceptions
    while ((!exit_requested_) && is_socket_open) {
        // Create a buffer for holding the DoIp header
        unsigned char buffer[kDoIp_HeaderTotal_length];

        struct sockaddr client_addr;
        socklen_t length(sizeof(client_addr));

        // Peek at the socket: Extract connection information & DoIp Payload length
        ssize_t bytes_received{
            recvfrom(udp_socket_, buffer, kDoIp_HeaderTotal_length, MSG_PEEK, &client_addr, &length)};

        if (bytes_received == 0) {
            is_socket_open = false;
        } else if (bytes_received < 0) {
            int current_errno(errno);
            if (IsSocketClosed(current_errno)) {
                is_socket_open = false;
            } else {
                throw ErrnoException(current_errno);
            }
        } else if (bytes_received > std::numeric_limits<ssize_t>::max()) {
            // We would read more than a single Udp packet.
            throw InsufficientBufferSizeException();
        } else {
            // Hand off buffer to correct connection object
            struct sockaddr_in* client_addr_in{reinterpret_cast<sockaddr_in*>(&client_addr)};
            in_addr local_ip{};
            inet_aton(this->local_ip_.c_str(), &local_ip);
            struct ::in_addr remote_ip(client_addr_in->sin_addr);

            DoIpConnection::Ptr connection{doip_connection_mgr_->FindOrCreateConnection(remote_ip, local_ip)};
            if (connection == nullptr) {
                throw NoConnectionFoundException();
            } else {
                // This call will block until the current message has been read from the socket.
                connection->HandleUdpMessage(udp_socket_, *client_addr_in, bytes_received, is_socket_open, buffer);
            }
        }
    }
}

void DoIpHandler::Stop()
{
    exit_requested_ = true;

    // Use shutdown() in addition to close() to ensure that the respective threads are unblocked.
    if (tcp_socket_ != -1) {
        shutdown(tcp_socket_, SHUT_RDWR);
        close(tcp_socket_);
        tcp_socket_ = -1;
    }
    if (udp_socket_ != -1) {
        shutdown(udp_socket_, SHUT_RDWR);
        close(udp_socket_);
        udp_socket_ = -1;
    }

    for (std::thread& thread : threads_) {
        thread.join();
    }
    threads_.clear();

    // stop our internal connection manager
    doip_connection_mgr_->Stop();
}

void DoIpHandler::SendVehicleAnnouncementWhenSocketIsBound()
{
    in_addr local_ip{};
    inet_aton(this->local_ip_.c_str(), &local_ip);
    struct sockaddr_in limitedBroadcast
    { };
    limitedBroadcast.sin_family = AF_INET;
    limitedBroadcast.sin_port = htons(kUdpDiscoveryPort);
    inet_aton(kLimitedBroadcastIp, &limitedBroadcast.sin_addr);
    memset(&limitedBroadcast.sin_zero, 0, 8);

    bool vehicleAnnouncementSent = false;

    DoIpConnection::Ptr limitedBroadcastConnection{
        doip_connection_mgr_->FindOrCreateConnection(limitedBroadcast.sin_addr, local_ip)};
    vehicleAnnouncementSent = limitedBroadcastConnection->SendVehicleAnnouncement(udp_socket_, limitedBroadcast);

    if (!vehicleAnnouncementSent) {
        log_.LogWarn() << "The Vehicle Announcement Message could not be sent by the DoIpHandler";
    }
}

} /* namespace connection */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
