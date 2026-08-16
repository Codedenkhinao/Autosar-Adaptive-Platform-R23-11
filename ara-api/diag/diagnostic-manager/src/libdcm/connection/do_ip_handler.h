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

#ifndef SOURCE_DCM_CONNECTION_DO_IP_HANDLER_H_
#define SOURCE_DCM_CONNECTION_DO_IP_HANDLER_H_

#include <atomic>
#include <cstddef>
#include <memory>
#include "ara/core/string.h"
#include <thread>

#include "boost/property_tree/ptree.hpp"

#include "ara/core/vector.h"
#include "ara/log/logger.h"
#include "do_ip_connection.h"
#include "do_ip_connection_manager.h"
#include "ara/diag/uds_transport/protocol_handler.h"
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
 * \brief The maximum number of pending Tcp connection requests, before
 * additional requests are rejected.
 */
static const unsigned int kDoIp_Tcp_maxQueueLength(3U);

/**
 * Uds Protocol Handler for ISO13400 DoIp
 *
 * \uptrace{SWS_DM_00005}
 */
class DoIpHandler : public ara::diag::uds_transport::UdsTransportProtocolHandler
{
protected:
    /**
     * \brief The local IP to listen on.
     */
    ara::core::String local_ip_{};

    /**
     * \brief TCP port
     */
    unsigned tcp_port_{0};

    /**
     * \brief UDP port
     */
    unsigned udp_port_{0};

    /**
     * \brief The Tcp listen socket.
     */
    int tcp_socket_{-1};

    /**
     * \brief The Udp socket fpr DoIp Control Mesages.
     */
    int udp_socket_{-1};

    /**
     * \brief Container to hold all threads spawned by the DCM.
     */
    ara::core::Vector<std::thread> threads_;

    /**
     * \brief factory to manage doip connection objects owned by the DoIpHandler
     */
    std::unique_ptr<DoIpConnectionManager> doip_connection_mgr_;

    /**
     * \brief Flag to indicate that this UdsTransportProtocolHandler was asked to terminate.
     */
    std::atomic_bool exit_requested_{false};

public:
    ///
    /// @brief Constructor for a new DoIpHandler.
    ///
    /// @param[in] conversation_manager Reference to the ConversationManager used by the owning DCM.
    /// @param[in] config The config object.
    ///
    explicit DoIpHandler(conversation::ConversationManager& conversation_manager,
        const boost::property_tree::ptree& config);
    virtual ~DoIpHandler();

    InitializationResult Initialize() override
    {
        return InitializationResult::kInitializeOk;
    }

    bool NotifyReestablishment(ara::diag::uds_transport::ChannelID /*channel_id*/) override
    {
        return true;
    }

    /**
     * \brief Configure the Tcp and Udp sockets.
     *
     * This method will launch additional threads for listening for Tcp connection
     * and Udp datagrams, respectively.
     */
    void Start() override;

    /**
     * \brief Shut down all communication.
     *
     * This method will signal a termination request to all subordinate classes,
     * close all sockets and wake all threads
     * waiting on the to-be-closed sockets.
     */
    void Stop() override;

    void Transmit(ara::diag::uds_transport::UdsMessageConstPtr /*message*/,
        ara::diag::uds_transport::ChannelID /*channel_id*/) override
    { }

protected:
    /**
     * \brief Entry-Point for the Thread waiting for Udp Datagrams.
     *
     * This method may create a new Connection object when no Connection object
     * for the sender of a datagram can be found.
     */
    void UdpHandler();

    /**
     * \brief Entry-Point for the Thread waiting for Tcp connections.
     *
     * This method may create a new Connection object when no Connection object
     * for the origin of the Tcp connection can
     * be found.
     */
    void TcpHandler();

    ///
    /// @brief Sends the Vehicle Announcement Message as specified as defined
    ///        by DoIp 050 of ISO 13400-2:2012
    ///
    virtual void SendVehicleAnnouncementWhenSocketIsBound();

public:
    /**
     * \brief Helper Method to determine from errno whether a socket was closed or
     * has encountered an actual error.
     */
    static bool IsSocketClosed(int current_errno);

    /*
     * \brief logging context instance
     */
    ara::log::Logger& log_;
};

} /* namespace connection */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_CONNECTION_DO_IP_HANDLER_H_
