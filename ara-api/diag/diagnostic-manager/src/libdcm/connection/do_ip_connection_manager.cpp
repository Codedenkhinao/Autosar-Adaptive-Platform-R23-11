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
 * \file
 */

#include "do_ip_connection_manager.h"
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <exception>
#include <iostream>
#include "dcm/connection/entity_identification.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{

DoIpConnectionManager::DoIpConnectionManager(conversation::ConversationManager& conversation_manager,
    const boost::property_tree::ptree& config)
    : conversation_manager_(conversation_manager)
    , config_(config)
{ }

DoIpConnection::Ptr DoIpConnectionManager::FindOrCreateConnection(struct in_addr remote_addr, struct in_addr local_addr)
{
    std::lock_guard<std::mutex> lock{connections_mutex_};

    // Look for an existing connection
    for (Connection::Ptr connection : connections_) {
        DoIpConnection::Ptr doip_connection{std::dynamic_pointer_cast<DoIpConnection>(connection)};
        if (doip_connection) {
            if ((doip_connection->GetLocalAddr().s_addr == local_addr.s_addr)
                && (doip_connection->GetRemoteAddr().s_addr == remote_addr.s_addr)) {
                return doip_connection;
            }
        }
    }

    // None found, create a new one.
    {
        DoIpConnection::Ptr doip_connection{std::make_shared<DoIpConnection>(
            next_connection_id_++, remote_addr, local_addr, *this, conversation_manager_, config_)};
        connections_.emplace_back(doip_connection);
        return doip_connection;
    }
}

DoIpConnection::Ptr DoIpConnectionManager::FindOrCreateConnection_TCP(struct in_addr remote_addr,
    struct in_addr local_addr,
    unsigned short remote_port,
    unsigned short local_port)
{
    std::lock_guard<std::mutex> lock{connections_mutex_};

    // Look for an existing connection
    for (Connection::Ptr connection : connections_) {
        DoIpConnection::Ptr doip_connection{std::dynamic_pointer_cast<DoIpConnection>(connection)};
        if (doip_connection) {
            if ((doip_connection->GetLocalAddr().s_addr == local_addr.s_addr)
                && (doip_connection->GetRemoteAddr().s_addr == remote_addr.s_addr)
                && (doip_connection->GetRemotePort() == remote_port)
                && (doip_connection->GetLocalPort() == local_port)) {
                return doip_connection;
            }
        }
    }

    // None found, create a new one.
    {
        DoIpConnection::Ptr doip_connection{std::make_shared<DoIpConnection>(next_connection_id_++,
            remote_addr,
            local_addr,
            remote_port,
            local_port,
            *this,
            conversation_manager_,
            config_)};
        connections_.emplace_back(doip_connection);
        return doip_connection;
    }
}

void DoIpConnectionManager::Stop()
{
    std::lock_guard<std::mutex> lock{connections_mutex_};
    for (auto connection : connections_) {
        connection->Cancel();
    }
    connections_.clear();
}

uint8_t DoIpConnectionManager::GetCurrentlyOpenSocketsCount() const
{
    uint8_t currentlyOpenSockets = 0u;

    for (DoIpConnection::Ptr doip_connection : connections_) {
        if (doip_connection->IsOpenSocketPresent()) {
            ++currentlyOpenSockets;
        }
    }
    return currentlyOpenSockets;
}

} /* namespace connection */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
