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
 * @brief   Test framework for diagnostic services
 * @note    Project: Adaptive Platform Test Applications
 * @ingroup DiagnosticTester
 */

#ifndef SYSTEM_TEST_INC_DIAGNOSTICTESTER_H_
#define SYSTEM_TEST_INC_DIAGNOSTICTESTER_H_

#include <functional>
#include <queue>
#include <string>
#include <array>
#include <condition_variable>  // NOLINT - no unapproved header for used compiler
#include <exception>
#include <vector>

#include "do_ip_client.h"
#include "do_ip_packet.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DIAGNOSTICS
{

/** Milliseconds to wait for a response for a sent UDS request */
static const uint16_t readTimeoutMillis{2000u};
/** UDS source address */
static const uint16_t udsSourceAddress{0xF4u};
/** UDS target address */
static const uint16_t udsTargetAddress{0x7Du};

/** Enumerator with UDS session types */
enum SessionType : uint8_t
{
    Default = 0x01u,
    Programming = 0x02u,
    ExtendedDiagnostic = 0x03u,
    SafetySystemDiagnostic = 0x04u,
    ISOSAEReserved = 0x7Fu
};

/** Enumerator with Subfunctions of the RoutineService service */
enum RoutineServiceSubFunction : uint8_t
{
    StartRoutine = 0x01u,
    StopRoutine = 0x02u,
    RequestRoutineResults = 0x03u,
};

/** Enumerator with Subfunctions of the TesterPresent service */
enum TesterPresentSubFunction : uint8_t
{
    ZeroSubFunction = 0x00u,
    ZeroSubFunctionSuppressPosRsp = 0x80u
};

/**
 * Basic class of diagnostic test framework.
 *
 * Usage:
 * - Use Connect() to establish connection to a UDS server over DoIP
 * - Use ReadDid() to request data by identifier from the ECU
 * - Use SessionControl() to change the diagnostic session on the ECU
 * - Use RoutineService() to execute a service routine on the ECU
 * - Use Disconnect() to disconnect from the UDS server at the end
 *
 * See diagnostic_tests.cpp for code example.
 *
 */
class DiagnosticTester
{
private:
    /* Private object data ------------------------------------------*/
    /** DoIpClient instance for DoIp communication*/
    DoIpClient doip_client;
    /** Queue for data packets received from the UDS client*/
    std::queue<DoIpPacket> inputQueue;
    /** Condition variable to notify threads that wait for incoming data*/
    std::condition_variable dataArrivedCondition;
    /** Mutex for thread safe access to the input queue*/
    std::mutex dataInputQueueMutex;

    /* Private function declarations --------------------------------*/
    /** Function to be called from the reader thread when a data packet is received
     *
     * @param[in]       packet       received DoIP data packet
     *
     * @return          void
     */
    void HandleDoIpPacket(const DoIpPacket& packet);

    /** Gets the response for a UDS request from the input queue.
     *
     * @param[in]       ackExpected       ACK needed before diagnostic response
     * @param[out]      response          Response packet from UDS server
     * @param[in]       execReadTimeout   Unless the value is given, readTimeoutMillis is assigned as default
     *
     * @return          boolean
     * @retval          TRUE:             successful
     * @retval          FALSE:            no response received, timeout, or ACK missing
     */
    bool GetResponse(bool ackExpected, DoIpPacket* const response, const uint16_t execReadTimeout = readTimeoutMillis);

public:
    /* Public object data -------------------------------------------*/

    /* Public function declarations ---------------------------------*/
    /** Constructor
     *
     * @return          none
     */
    DiagnosticTester();

    /** Connects to a UDS server.
     *
     * @param[in]       serverAddress     IP address of UDS server
     *
     * @return          boolean
     * @retval          TRUE:             successful
     * @retval          FALSE:            error during connection attempt
     */
    bool Connect(const std::string& serverAddress);

    /** Disconnect from the UDS server*/
    void Disconnect();

    /** Gets the connection state to the UDS server
     *
     * @return          boolean
     * @retval          TRUE:             connected
     * @retval          FALSE:            not connected
     */
    bool IsConnected();

    /** Send routing activation message when the tester tries to connect to ECUs
     *
     * @return          boolean
     * @retval          TRUE:             Respond correct routing activation response
     * @retval          FALSE:            Respond wrong routing activation response
     */
    bool SendRoutingActivationRequest();

    /** Execute UDS service ReadDataByIdentifer
     *
     * @param[in]       did               data identifier
     * @param[out]      result            requested data
     *
     * @return          boolean
     * @retval          TRUE:             successful
     * @retval          FALSE:            error occurred (e.g. Negative Response)
     */
    bool ReadDid(const uint16_t did, std::vector<uint8_t>* const result);

    /** Execute UDS service WriteDataByIdentifer
     *
     * @param[in]       did               data identifier
     * @param[in]       dataRecords       requested data which associated with the data identifier
     *
     * @return          boolean
     * @retval          TRUE:             successful
     * @retval          FALSE:            error occurred (e.g. Negative Response)
     */
    bool WriteDid(const uint16_t did, std::vector<uint8_t> const dataRecords);

    /** Execute UDS service SessionControl
     *
     * @param[in]       sessionType       Diagnostic Session Type to switch to
     *
     * @return          boolean
     * @retval          TRUE:             Diagnostic Session Type changed
     * @retval          FALSE:            error occurred (e.g. Negative Response)
     */
    bool SessionControl(const uint8_t sessionType);

    /** Execute UDS service RoutineService
     *
     * @param[in]       subfunction       Subfunction byte
     * @param[in]       rid               Routine identifier
     * @param[in]       request      parameters for Service Routine
     * @param[out]      result            data returned by Service Routine
     * @param[in]       execReadTimeout   Unless the value is given, readTimeoutMillis is assigned as default
     *
     * @return          boolean
     * @retval          TRUE:             successful
     * @retval          FALSE:            error occurred (e.g. Negative Response)
     */
    bool RoutineService(const uint8_t subfunction,
        const uint16_t rid,
        std::vector<uint8_t>* const request,
        std::vector<uint8_t>* const result,
        const uint16_t execReadTimeout = readTimeoutMillis);

    /** Execute UDS service TesterPresent
     *
     * @param[in]       subfunction       Subfunction byte
     *
     * @return          boolean
     * @retval          TRUE:             successful
     * @retval          FALSE:            error occurred (e.g. Negative Response)
     */
    bool TesterPresent(const uint8_t subfunction);
};

} /* namespace DIAGNOSTICS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */

#endif /* SYSTEM_TEST_INC_DIAGNOSTICTESTER_H_ */
