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

#include <iostream>

#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>

#include "dds_tcp_stream.h"
#include "dds_tcp_client.h"

#include "tester_utils.h"
/// @file
/// @brief TCP client.
/// @details Contains TCP client functions.

namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DDS
{

/// @brief TCP client constructor.
/// @param ip_address IP address.
/// @param port Port number.
/// @param port TCP port.
DDSTcpClient::DDSTcpClient(const std::string& ip_address, const std::uint16_t port)
{
    m_ip_address = ip_address;
    m_port = port;
}

/// @brief TCP client destructor.
DDSTcpClient::~DDSTcpClient()
{ }

/// @brief Connect to TCP server.
/// @return The result of connecting.
/// true: success, false: fail
bool DDSTcpClient::Connect(void)
{
    // Create TCP socket.
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        T_UTILS_PRINT("socket faild");
        return false;
    }

    // Connect to TCP server.
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(m_ip_address.c_str());
    server_addr.sin_port = htons(m_port);

    std::int32_t connected;

    connected = connect(sockfd, reinterpret_cast<struct sockaddr*>(&server_addr), sizeof(server_addr));
    if (connected < 0) {
        T_UTILS_PRINT("connect faild");
        return false;
    }

    return true;
}

/// @brief Disconnect connection to TCP server.
void DDSTcpClient::Disconnect(void)
{
    // Deny both reading and writing
    const std::int32_t howto{SHUT_RDWR};

    shutdown(sockfd, howto);
    close(sockfd);
}

/// @brief Send request to TCP server.
/// @param request Request to TCP server.
/// @return The result of sending.
/// true: success, false: fail
bool DDSTcpClient::SendRequest(const std::string& request)
{
    std::uint32_t length;
    bool ret;
    ret = DDSTcpStream::Write(sockfd, request, length);
    if (ret != true) {
        T_UTILS_PRINT("Write faild");
        return false;
    }
    return length == request.size();
}

/// @brief Receive response from TCP server.
/// @param response Response from TCP server.
/// @return The result of receiving.
/// true: success, false: fail
bool DDSTcpClient::ReceiveResponse(std::string& response)
{
    const std::uint32_t buffer_size = 1024 * 4;

    std::int32_t n;
    n = DDSTcpStream::Read(sockfd, response, buffer_size);
    if (n < 0) {
        T_UTILS_PRINT("revieve faild");
        return false;
    }

    return true;
}

} /* namespace DDS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
