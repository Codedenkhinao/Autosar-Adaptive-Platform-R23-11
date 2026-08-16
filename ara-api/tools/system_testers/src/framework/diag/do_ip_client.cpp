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

/**
 * @brief   Provides functions to connect, send and receive DoIP data
 * @note    Project: Adaptive Platform Test Applications
 * @ingroup DiagnosticTester
 */

#include "do_ip_client.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <string.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

#include <iostream>
#include <array>
#include <thread>  // NOLINT - no unapproved header for used compiler
#include <chrono>  // NOLINT - no unapproved header for used compiler
#include <functional>
#include <sstream>
#include <iomanip>
#include <queue>

#include "tester_utils.h"
#include "do_ip_packet.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DIAGNOSTICS
{

void DoIpClient::SocketReaderThread()
{
    T_UTILS_PRINT("SocketReaderThread(): Started.");

    while (true == this->isConnected) {
        // Attempt to read a DoIpPacket. SocketRead* will fall through if isConnected is set to false at any point.
        DoIpPacket doip_request_message(DoIpPacket::kNetwork);

        // Payload size is not known in advance, so read header-only.
        SocketRead(&doip_request_message);
        if (this->isConnected && doip_request_message.payload_length_ != 0) {
            doip_request_message.SetPayloadLength(doip_request_message.payload_length_, true);
            this->SocketReadPayload(&doip_request_message);
            if (nullptr != this->msgCallbackHandler) {
                this->msgCallbackHandler(doip_request_message);
            }
        }
    }

    T_UTILS_PRINT("SocketReaderThread(): Stopped.");
}

void DoIpClient::SocketReadPayload(DoIpPacket* doip_packet)
{
    if (!this->isConnected) {
        return;
    }

    DoIpPacket::PayloadLength bufferFill(0);

    while ((bufferFill < doip_packet->payload_.size()) && (this->isConnected)) {
        // Blocking read
        ssize_t bytesRead{recv(
            clientSocket, &(doip_packet->payload_.at(bufferFill)), (doip_packet->payload_.size() - bufferFill), 0)};

        T_UTILS_PRINT("SocketReadPayload(): bytesRead: " + std::to_string(bytesRead));

        if (bytesRead < 0) {
            T_UTILS_PRINT("SocketReadPayload(): Socket ERROR occured!");
            this->isConnected = false;
        } else if (bytesRead == 0) {
            T_UTILS_PRINT("SocketReadPayload(): Socket has been closed.");
            this->isConnected = false;
        } else {
            bufferFill += bytesRead;
        }
    }
}

void DoIpClient::SocketRead(DoIpPacket* doip_packet)
{
    if (!this->isConnected) {
        return;
    }

    // Ensure packet is in host byteorder
    doip_packet->Ntoh();

    // We do not want to read payload, so delete the payload buffer
    doip_packet->SetPayloadLength(0);

    DoIpPacket::PayloadLength expected_payload_length{doip_packet->payload_length_};
    DoIpPacket::ScatterArray scatter_array(doip_packet->GetScatterArray());

    // Use msghdr for scattered read
    struct msghdr message_header;
    message_header.msg_name = NULL;
    message_header.msg_namelen = 0;
    message_header.msg_iov = scatter_array.begin();
    message_header.msg_iovlen = scatter_array.size();
    message_header.msg_control = nullptr;
    message_header.msg_controllen = 0;
    message_header.msg_flags = 0;

    // Ensure packet is set to network byteorder
    doip_packet->Hton();

    ssize_t bytesReceived{recvmsg(clientSocket, &message_header, 0)};
    T_UTILS_PRINT("SocketRead(): bytes Received: " + std::to_string(bytesReceived));

    if (bytesReceived < 0) {
        T_UTILS_PRINT("SocketRead(): Socket ERROR occured!");
        this->isConnected = false;
    } else if (bytesReceived == 0) {
        T_UTILS_PRINT("SocketRead(): Socket has been closed.");
        this->isConnected = false;
    }

    // Convert received packet to host byteorder
    doip_packet->Ntoh();

    if (this->isConnected) {
        // Complete Header received?
        if (bytesReceived < ((ssize_t)kDoIp_HeaderTotal_length)) {
            T_UTILS_PRINT("SocketRead(): Incomplete DoIp Header received.");
            throw std::runtime_error("Incomplete DoIp Header received.");
        }
    }
}

DoIpClient::DoIpClient()
    : clientSocket(-1)
    , isConnected(false)
    , msgCallbackHandler(nullptr)
    , t_reader(nullptr)
{ }

bool DoIpClient::Connect(std::string serverAddress, uint16_t serverPort)
{
    bool rv = false;
    int32_t socketOptionValue = 0;
    struct sockaddr_in server_address;

    if (!isConnected) {
        clientSocket = socket(AF_INET, SOCK_STREAM, 0);

        if (-1 == clientSocket) {
            T_UTILS_PRINT("ERROR: opening socket failed");
        } else if (0
            != setsockopt(clientSocket,
                IPPROTO_TCP,
                TCP_NODELAY,
                reinterpret_cast<void*>(&socketOptionValue),
                sizeof(socketOptionValue))) {
            T_UTILS_PRINT("ERROR: setsockopt failed");
        } else {
            struct hostent* server;
            server = gethostbyname(serverAddress.c_str());
            if (nullptr == server) {
                T_UTILS_PRINT("ERROR: no such host");
            } else {
                // Init server address
                memset(reinterpret_cast<char*>(&server_address), 0, sizeof(server_address));
                server_address.sin_family = AF_INET;
                memcpy(reinterpret_cast<char*>(&server_address.sin_addr.s_addr),
                    reinterpret_cast<char*>(server->h_addr),
                    server->h_length);
                server_address.sin_port = htons(serverPort);

                if (-1
                    == connect(
                        clientSocket, reinterpret_cast<struct sockaddr*>(&server_address), sizeof(server_address))) {
                    T_UTILS_PRINT("ERROR: connect socket " << serverAddress);
                } else {
                    T_UTILS_PRINT("DoIpClient is connected to " << serverAddress);
                    isConnected = true;
                    t_reader = std::make_shared<std::thread>(&DoIpClient::SocketReaderThread, this);
                    rv = true;
                }
            }
        }
    } else {
        T_UTILS_PRINT("ERROR: DoIpClient already connected?");
    }

    return rv;
}

void DoIpClient::Disconnect()
{
    if (isConnected) {
        T_UTILS_PRINT("Disconnecting DoIpClient.");
        shutdown(clientSocket, SHUT_RDWR);
        isConnected = false;
        // wait for SocketReaderThread to terminate!
        t_reader->join();
    }
}

bool DoIpClient::IsConnected()
{
    return isConnected;
}

void DoIpClient::SetMsgCallbackHandler(std::function<void(const DoIpPacket& packet)> callback)
{
    this->msgCallbackHandler = callback;
}

bool DoIpClient::SendMsg(DoIpPacket* doip_packet)
{
    bool rv = false;

    if ((clientSocket < 0) || !isConnected) {
        isConnected = false;
        T_UTILS_PRINT("SendMsg(): Invalid Socket provided.");
        throw std::runtime_error("Invalid Socket provided.");
    }

    DoIpPacket::ScatterArray scatter_array(doip_packet->GetScatterArray());

    // Use Message Header for a scattered send
    struct msghdr message_header;
    message_header.msg_name = NULL;
    message_header.msg_namelen = 0;
    message_header.msg_iov = scatter_array.begin();
    message_header.msg_iovlen = scatter_array.size();
    message_header.msg_control = nullptr;
    message_header.msg_controllen = 0;
    message_header.msg_flags = 0;

    // Briefly switch DoIpPacket to network byte order
    doip_packet->Hton();
    ssize_t bytesSent{sendmsg(clientSocket, &message_header, 0)};
    doip_packet->Ntoh();

    T_UTILS_PRINT("SendMsg(): Bytes sent: " + std::to_string(bytesSent));

    if (bytesSent <= 0) {
        T_UTILS_PRINT("SendMsg(): Socket closed or ERROR occured.");
        isConnected = false;
    } else if (((size_t)bytesSent) < (doip_packet->payload_length_ + kDoIp_HeaderTotal_length)) {
        // Check whether insufficient data was sent
        T_UTILS_PRINT("SendMsg(): Incomplete DoIp Header sent.");
        throw std::runtime_error("Incomplete DoIp Header sent.");
    } else {
        rv = true;
    }

    return rv;
}

} /* namespace DIAGNOSTICS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */
