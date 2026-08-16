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

#ifndef SOURCE_DCM_CONNECTION_DO_IP_CONNECTION_H_
#define SOURCE_DCM_CONNECTION_DO_IP_CONNECTION_H_

#include <netinet/in.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>

#include "ara/core/array.h"
#include "ara/core/future.h"
#include "ara/core/promise.h"

#include "boost/property_tree/ptree.hpp"

#include "common/timer.h"

#include "dcm/connection/connection.h"
#include "do_ip_packet.h"
#include "dcm/connection/entity_identification.h"
#include "do_ip_connection_state.h"

#include "ara/diag/diagnostic_manager/doipgroupidentification_proxy.h"
#include "ara/diag/uds_transport/protocol_types.h"

#include "uds_transport/uds_message_ext.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{

/**
 * \brief Size (in bytes) of the buffer allocated for DoIp messages received over Udp.
 */
static const std::size_t kBufferSize{4096};

/// @brief forward declaration
class DoIpConnectionManager;

/**
 * \brief Implementation of DoIp as a Uds Transport Protocol
 *
 * \uptrace{SWS_DM_00005}
 */
class DoIpConnection : public Connection
{
    using Proxy = ara::diag::diagnostic_manager::proxy::DoIPGroupIdentificationProxy;

public:
    /// @brief The state of this connection as defined in ISO 13400-2 Figure 12
    DoIpConnectionState tcpConnectionState_;

    /**
     * \brief Smart Pointer Type for the DoIpConnection class.
     */
    typedef std::shared_ptr<DoIpConnection> Ptr;

protected:
    /**
     * \brief IP of the remote endpoint
     */
    const struct in_addr remote_addr_;

    /**
     * \brief IP of the local endpoint
     */
    const struct in_addr local_addr_;

    /**
     * \brief Port of the remote endpoint
     */
    const unsigned short remote_port_;

    /**
     * \brief Port of the local endpoint
     */
    const unsigned short local_port_;

    /**
     * \brief The Tcp socket used for communication.
     *
     * This member is only valid after AddTcpSocket() has been called.
     */
    std::atomic<int> tcp_socket_;

    /**
     * \brief The thread spawned by accept() to handle incoming data on tcp_socket_.
     */
    std::thread tcp_handler_thread_;

    /**
     * \brief Socket to ensure mutual exclusion while modifying tcp_socket_.
     */
    std::mutex socket_management_mutex_;

    /// @brief config object.
    const boost::property_tree::ptree& dmConfig_;

    /// @brief The Vehicle Identification Number
    ara::diag::uds_transport::ByteVector vehicleIdentificationNumber_;

    /// @brief Mutex to guard against concurrent modifications of vehicleIdentificationNumber_.
    std::mutex vinMutex_;

    /// @brief DoIp group identification.
    ara::diag::GidStatusStruct gidStatus_;

    /// @brief Mutex to guard against concurrent modifications of gid_status.
    std::mutex gidMutex_;

    /// @brief The Group Identification Service
    std::unique_ptr<Proxy> gidService_;

    /// @brief DoIp entity identification.
    std::shared_ptr<EntityIdentification> entityIdentificationPtr_;

    /// @brief logging context instance
    ara::log::Logger& log_;

    /// @brief Connection manager
    DoIpConnectionManager& connManager_;

    /// @brief This timer is used to check whether an alive check response msg is received in time
    /// after sending an alive check request
    common::Timer aliveCheckTimer_;

    /// @brief This promise is used to create a future that is returned when calling PerformAliveCheck().
    /// The future object is notified as soon as a alive response msg is received or a timeout occurs.
    ara::core::Promise<bool> aliveCheckPromise_;

public:
    /**
     * \brief Typedef for the buffer used to store DoIp control messages incoming via Udp.
     */
    typedef std::shared_ptr<ara::core::Array<char, kBufferSize>> UdpMessageBuffer;

    /// @brief Constructor for a new DoIp Connection.
    ///
    /// @param[in] connectionID The connection ID of this doip connection.
    /// @param[in] remote_addr The remote address of this connection.
    /// @param[in] local_addr The local address of this connection.
    /// @param[in] connManager The connection manager.
    /// @param[in] conversation_manager The conversation manager of this connection.
    /// @param[in] config configuration object
    DoIpConnection(int connectionID,
        const struct in_addr remote_addr,
        const struct in_addr local_addr,
        DoIpConnectionManager& connManager,
        conversation::ConversationManager& conversation_manager,
        const boost::property_tree::ptree& config);

    /// @brief Constructor for a new DoIp Connection for TCP sockets.
    ///
    /// @param[in] connectionID The connection ID of this doip connection.
    /// @param[in] remote_addr The remote address of this connection.
    /// @param[in] local_addr The local address of this connection.
    /// @param[in] remote_port The remote port of this connection.
    /// @param[in] local_port The local port of this connection.
    /// @param[in] connManager The connection manager.
    /// @param[in] conversation_manager The conversation manager of this connection.
    /// @param[in] config configuration object

    DoIpConnection(int connectionID,
        const struct in_addr remote_addr,
        const struct in_addr local_addr,
        const unsigned short remote_port,
        const unsigned short local_port,
        DoIpConnectionManager& connManager,
        conversation::ConversationManager& conversation_manager,
        const boost::property_tree::ptree& config);

    virtual ~DoIpConnection();

    /**
     * \brief Start Processing DoIp messages incoming via Tcp.
     *
     * This method spawns a new thread.
     */
    void ReceiveMessages();

    /**
     * \brief Stop Processing DoIp messages incoming via Tcp.
     *
     * This method currently does nothing.
     */
    void Cancel();

    /// @brief Transmit a Uds message via the underlying Uds Transport Protocol connection.
    ///
    /// @param[in] message The message to be transmitted.
    ///
    /// @return Returns true if a message was successfully sent, otherwise false.
    bool Transmit(const ara::diag::uds_transport::UdsMessageExt& message) override;

    /**
     * \brief Add a Tcp socket to this connection.
     *
     * This method will throw std::runtime_error in case a Tcp socket has already been set.
     * Method is marked as virtual to allow override during testing.
     */
    virtual void AddTcpSocket(int socket);

    /**
     * \brief Handle a DoIp message pending in a Udp socket directed at this Connection.
     *
     * \param udp_socket The socket on which a DoIp message is pending.
     * \param remote_addr The sender address from which the DoIp message was received.
     * \param bytes_available The length of the DoIp message payload
     * \param is_socket_open Flag (in/out) to indicate whether the socket is opened or closed.
     * \param doipheader The buffer holding DoIp header.
     *
     * Method is marked as virtual to allow override during testing.
     */
    virtual void HandleUdpMessage(int udp_socket,
        struct sockaddr_in& remote_addr,
        unsigned int bytes_available,
        bool& is_socket_open,
        const unsigned char* doipheader);

    /// @brief Send the vehicle announcement three times with 500ms delay between each message as defined
    ///        by DoIp 050 of ISO 13400-2:2012
    ///
    /// @param[in] udpDiscoverySocket The socket which is used to transmit the vehicle announcement.
    /// @param[in] limitedBroadcast The limited broadcast address to which the vehicle announcement shall be sent.
    ///
    /// @return Indication, whether the Vehicle Announcement was sent successfully
    virtual bool SendVehicleAnnouncement(int udpDiscoverySocket, struct sockaddr_in& limitedBroadcast) noexcept(false);

    /// @brief Getter for the IP address of the local endpoint of the Tcp connection.
    ///
    /// @return Address struct containg the local address.
    const struct in_addr& GetLocalAddr() const
    {
        return local_addr_;
    }

    /// @brief Setter for the IP address of the remote endpoint of the Tcp connection.
    ///
    /// @return Adsress struct containing the remote address.
    const struct in_addr& GetRemoteAddr() const
    {
        return remote_addr_;
    }

    /// @brief Getter for the Port of the local endpoint of the Tcp connection.
    ///
    /// @return Port of the local endpoint.
    unsigned short GetLocalPort() const noexcept
    {
        return local_port_;
    }

    /// @brief Getter for the Port of the remote endpoint of the Tcp connection.
    ///
    /// @return Port of the remote endpoint .
    unsigned short GetRemotePort() const noexcept
    {
        return remote_port_;
    }

    /// @brief Getter for the vehicle identifiction number.
    ///
    /// @return VIN byte array.
    virtual ara::diag::uds_transport::ByteVector GetVehicleIdentificationNumber();

    /// @brief Getter for the DoIP logical address.
    ///
    /// @return Returns logical address.
    uint16_t GetLogicalAddress() noexcept(false);

    /// @brief Getting the Entity Identification by calling the EntityIdentification class.
    ///
    /// @param[in] givenSocket
    /// @param[in, out] eid Buffer for the Entity Identification
    ///
    /// @return Indication, whether the operation was successful
    bool GetEntityIdentification(const int givenSocket, ara::diag::uds_transport::ByteVector& eid) noexcept;

