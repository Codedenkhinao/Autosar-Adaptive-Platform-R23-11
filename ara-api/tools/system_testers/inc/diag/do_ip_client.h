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

#ifndef SYSTEM_TEST_INC_DOPIPCLIENT_H_
#define SYSTEM_TEST_INC_DOPIPCLIENT_H_

#include <functional>
#include <queue>
#include <string>
#include <array>
#include <atomic>
#include <thread>  // NOLINT - no unapproved header for used compiler
#include <memory>

#include "do_ip_packet.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DIAGNOSTICS
{

/**
 * Provides functions to connect to a TCP network server socket, which
 * provides UDS over DoIP, and to send and to receive DoIP data packets.
 */
class DoIpClient
{
private:
    /* Private object data ------------------------------------------*/
    /** File descriptor for network socket */
    int clientSocket;
    /** Connection state */
    std::atomic<bool> isConnected;
    /** Callback function for function to be called when data is received */
    std::function<void(const DoIpPacket& packet)> msgCallbackHandler;
    /** Pointer to the socket reader thread */
    std::shared_ptr<std::thread> t_reader;

    /* Private function declarations --------------------------------*/
    /** Reader thread that reads data from the client socket
     *
     * @return          void
     */
    void SocketReaderThread();

    /** Reads the payload of a DoIP packet from the client socket
     *
     * @param[in]       doip_packet     data packet to store read data
     *
     * @return          void
     */
    void SocketReadPayload(DoIpPacket* doip_packet);

    /** Reads the header of a DoIP packet from the client socket
     *
     * @param[in]       doip_packet     data packet to store read data
     *
     * @return          void
     */
    void SocketRead(DoIpPacket* doip_packet);

public:
    /* Public object data -------------------------------------------*/

    /* Public function declarations ---------------------------------*/
    /** Constructor
     *
     * @return          none
     */
    DoIpClient();

    /** Connects the DoIp client to a server socket.
     *
     * @param[in]       serverAddress     IP address of UDS server
     * @param[in]       serverPort        DoIP network port
     *
     * @return          boolean
     * @retval          TRUE:             successful
     * @retval          FALSE:            error during connection attempt
     */
    bool Connect(std::string serverAddress, uint16_t serverPort = 13400);

    /** Disconnects the DoIP client from the server socket.
     *
     * @return          void
     */
    void Disconnect();

    /** Gets the connection state of the DoIP client.
     *
     * @return          boolean
     * @retval          TRUE:             connected
     * @retval          FALSE:            cont connected
     */
    bool IsConnected();

    /** Sends a data packet to the connected server socket.
     *
     * @param[in]       doip_packet       data packet to send
     *
     * @return          boolean
     * @retval          TRUE:             successful
     * @retval          FALSE:            error occured
     */
    bool SendMsg(DoIpPacket* doip_packet);

    /** Sets callback function which is called when data is received
     *
     * @param[in]       callback          function to be called
     *
     * @return          void
     */
    void SetMsgCallbackHandler(std::function<void(const DoIpPacket& packet)> callback);
};

} /* namespace DIAGNOSTICS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */

#endif /* SYSTEM_TEST_INC_DOPIPCLIENT_H_ */
