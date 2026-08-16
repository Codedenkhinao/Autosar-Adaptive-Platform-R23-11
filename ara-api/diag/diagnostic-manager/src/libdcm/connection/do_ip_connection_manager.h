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

#ifndef SOURCE_DCM_CONNECTION_DO_IP_CONNECTION_MANAGER_H_
#define SOURCE_DCM_CONNECTION_DO_IP_CONNECTION_MANAGER_H_

#include <memory>
#include <mutex>

#include "ara/core/vector.h"
#include "do_ip_connection.h"
#include "dcm/conversation/conversation_manager.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{

/**
 * \brief This is just a small wrapper around the creation/management of a DoIpConnection used by
 * DoIpHandler. This minimal functionality could also be integrated within DoIpHandler but would make
 * testing via mocks a lot harder! I.e. Testing of DoIpHandler which internally creates its DoIpConnections via "new" is
 * hard to achieve, since we want to work with DoIpConnection-mocks...
 */
class DoIpConnectionManager
{
public:
    ///
    /// @brief Constructor for a new DoIpConnectionManager.
    ///
    /// @param[in] conversation_manager Reference to the ConversationManager used by the owning DCM.
    /// @param[in] config The config object.
    ///
    DoIpConnectionManager(conversation::ConversationManager& conversation_manager,
        const boost::property_tree::ptree& config);
    virtual ~DoIpConnectionManager() = default;

    ///
    /// @brief Returns a DoIpConnection object for the given tuple of remote IP/local IP.
    /// If no existing Connection object is found, creates a new connection object.
    /// Method is marked as virtual to allow override during testing.
    ///
    /// @param[in] remote_addr The remote connection address
    /// @param[in] local_addr The local connection address
    /// @return The connection object, if successfully created/found
    ///
    virtual std::shared_ptr<DoIpConnection> FindOrCreateConnection(struct in_addr remote_addr,
        struct in_addr local_addr);

    ///
    /// @brief Returns a DoIpConnection object for the given combination of remote IP/local IP/remote Port/local Port
    /// for only TCP sockets.
    /// If no existing Connection object is found, creates a new connection object.
    /// Method is marked as virtual to allow override during testing.
    ///
    /// @param[in] remote_addr The remote connection address
    /// @param[in] local_addr The local connection address
    /// @param[in] remote_port The remote connection port
    /// @param[in] local_port The local connection port
    /// @return The connection object, if successfully created/found
    ///
    virtual std::shared_ptr<DoIpConnection> FindOrCreateConnection_TCP(struct in_addr remote_addr,
        struct in_addr local_addr,
        unsigned short remote_port,
        unsigned short local_port);

    ///
    /// @brief Close all connections and the corresponding sockets.
    ///
    virtual void Stop();

    /// @brief Looks up for open TCP sockets.
    ///
    /// @return Returns the number of all TCP sockets currently opened.
    virtual uint8_t GetCurrentlyOpenSocketsCount() const;

protected:
    /**
     * \brief Container for all connection objects created and owned by this ConnectionManager
     */
    ara::core::Vector<DoIpConnection::Ptr> connections_;

    /**
     * \brief Counter used to hand out unique connection IDs to newly created Connection objects.
     */
    Connection::ID next_connection_id_ = 0;

    ///
    /// @brief Mutex to guard against concurrent modifications of connections_.
    ///
    std::mutex connections_mutex_;

    /**
     * \brief The ConversationManager used by the DCM.
     */
    conversation::ConversationManager& conversation_manager_;

    ///
    /// @brief The configuration object.
    ///
    const boost::property_tree::ptree& config_;
};

} /* namespace connection */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
#endif  // SOURCE_DCM_CONNECTION_DO_IP_CONNECTION_MANAGER_H_