    /// @brief Getter for the DoIp group identification struct.
    ///
    /// @return Returns DoIp group identification struct.
    virtual ara::diag::GidStatusStruct GetGroupIdentification();

    /// @brief Check if a TCP socket is already opened.
    ///
    /// @return Returns true, if there is any opened, otherwise false.
    bool IsOpenSocketPresent();
    /// @brief Sends an alive check request message to the remote address. This method may only be called on connections
    /// that are already in the registered state.
    ///
    /// @throw std::runtime_exception If either the socket of this connection is invalid or the connection is not in a
    /// registered state.
    /// @throw std::future_error If this method is called again before the last alive check is finished
    ///
    /// @return Returns whether the alive check request was successfully sent
    ara::core::Future<bool> PerformAliveCheck();

    /// @brief Returns the current state of this connection objects TCP connection, as defined in ISO 13400-2 Figure 12
    ///
    /// @return The current connection state
    DoIpConnectionState GetConnectionState() const;

protected:
    /**
     * \brief Blocking read the payload field of the doip_packet from the given socket.
     *
     * The contents of doip_packet.payload are undefined when is_socket_open == false.
     * The contents of doip_packet are undefined when is_socket_open == false.
     *
     * \param socket The socket to read from
     * \param doip_packet The DoIpPacket providing the buffer space and specifying the length of the payload to be read.
     * \param is_socket_open Flag (in/out) to indicate whether the socket is opened or closed.
     */
    void SocketReadPayload(int socket, DoIpPacket& doip_packet, bool& is_socket_open);

    /**
     * \brief Blocking read a doip_packet from the given socket.
     *
     * The payload size of the doip_packet must be set to the correct size of the packet being received.
     *
     * The contents of doip_packet are undefined when is_socket_open == false.
     *
     * \param socket The socket to read from
     * \param doip_packet The DoIpPacket providing the buffer space and specifying the length of the payload to be read.
     * \param is_socket_open Flag (in/out) to indicate whether the socket is opened or closed.
     * \param read_payload Whether to read the full packet (true) or just the header (false). If set to true,
     * doip_packet
     *          must contain a buffer of sufficient size.
     */
    static void SocketRead(int socket, DoIpPacket& doip_packet, bool& is_socket_open, bool read_payload);

    /**
     * \brief Blocking write a DoIpPacket to the given socket.
     *
     * \param socket The socket to write to
     * \param doip_packet The DoIpPacket so write.
     * \param is_socket_open Flag (in/out) to indicate whether the socket is opened or closed.
     * \param destination_address The destination address.
     */
    static void SocketWrite(int socket,
        DoIpPacket& doip_packet,
        bool& is_socket_open,
        struct sockaddr_in* destination_address);

    /// @brief Callback for the alive_check_timer that is fired when a timeout occurs
    virtual void AliveCheckTimeout();

    ///
    /// @brief Forward a received message to the respective conversation.
    ///
    /// @param[in] message The message to forward.
    void ForwardToConversation(const ara::diag::uds_transport::UdsMessageExt& message);

    /// @brief Querying of the DoIP group identification.
    ///
    /// @uptrace{SWS_DM_00205}
    /// @uptrace{SWS_DM_CONSTR_00206}
    /// @uptrace{SWS_DM_CONSTR_00207}
    void QueryVehicleIdentification() noexcept;

    /// @brief Querying of the DoIP group identification.
    void QueryGroupIdentification() noexcept;

    /// @brief Receive handler for GroupIdentification notification.
    void RxDoIPGroupIdentificationNotification() noexcept(false);

    /// @brief Builds the vehicle announcement message by relying on methods for retrieving the VIN,
    ///        logical address, EID and GID.
    ///
    /// @param[in] givenSocket The socket to which a device was bound in order to find the mac for that device
    /// @param[in,out] vehicleAnnouncementBuffer The packet that shall be filled with the vehicle announcement message.
    virtual void BuildVehicleAnnouncementMessage(const int givenSocket, DoIpPacket& vehicleAnnouncementBuffer) noexcept(
        false);

    /// @brief Builds the entity status response message as described in DoIP-120.
    ///
    /// @param doip_response_message The packet that shall be filled with the entity status response.
    void BuildEntityStatusResponseMessage(DoIpPacket& doip_response_message);
};

} /* namespace connection */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_CONNECTION_DO_IP_CONNECTION_H_
