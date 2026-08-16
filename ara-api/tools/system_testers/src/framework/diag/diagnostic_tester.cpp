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
 * \brief   Test framework for diagnostic services
 * \note    Project: Adaptive Platform Test Applications
 * \ingroup DiagnosticTester
 */

#include "diagnostic_tester.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <cstring>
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
#include <exception>

#include "tester_utils.h"
#include "uds_message.h"
#include "do_ip_packet.h"
#include "diagnostic_test_helper.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DIAGNOSTICS
{

DiagnosticTester::DiagnosticTester()
    : doip_client()
{ }

bool DiagnosticTester::Connect(const std::string& serverAddress)
{

    doip_client.SetMsgCallbackHandler([=](const DoIpPacket& packet) { HandleDoIpPacket(packet); });

    /** Connect to DiagnosticManager */
    if (true != doip_client.Connect(serverAddress)) {
        T_UTILS_PRINT("Failing connect");
        throw std::runtime_error("Failing connect");
        /** Send Routing Activation request */
    } else if (true != SendRoutingActivationRequest()) {
        T_UTILS_PRINT("Routing Activation failed");
        throw std::runtime_error("Routing Activation failed");
    }

    return true;
}

void DiagnosticTester::Disconnect()
{
    doip_client.Disconnect();
}

bool DiagnosticTester::IsConnected()
{
    return doip_client.IsConnected();
}

void DiagnosticTester::HandleDoIpPacket(const DoIpPacket& packet)
{
    std::ostringstream out;
    std::unique_lock<std::mutex> queueLock(dataInputQueueMutex, std::defer_lock);

    T_UTILS_PRINT("HandleDoIpPacket(): Received message type: " + std::to_string(packet.payload_type_));

    out << "HandleDoIpPacket(): Received message (HEX): [";
    for (int i = 0; i < packet.payload_length_; i++) {
        out << std::setw(2) << std::setfill('0') << std::uppercase << std::hex
            << (static_cast<int>(packet.payload_[i]) & 0xFF);
    }
    out << "]";
    T_UTILS_PRINT(out.str());

    queueLock.lock();
    inputQueue.push(packet);
    queueLock.unlock();
    T_UTILS_PRINT("HandleDoIpPacket(): inputQueue.size(): " + std::to_string(inputQueue.size()));
    dataArrivedCondition.notify_all();
}

bool DiagnosticTester::GetResponse(bool ackExpected, DoIpPacket* const response, const uint16_t execReadTimeout)
{
    bool readTimeout = false;
    bool ackReceived = false;
    bool errorOccured = false;
    bool rv = false;

    DoIpPacket serverResponse(DoIpPacket::kHost);

    std::unique_lock<std::mutex> queueLock(dataInputQueueMutex, std::defer_lock);

    while ((false == rv) && (false == readTimeout) && (false == errorOccured)) {
        // acccess the queue
        queueLock.lock();

        if (true == inputQueue.empty()) {
            T_UTILS_PRINT("GetResponse(): Waiting.");
            if (std::cv_status::timeout
                == dataArrivedCondition.wait_for(queueLock, std::chrono::milliseconds(execReadTimeout))) {
                readTimeout = true;
                T_UTILS_PRINT("GetResponse(): Timeout.");
            }
            // else: some data arrived, queue should not be empty anymore
        }

        if (false == inputQueue.empty()) {
            // get data from queue
            serverResponse = inputQueue.front();
            inputQueue.pop();
            queueLock.unlock();

            switch (serverResponse.payload_type_) {
            case DoIpPayloadType::kDiagnosticAck:
                T_UTILS_PRINT("GetResponse(): ACK received.");
                ackReceived = true;
                break;

            case DoIpPayloadType::kDiagnosticNack:
                T_UTILS_PRINT("GetResponse(): NACK received.");
                errorOccured = true;
                break;

            case DoIpPayloadType::kDiagnosticMessage:
                T_UTILS_PRINT("GetResponse(): Diagnostic message received.");
                if (ackExpected && false == ackReceived) {
                    T_UTILS_PRINT("GetResponse(): Diagnostic message received, but ACK missing.");
                    errorOccured = true;
                } else {
                    rv = true;
                    *response = serverResponse;
                }
                break;
            case DoIpPayloadType::kRoutingActivationResponse:
                T_UTILS_PRINT("GetResponse(): Routing Activation Response received.");
                if (ackExpected && false == ackReceived) {
                    T_UTILS_PRINT("GetResponse(): Diagnostic message received, but ACK missing.");
                    errorOccured = true;
                } else {
                    rv = true;
                    *response = serverResponse;
                }
                break;

            default:
                T_UTILS_PRINT("GetResponse(): Unknown payload type!");
            }
        } else {
            // we have waited for data, but queue is still emtpy
            queueLock.unlock();
        }
    }

    return rv;
}

bool DiagnosticTester::SendRoutingActivationRequest()
{
    bool rv = false;
    DoIpPacket doip_request_message(DoIpPacket::kHost);
    UdsMessage udsMessage{udsSourceAddress, udsTargetAddress};
    DoIpPacket serverResponse(DoIpPacket::kHost);

    T_UTILS_PRINT("RoutingActivation(): Sending routing activation");

    setDoipRoutingActivation(
        doip_request_message, udsMessage, DoIpRoutingActivationRequestActivationTypes::kRoutingActivationDefault);

    // clear inputQueue
    std::queue<DoIpPacket>().swap(inputQueue);

    if (true == doip_client.SendMsg(&doip_request_message)) {
        if (true == GetResponse(false, &serverResponse)) {
            if (serverResponse.payload_[4] == 0x10) {
                T_UTILS_PRINT("RoutingActivation(): Routing successfully activated");
                rv = true;
            } else {
                T_UTILS_PRINT("RoutingActivation(): Routing unsuccessfully activated");
            }
        } else {
            T_UTILS_PRINT("RoutingActivation(): Error in GetResponse()");
        }
    } else {
        T_UTILS_PRINT("RoutingActivation(): Error in SendMsg()");
    }

    return rv;
}

bool DiagnosticTester::SessionControl(const uint8_t sessionType)
{
    bool rv = false;
    DoIpPacket doip_request_message(DoIpPacket::kHost);
    UdsMessage udsMessage{udsSourceAddress, udsTargetAddress};
    DoIpPacket serverResponse(DoIpPacket::kHost);

    T_UTILS_PRINT("SessionControl(): Switching to session type " + std::to_string(static_cast<uint8_t>(sessionType)));

    udsMessage.payload_.push_back(UdsServices::kDiagnosticSessionControl);
    udsMessage.payload_.push_back(sessionType);

    setDoipRequestMessage(doip_request_message, udsMessage);

    // clear inputQueue
    std::queue<DoIpPacket>().swap(inputQueue);

    if (true == doip_client.SendMsg(&doip_request_message)) {
        if (true == GetResponse(true, &serverResponse)) {
            if (serverResponse.payload_[4] == UdsServices::kDiagnosticSessionControl + 0x40
                && serverResponse.payload_[5] == sessionType) {
                T_UTILS_PRINT(
                    "SessionControl(): Session changed to type " + std::to_string(static_cast<uint8_t>(sessionType)));
                rv = true;
            } else {
                T_UTILS_PRINT("SessionControl(): Response not as expected!");
            }
        } else {
            T_UTILS_PRINT("SessionControl(): Error in GetResponse()");
        }
    } else {
        T_UTILS_PRINT("SessionControl(): Error in SendMsg()");
    }

    return rv;
}

bool DiagnosticTester::RoutineService(const uint8_t subfunction,
    const uint16_t rid,
    std::vector<uint8_t>* const request,
    std::vector<uint8_t>* const result,
    const uint16_t execReadTimeout)
{
    bool rv = false;
    DoIpPacket doip_request_message(DoIpPacket::kHost);
    UdsMessage udsMessage{udsSourceAddress, udsTargetAddress};
    DoIpPacket serverResponse(DoIpPacket::kHost);
    // offset of UDS payload is sourceAddress + targetAddress
    const uint8_t offset = 2u * sizeof(UdsMessage::AddressType);

    T_UTILS_PRINT("RoutineService(): Subfunction: " + std::to_string(static_cast<uint8_t>(subfunction))
        + " Routine ID: " + std::to_string(static_cast<uint8_t>(rid)));

    if ((nullptr != request) && (nullptr != result)) {
        udsMessage.payload_.push_back(UdsServices::kRoutineService);
        udsMessage.payload_.push_back(subfunction);
        udsMessage.payload_.push_back(GetByte(rid, 1));
        udsMessage.payload_.push_back(GetByte(rid, 0));
        for (int i = 0; i < request->size(); i++) {
            udsMessage.payload_.push_back(request->at(i));
        }

        setDoipRequestMessage(doip_request_message, udsMessage);

        // clear inputQueue
        std::queue<DoIpPacket>().swap(inputQueue);

        if (true == doip_client.SendMsg(&doip_request_message)) {
            if (true == GetResponse(true, &serverResponse, execReadTimeout)) {
                // clear result vector before inserting new data
                result->clear();
                for (int i = offset; i < serverResponse.GetSize(); i++) {
                    result->push_back(serverResponse.payload_[i]);
                }

                // check, if negative response was received
                if (UdsNegativeResponseCode::kServiceNotSupportedInActiveSession == serverResponse.payload_[offset]) {
                    T_UTILS_PRINT("RoutineService(): NegativeResponse received!");
                } else {
                    rv = true;
                }
            } else {
                T_UTILS_PRINT("RoutineService(): Error in GetResponse()");
            }
        } else {
            T_UTILS_PRINT("RoutineService(): Error in SendMsg()");
        }

    } else {
        T_UTILS_PRINT("RoutineService(): Error in function arguments!");
    }

    return rv;
}

bool DiagnosticTester::ReadDid(const uint16_t did, std::vector<uint8_t>* const result)
{
    bool rv = false;

    DoIpPacket doip_request_message(DoIpPacket::kHost);
    UdsMessage udsMessage{udsSourceAddress, udsTargetAddress};
    DoIpPacket serverResponse(DoIpPacket::kHost);
    // offset of UDS payload is sourceAddress + targetAddress
    uint8_t offset = 2u * sizeof(UdsMessage::AddressType);

    T_UTILS_PRINT("ReadDid(): Identifier: " + std::to_string(static_cast<uint8_t>(did)));

    if (nullptr != result) {
        udsMessage.payload_.push_back(UdsServices::kReadDataByIdentifier);
        udsMessage.payload_.push_back(GetByte(did, 1));
        udsMessage.payload_.push_back(GetByte(did, 0));

        setDoipRequestMessage(doip_request_message, udsMessage);

        // clear inputQueue
        std::queue<DoIpPacket>().swap(inputQueue);

        if (true == doip_client.SendMsg(&doip_request_message)) {
            if (true == GetResponse(true, &serverResponse)) {
                // check, if negative response was received
                if (serverResponse.payload_[offset] == 0x7F) {
                    T_UTILS_PRINT("ReadDid(): NegativeResponse received!");
                } else {
                    // also skip SID (1Byte) + Identifier (2Byte) in payload
                    offset += 3u;
                    rv = true;
                }

                // clear result vector before inserting new data
                result->clear();
                for (int i = offset; i < serverResponse.GetSize(); i++) {
                    result->push_back(serverResponse.payload_[i]);
                }
            } else {
                T_UTILS_PRINT("ReadDid(): Error in GetResponse()");
            }
        } else {
            T_UTILS_PRINT("ReadDid(): Error in SendMsg()");
        }

    } else {
        T_UTILS_PRINT("ReadDid(): Error in function arguments!");
    }

    return rv;
}

bool DiagnosticTester::WriteDid(const uint16_t did, std::vector<uint8_t> const dataRecords)
{
    bool rv = false;

    DoIpPacket doip_request_message(DoIpPacket::kHost);
    UdsMessage udsMessage{udsSourceAddress, udsTargetAddress};
    DoIpPacket serverResponse(DoIpPacket::kHost);
    // offset of UDS payload is sourceAddress + targetAddress
    uint8_t offset = 2u * sizeof(UdsMessage::AddressType);
    uint8_t i;

    T_UTILS_PRINT("WriteDid(): Identifier: " + std::to_string(static_cast<uint8_t>(did)));

    udsMessage.payload_.push_back(UdsServices::kWriteDataByIdentifier);
    /* dataIdentifier byte#1..#2 */
    udsMessage.payload_.push_back(GetByte(did, 1));
    udsMessage.payload_.push_back(GetByte(did, 0));

    /** push data records **/
    for (i = 0; i < dataRecords.size(); i++) {
        udsMessage.payload_.push_back(dataRecords[i]);
    }

    setDoipRequestMessage(doip_request_message, udsMessage);

    // clear inputQueue
    std::queue<DoIpPacket>().swap(inputQueue);

    if (true == doip_client.SendMsg(&doip_request_message)) {
        if (true == GetResponse(true, &serverResponse)) {
            // check, if negative response was received
            if (serverResponse.payload_[offset] == 0x7F) {
                T_UTILS_PRINT("WriteDid(): NegativeResponse received!");
            } else if (serverResponse.payload_[offset] == UdsServices::kWriteDataByIdentifier + 0x40) {
                rv = true;
            }

        } else {
            T_UTILS_PRINT("WriteDid(): Error in GetResponse()");
        }
    } else {
        T_UTILS_PRINT("WriteDid(): Error in SendMsg()");
    }
    return rv;
}

bool DiagnosticTester::TesterPresent(const uint8_t subfunction)
{
    bool rv = false;
    DoIpPacket doip_request_message(DoIpPacket::kHost);
    UdsMessage udsMessage{udsSourceAddress, udsTargetAddress};
    DoIpPacket serverResponse(DoIpPacket::kHost);

    // offset of UDS payload is sourceAddress + targetAddress
    const uint8_t offset = 2u * sizeof(UdsMessage::AddressType);

    udsMessage.payload_.push_back(UdsServices::kTesterPresent);
    udsMessage.payload_.push_back(subfunction);

    setDoipRequestMessage(doip_request_message, udsMessage);

    // clear inputQueue
    std::queue<DoIpPacket>().swap(inputQueue);

    if (true == doip_client.SendMsg(&doip_request_message)) {

        // check subfunction
        if (subfunction == TesterPresentSubFunction::ZeroSubFunctionSuppressPosRsp) {
            // don't get response
            T_UTILS_PRINT("TesterPresent(): Subfunction is ZeroSubFunctionSuppressPosRsp");
            rv = true;
        } else if (true == GetResponse(true, &serverResponse)) {
            // check, if negative response was received
            if (UdsNegativeResponseCode::kServiceNotSupportedInActiveSession == serverResponse.payload_[offset]) {
                T_UTILS_PRINT("TesterPresent(): NegativeResponse received!");
                rv = false;
                // check positive response
            } else if (serverResponse.payload_[offset] == UdsServices::kTesterPresent + 0x40) {
                T_UTILS_PRINT("TesterPresent(): PositiveResponse received!");
                rv = true;
            }
        } else {
            T_UTILS_PRINT("TesterPresent(): Error in GetResponse()");
        }
    } else {
        T_UTILS_PRINT("TesterPresent(): Error in SendMsg()");
    }

    return rv;
}

} /* namespace DIAGNOSTICS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */
