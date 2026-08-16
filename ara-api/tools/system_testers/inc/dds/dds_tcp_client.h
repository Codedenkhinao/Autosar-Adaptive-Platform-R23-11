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

#ifndef DDS_DDS_TCP_CLIENT_H_
#define DDS_DDS_TCP_CLIENT_H_

#include <string>
#include <cstdint>

/// @file
/// @brief TCP client.
/// @details Contains TCP client functions.

namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DDS
{

/// @brief Class implementing TCP client functions.
/// TcpClient implementing function of TCP client.
class DDSTcpClient
{
public:
    /// @brief TCP client constructor.
    /// @param ip_address IP address.
    /// @param port Port number.
    /// @param port TCP port.
    DDSTcpClient(const std::string& ip_address, const std::uint16_t port);
    /// @brief TCP client destructor.
    virtual ~DDSTcpClient();

    /// @brief Connect to TCP server.
    /// @return The result of connecting.
    /// true: success, false: fail
    bool Connect(void);

    /// @brief Disconnect connection to TCP server.
    void Disconnect(void);

    /// @brief Send request to TCP server.
    /// @param request Request to TCP server.
    /// @return The result of sending.
    /// true: success, false: fail
    bool SendRequest(const std::string& request);

    /// @brief Receive response from TCP server.
    /// @param response Response from TCP server.
    /// @return The result of receiving.
    /// true: success, false: fail
    bool ReceiveResponse(std::string& response);

private:
    /// @brief IP address
    std::string m_ip_address;
    /// @brief Port number
    std::uint16_t m_port;
    /// @brief Socket file descriptor
    std::int32_t sockfd;
};

} /* namespace DDS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */

#endif  // DDS_DDS_TCP_CLIENT_H_
