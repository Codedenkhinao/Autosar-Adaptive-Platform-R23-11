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

#include "do_ip_connection.h"

#include <cstdlib>
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
#include <iterator>
#include <utility>
#include <thread>

#include "ara/log/logger.h"
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "ara/diag/uds_transport/uds_message.h"
using ara::diag::uds_transport::UdsMessage;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "uds_transport/protocol_types_priv.h"
using ara::diag::uds_transport::UdsTransportProtocol;
#include "common/exception/errno_exception.h"
#include "common/exception/io_exception.h"
#include "common/multi_byte_type.h"
#include "do_ip_handler.h"
#include "dcm/conversation/conversation.h"
#include "dcm/conversation/conversation_manager.h"
#include "dcm/connection/do_ip_constants.h"

#include "runtime_dm.h"
#include "dcm/service/processors/did_handler.h"

using namespace ara::log;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{

DoIpConnection::DoIpConnection(int connection_id,
    const struct in_addr remote_addr,
    const struct in_addr local_addr,
    DoIpConnectionManager& connManager,
    conversation::ConversationManager& conversation_manager,
    const boost::property_tree::ptree& config)
    : Connection(connection_id, UdsTransportProtocol::DoIp, conversation_manager)
    , remote_addr_(remote_addr)
    , local_addr_(local_addr)
    , remote_port_(0)
    , local_port_(0)
    , tcp_socket_(-1)
    , dmConfig_(config)
    , entityIdentificationPtr_(std::make_shared<EntityIdentification>())
    , log_(CreateLogger("CONN", "connection context"))
    , connManager_(connManager)
    , aliveCheckTimer_([this](const boost::any& /*ignored*/) { AliveCheckTimeout(); })
{ }

DoIpConnection::DoIpConnection(int connection_id,
    const struct in_addr remote_addr,
    const struct in_addr local_addr,
    const unsigned short remote_port,
    const unsigned short local_port,
    DoIpConnectionManager& connManager,
    conversation::ConversationManager& conversation_manager,
    const boost::property_tree::ptree& config)
    : Connection(connection_id, UdsTransportProtocol::DoIp, conversation_manager)
    , remote_addr_(remote_addr)
    , local_addr_(local_addr)
    , remote_port_(remote_port)
    , local_port_(local_port)
    , tcp_socket_(-1)
    , dmConfig_(config)
    , entityIdentificationPtr_(std::make_shared<EntityIdentification>())
    , log_(CreateLogger("CONN", "connection context"))
    , connManager_(connManager)
    , aliveCheckTimer_([this](const boost::any& /*ignored*/) { AliveCheckTimeout(); })
{ }

DoIpConnection::~DoIpConnection()
{
    this->Cancel();
    if (tcp_handler_thread_.joinable()) {
        // in case port is shutdown elsewhere; ReceiveMessages would detect it and set tcp_socket_ to -1, we would then
        // need to join the thread, otherwise the thread destructor will raise an exception
        tcp_handler_thread_.join();
    }
}

void DoIpConnection::ForwardToConversation(const UdsMessageExt& message)
{
    Connection::Ptr shared_this_ptr{shared_from_this()};
    conversation::Conversation::Ptr conversation
        = conversation_manager_.FindOrCreateConversation(message, shared_this_ptr);
    conversation->HandleMessage(std::move(message));
}

void DoIpConnection::AddTcpSocket(int socket)
{
    // to check if socket already assigned which would mean that another connection is being setup before this one is
    // closed, Cancel would then close and shutdown the socket and join the thread

    // this connection replacement mechanism could make an ongoing conversation respond on the newly created
    // socket and will for sure make it inherit its securityAccess and SessionLevel, therefore:
    // TODO(NA) needs to be revisited if/when security becomes a concern
    this->Cancel();
    {
        std::lock_guard<std::mutex> lock{socket_management_mutex_};
        // We need to take care of:
        // 1- Self-preemption: cannot happen because this function is only called from the TcpHandler
        // 2- Preemption of Cancel / ReceiveMessages:
        //      mutex takes care of consistency of creating the thread and the socket having a valid number
        // 3- Preemption of Cancel when shutdown is requested:
        //      cannot happen because handler is stopped first, which closes TcpHandler thread (see
        //      DoIpConnection::Stop)
        //      which is the only place where this function is called, then connection manager calls Cancel for all
        //      connections
        tcp_socket_ = socket;
        if (tcp_handler_thread_.joinable()) {
            // in case port is shutdown elsewhere; ReceiveMessages would detect it and set tcp_socket_ to -1, we would
            // then need to join the thread before reconstructing it.
            tcp_handler_thread_.join();
        }
        tcpConnectionState_ = DoIpConnectionState::kInitialized;
        tcp_handler_thread_ = std::thread(&DoIpConnection::ReceiveMessages, this);
    }
}

void DoIpConnection::ReceiveMessages()
{
    log_.LogInfo() << "Starting TcpHandler (recv)";

    if (tcp_socket_ < 0) {
        throw std::runtime_error("No Tcp Socket set");
    }

    bool is_socket_open{true};
    while (is_socket_open) {
        // Attempt to read a DoIpPacket. SocketRead* will fall through if is_socket_open is set to false at any point.
        DoIpPacket doip_request_message(DoIpPacket::kNetwork, GetLogicalAddress());

        // Payload size is not known in advance, so read header-only.
        SocketRead(tcp_socket_, doip_request_message, is_socket_open, false);
        if (is_socket_open && doip_request_message.payload_length_ != 0) {
            doip_request_message.SetPayloadLength(doip_request_message.payload_length_, true);
            this->SocketReadPayload(tcp_socket_, doip_request_message, is_socket_open);
        }

        if (!doip_request_message.IsProtocolVersionSupported()
            || !doip_request_message.IsSynchronizationPatternCorrect()) {
            if (is_socket_open) {
                DoIpPacket doip_response_message
                    = doip_request_message.ConstructNack(DoIpNackCodes::kIncorrectPatternFormat);
                SocketWrite(tcp_socket_, doip_response_message, is_socket_open, NULL);
                this->Cancel();
            }
        } else if (is_socket_open) {
            switch (doip_request_message.payload_type_) {
            case DoIpPayloadType::kDiagnosticMessage: {
                // Extract source and tester address from payload
                auto it = doip_request_message.payload_.begin();
                // source and target address are at the beginning of the payload
                std::advance(it, 2 * sizeof(DoIpPacket::AddressType));
                uint16_t source_address{0};
                uint16_t target_address{0};

                SetByte(source_address, doip_request_message.payload_.at(0), 1);
                SetByte(source_address, doip_request_message.payload_.at(1), 0);
                SetByte(target_address, doip_request_message.payload_.at(2), 1);
                SetByte(target_address, doip_request_message.payload_.at(3), 0);

                UdsMessageExt uds_request_message(source_address,  // ECU_ADDRESS
                    target_address,  // TESTER_ADDRESS
                    {it, doip_request_message.payload_.end()});

                // Create and Send DoIp ACK response
                DoIpPacket doip_response_message{doip_request_message.ConstructDiagnosticAck(uds_request_message)};
                SocketWrite(tcp_socket_, doip_response_message, is_socket_open, NULL);

                ForwardToConversation(uds_request_message);
                break;
            }
            case DoIpPayloadType::kRoutingActivationRequest: {
                DoIpPacket doip_response_message = doip_request_message.ConstructRoutingActivationResponse();
                SocketWrite(tcp_socket_, doip_response_message, is_socket_open, NULL);
                tcpConnectionState_ = DoIpConnectionState::kRegistered;
                break;
            }
            case DoIpPayloadType::kAliveCheckResponse: {
                if (aliveCheckTimer_.IsRunning()) {
                    aliveCheckTimer_.Stop();
                }
                aliveCheckPromise_.set_value(true);
                break;
            }
            default: {
                // Create the NACK and a scatter array for sending
                DoIpPacket doip_response_message{
                    doip_request_message.ConstructNack(DoIpNackCodes::kUnknownPayloadType)};
                SocketWrite(tcp_socket_, doip_response_message, is_socket_open, NULL);
            }
            }
        }
    }
    {
        std::lock_guard<std::mutex> lock{socket_management_mutex_};
        tcp_socket_ = -1;
    }
}

void DoIpConnection::SocketReadPayload(int socket, DoIpPacket& doip_packet, bool& is_socket_open)
{
    DoIpPacket::PayloadLength bufferFill(0);
    while ((bufferFill < doip_packet.payload_.size()) && (is_socket_open)) {
        // Blocking read
        ssize_t bytesRead{
            recv(socket, &(doip_packet.payload_.at(bufferFill)), (doip_packet.payload_.size() - bufferFill), 0)};

        if (bytesRead < 0) {
            // Check for error or socket closed
            int current_errno{errno};
            if (DoIpHandler::IsSocketClosed(current_errno)) {
                is_socket_open = false;
            } else {
                throw exception::ErrnoException(errno);
            }

        } else {
            // We read additional data
            bufferFill += bytesRead;
        }
    }
}

void DoIpConnection::Cancel()
{
    if (aliveCheckTimer_.IsRunning()) {
        aliveCheckTimer_.Stop();
    }

    std::unique_lock<std::mutex> lock{socket_management_mutex_};
    if (tcp_socket_ != -1) {
        tcpConnectionState_ = DoIpConnectionState::kListen;
        shutdown(tcp_socket_, SHUT_RDWR);
        close(tcp_socket_);
        lock.unlock();
        tcp_handler_thread_.join();
    }
}

bool DoIpConnection::IsOpenSocketPresent()
{
    std::unique_lock<std::mutex> lock{socket_management_mutex_};
    return (tcp_socket_ >= 0);
}

bool DoIpConnection::Transmit(const UdsMessageExt& message)
{
    if (tcp_socket_ < 0) {
        throw std::runtime_error("Tcp socket invalid");
    }

    // Convert UdsMessage to DoIp Packet
    const auto& payload = message.GetPayload();
    DoIpPacket doip_message{DoIpPacket::kHost, GetLogicalAddress()};
    doip_message.SetProtocolVersion(kSupportedDoIpVersion);
    doip_message.payload_type_ = DoIpPayloadType::kDiagnosticMessage;
    doip_message.SetPayloadLength((2 * sizeof(UdsMessage::Address)) + payload.size());

    doip_message.payload_[0] = GetByte(message.GetSa(), 1);
    doip_message.payload_[1] = GetByte(message.GetSa(), 0);
    doip_message.payload_[2] = GetByte(message.GetTa(), 1);
    doip_message.payload_[3] = GetByte(message.GetTa(), 0);

    memcpy(&doip_message.payload_[2 * sizeof(UdsMessage::Address)], &*(payload.begin()), payload.size());

    // Send DoIp Packet via the Tcp socket
    bool is_socket_open{true};
    SocketWrite(tcp_socket_, doip_message, is_socket_open, nullptr);
    return is_socket_open;
}

void DoIpConnection::HandleUdpMessage(int udp_socket,
    struct sockaddr_in& remote_addr,
    unsigned int bytes_available,
    bool& is_socket_open,
    const unsigned char* doipheader)
{
    if (udp_socket < 0) {
        throw std::runtime_error("Invalid Udp Socket provided");
    } else if (bytes_available < kDoIp_HeaderTotal_length) {
        throw std::runtime_error("Incomplete packet pending in Udp socket");
    }

    // Payload length is calculated by using the DoIpheader
    DoIpPacket doip_message{DoIpPacket::kHost, GetLogicalAddress(), doipheader};
    // Allocate sufficient buffer to capture the whole packet
    doip_message.SetPayloadLength(doip_message.payload_length_);

    SocketRead(udp_socket, doip_message, is_socket_open, true);

    DoIpPacket doip_response_message(DoIpPacket::kHost, GetLogicalAddress());
    doip_response_message.SetProtocolVersion(kSupportedDoIpVersion);
    if (!doip_message.IsProtocolVersionSupported() || !doip_message.IsSynchronizationPatternCorrect()) {
        doip_response_message = doip_message.ConstructNack(DoIpNackCodes::kIncorrectPatternFormat);
    } else if (DoIpPayloadType::kVehicleIdentificationRequest == doip_message.payload_type_) {
        BuildVehicleAnnouncementMessage(udp_socket, doip_response_message);
        std::this_thread::sleep_for(std::chrono::milliseconds(doip::DoIpAnnounceWait()));
    } else if (DoIpPayloadType::kVehicleIdentificationRequestWithEid == doip_message.payload_type_) {
        ByteVector localEid;
        GetEntityIdentification(udp_socket, localEid);

        bool eidsAreEqual{false};
        eidsAreEqual = (doip_message.payload_ == localEid);

        if (eidsAreEqual) {
            BuildVehicleAnnouncementMessage(udp_socket, doip_response_message);
        } else {
            // The Nack might have the wrong nack code, but there is no invalid argument nack code!
            doip_response_message = doip_message.ConstructNack(DoIpNackCodes::kIncorrectPatternFormat);
        }
    } else if (DoIpPayloadType::kVehicleIdentificationRequestWithVin == doip_message.payload_type_) {
        auto localVin = GetVehicleIdentificationNumber();

        bool vinsAreEqual = (doip_message.payload_ == localVin);

        if (vinsAreEqual) {
            BuildVehicleAnnouncementMessage(udp_socket, doip_response_message);
        } else {
            // The Nack might have the wrong nack code, but there is no invalid argument nack code!
            doip_response_message = doip_message.ConstructNack(DoIpNackCodes::kIncorrectPatternFormat);
        }
    } else if (DoIpPayloadType::kDoIpEntityStatusRequest == doip_message.payload_type_) {
        log_.LogInfo() << "Got DoIP entity status request";
        BuildEntityStatusResponseMessage(doip_response_message);
    } else if (DoIpPayloadType::kDiagnosticMessage == doip_message.payload_type_) {
        // Extract source and tester address from payload
        auto it = doip_message.payload_.begin();
        // source and target address are at the beginning of the payload
        std::advance(it, 2 * sizeof(DoIpPacket::AddressType));
        uint16_t source_address{0};
        uint16_t target_address{0};

        SetByte(source_address, doip_message.payload_.at(0), 1);
        SetByte(source_address, doip_message.payload_.at(1), 0);
        SetByte(target_address, doip_message.payload_.at(2), 1);
        SetByte(target_address, doip_message.payload_.at(3), 0);

        UdsMessageExt uds_request_message(source_address,  // ECU_ADDRESS
            target_address,  // TESTER_ADDRESS
            {it, doip_message.payload_.end()});

        ForwardToConversation(uds_request_message);

    } else {
        // TODO(NA): Implement further processing at this point.
        // Create the NACK and a scatter array for sending
        doip_response_message = doip_message.ConstructNack(DoIpNackCodes::kUnknownPayloadType);
    }

    if (is_socket_open) {
        SocketWrite(udp_socket, doip_response_message, is_socket_open, &remote_addr);
    }
}

void DoIpConnection::SocketRead(int socket, DoIpPacket& doip_packet, bool& is_socket_open, bool read_payload)
{
    if (!is_socket_open) {
        return;
    }

    // Ensure packet is in host byteorder
    doip_packet.Ntoh();

    if (!read_payload) {
        // We do not want to read payload, so delete the payload buffer
        doip_packet.SetPayloadLength(0);
    }

    DoIpPacket::PayloadLength expected_payload_length{doip_packet.payload_length_};
    DoIpPacket::ScatterArray scatter_array(doip_packet.GetScatterArray());
    // Use msghdr for scattered read
    struct msghdr message_header = {};
    message_header.msg_name = NULL;
    message_header.msg_namelen = 0;
    message_header.msg_iov = scatter_array.begin();
    message_header.msg_iovlen = scatter_array.size();
    message_header.msg_control = nullptr;
    message_header.msg_controllen = 0;
    message_header.msg_flags = 0;

    // Ensure packet is set to network byteorder
    doip_packet.Hton();
    auto bytesReceived = recvmsg(socket, &message_header, 0);

    if (bytesReceived == 0) {
        is_socket_open = false;
    } else if (bytesReceived < 0) {
        int current_errno{errno};
        if (DoIpHandler::IsSocketClosed(current_errno)) {
            is_socket_open = false;
        } else {
            throw exception::ErrnoException(current_errno);
        }
    }  // Else we received something

    // Convert received packet to host byteorder
    doip_packet.Ntoh();

    if (is_socket_open) {
        // Check what was received

        // Complete Header?
        if (bytesReceived < kDoIp_HeaderTotal_length) {
            throw std::runtime_error("Incomplete DoIp Header received.");
        }

        if (read_payload) {
            if (expected_payload_length != doip_packet.payload_length_) {
                throw std::runtime_error("Read DoIp Packet Payload of unexpected size.");
            } else if (static_cast<unsigned long long>(bytesReceived)
                != kDoIp_HeaderTotal_length + doip_packet.payload_length_) {
                throw std::runtime_error("Read DoIp Packet of unexpected size.");
            }
        } else {
            // May not have read more than the header
            if (bytesReceived > kDoIp_HeaderTotal_length) {
                throw std::runtime_error("Extra Payload bytes read for DoIp Packet.");
            }
        }
    }
}

void DoIpConnection::SocketWrite(int socket,
    DoIpPacket& doip_packet,
    bool& is_socket_open,
    struct sockaddr_in* destination_address)
{
    if ((socket < 0) || !is_socket_open) {
        is_socket_open = false;
        throw std::runtime_error("Invalid Socket provided");
    }

    DoIpPacket::ScatterArray scatter_array(doip_packet.GetScatterArray());

    // Use Message Header for a scattered send
    struct msghdr message_header = {};
    if (destination_address != nullptr) {
        message_header.msg_name = destination_address;
        message_header.msg_namelen = sizeof(*destination_address);
    } else {
        message_header.msg_name = NULL;
        message_header.msg_namelen = 0;
    }
    message_header.msg_iov = scatter_array.begin();
    message_header.msg_iovlen = scatter_array.size();
    message_header.msg_control = nullptr;
    message_header.msg_controllen = 0;
    message_header.msg_flags = 0;

    // Briefly switch DoIpPacket to network byte order
    doip_packet.Hton();
    auto bytesSent = sendmsg(socket, &message_header, 0);
    doip_packet.Ntoh();

    if (bytesSent < 0) {
        // Check for error or socket closed
        int current_errno{errno};
        if (DoIpHandler::IsSocketClosed(current_errno)) {
            is_socket_open = false;
        } else {
            throw exception::ErrnoException{errno};
        }
    } else if (static_cast<unsigned long long>(bytesSent) < doip_packet.payload_length_ + kDoIp_HeaderTotal_length) {
        // Check whether insufficient data was sent
        throw exception::IOException();
    }  // else we are happy.
}

bool DoIpConnection::SendVehicleAnnouncement(int udpDiscoverySocket, struct sockaddr_in& limitedBroadcast) noexcept(
    false)
{
    DoIpPacket vehicleAnnouncementMessage(DoIpPacket::kHost, GetLogicalAddress());
    vehicleAnnouncementMessage.SetProtocolVersion(kSupportedDoIpVersion);

    BuildVehicleAnnouncementMessage(udpDiscoverySocket, vehicleAnnouncementMessage);

    // DoIP 050, ISO13400-2:2012
    auto timesAnnounced = 0;
    auto socketOpen{true};
    do {
        if (timesAnnounced > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(doip::kAnnounceInterval));
        }

        if (socketOpen) {
            try {
                // As SocketWrite is a blocking write, this may be blocked longer than 500ms
                SocketWrite(udpDiscoverySocket, vehicleAnnouncementMessage, socketOpen, &limitedBroadcast);
            } catch (...) {
                socketOpen = false;
                break;
            }
        }

        ++timesAnnounced;
    } while (timesAnnounced < doip::kAnnounceNum);

    if (!socketOpen) {
        log_.LogWarn() << "Vehicle Announcement was not sent correctly";
    }

    return socketOpen;
}

void DoIpConnection::QueryVehicleIdentification() noexcept
{
    // Init with default values as of table 40 of ISO 13400-2:2012
    vehicleIdentificationNumber_ = doip::kDefaultVehicleIdentificationNumber;

    try {
        const auto didIdForVin = dmConfig_.get<uint32_t>("representsVin");

        service::DidHandler::Ptr didHandler = RuntimeDM::GetInstance().GetDCMInterface().GetReadDidHandler(didIdForVin);
        service::DidHandler::ReadDidResult readDidResult = didHandler->HandleReadDid();

        if (readDidResult.error_code == service::DidStatus::kEDidNoError) {
            vehicleIdentificationNumber_ = readDidResult.data_rec;
        }
    } catch (...) {
        log_.LogWarn() << "VIN could not be retrieved, leaving default value";
    }
}

void DoIpConnection::QueryGroupIdentification() noexcept
{
    // Init with default values as of tables 20 an 21 of ISO 13400-2:2012
    gidStatus_.GID = {doip::kDefaultGroupIdentification};
    gidStatus_.furtherActionReq = static_cast<std::uint8_t>(doip::GIDFurtherActions::kNone);
    gidStatus_.syncStatus = static_cast<std::uint8_t>(doip::GIDSyncStatus::kIncomplete);

    // This is any random instance ID of the GID service with ID 0x96a1 (38561), from DoIPGroupIdentification.h
    auto res = Proxy::StartFindService(
        [this](ara::com::ServiceHandleContainer<Proxy::HandleType> handle, ara::com::FindServiceHandle) {
            if (!gidService_ && !handle.empty()) {
                gidService_ = std::make_unique<Proxy>(handle[0]);

                gidService_->GID_status.SetReceiveHandler([this]() { RxDoIPGroupIdentificationNotification(); });
                gidService_->GID_status.Subscribe(1);

                RxDoIPGroupIdentificationNotification();
            }
        },
        ara::com::InstanceIdentifier("SOME/IP:1402"));
    if (!res) {
        log_.LogWarn() << "GID could not be retrieved, leaving default value";
    }
}

void DoIpConnection::RxDoIPGroupIdentificationNotification() noexcept(false)
{
    gidService_->GID_status.GetNewSamples(
        [this](auto newGidStatus) {
            std::lock_guard<std::mutex> lock(gidMutex_);
            gidStatus_.GID = (*newGidStatus).GID;
            gidStatus_.furtherActionReq = (*newGidStatus).furtherActionReq;
            gidStatus_.syncStatus = (*newGidStatus).syncStatus;
        },
        1);
}

ByteVector DoIpConnection::GetVehicleIdentificationNumber() noexcept(false)
{
    QueryVehicleIdentification();

    std::lock_guard<std::mutex> lock(vinMutex_);
    return vehicleIdentificationNumber_;
}

uint16_t DoIpConnection::GetLogicalAddress() noexcept(false)
{
    // Get logical address by config
    return dmConfig_.get<uint16_t>("EcuInstance.diagnosticAddress");
}

bool DoIpConnection::GetEntityIdentification(const int givenSocket, ByteVector& eid) noexcept
{
    bool eidResult = false;

    if (nullptr != entityIdentificationPtr_ && entityIdentificationPtr_) {
        eidResult = entityIdentificationPtr_.get()->GetEntityIdentification(givenSocket, eid);
    }

    return eidResult;
}

ara::diag::GidStatusStruct DoIpConnection::GetGroupIdentification() noexcept(false)
{
    QueryGroupIdentification();

    std::lock_guard<std::mutex> lock(gidMutex_);

    gidStatus_.furtherActionReq = static_cast<std::uint8_t>(doip::GIDFurtherActions::kNone);

    return gidStatus_;
}

void DoIpConnection::BuildVehicleAnnouncementMessage(const int givenSocket, DoIpPacket& vehicleAnnouncementBuffer)
{
    auto vinBuffer = GetVehicleIdentificationNumber();
    vehicleAnnouncementBuffer.payload_.insert(
        vehicleAnnouncementBuffer.payload_.begin(), vinBuffer.begin(), vinBuffer.end());

    uint16_t logicalAddress = GetLogicalAddress();
    vehicleAnnouncementBuffer.payload_.push_back(logicalAddress >> 8);
    vehicleAnnouncementBuffer.payload_.push_back(logicalAddress & 0xff);

    ByteVector eidBuffer;
    GetEntityIdentification(givenSocket, eidBuffer);
    vehicleAnnouncementBuffer.payload_.insert(
        vehicleAnnouncementBuffer.payload_.end(), eidBuffer.begin(), eidBuffer.end());

    auto gid = GetGroupIdentification();
    vehicleAnnouncementBuffer.payload_.insert(vehicleAnnouncementBuffer.payload_.end(), gid.GID.begin(), gid.GID.end());
    vehicleAnnouncementBuffer.payload_.push_back(gid.furtherActionReq);

    vehicleAnnouncementBuffer.SetPayloadLength(vehicleAnnouncementBuffer.payload_.size());
    vehicleAnnouncementBuffer.payload_type_ = DoIpPayloadType::kVehicleAnnouncement;
    vehicleAnnouncementBuffer.Ntoh();
}

void DoIpConnection::BuildEntityStatusResponseMessage(DoIpPacket& doip_response_message)
{
    const auto doIpNodeType = dmConfig_.get<uint8_t>("DoIp.NodeType");
    const auto doIpCurrentlyOpenSockets = connManager_.GetCurrentlyOpenSocketsCount();
    const auto doIpMaxTcpSockets = dmConfig_.get<uint8_t>("DoIp.MaxConcurrentTcpSockets");
    const auto doIpMaxDataSize = dmConfig_.get<uint32_t>("DoIp.MaxDataSize");

    doip_response_message.payload_.push_back(doIpNodeType);
    doip_response_message.payload_.push_back(doIpMaxTcpSockets);
    doip_response_message.payload_.push_back(doIpCurrentlyOpenSockets);
    for (uint8_t index = 0u; index < sizeof(doIpMaxDataSize); index++) {
        doip_response_message.payload_.push_back(static_cast<uint8_t>(doIpMaxDataSize >> (index * 8)));
    }

    doip_response_message.SetPayloadLength(doip_response_message.payload_.size());
    doip_response_message.SetPayloadType(DoIpPayloadType::kDoIpEntityStatusResponse);
    doip_response_message.Ntoh();
}

ara::core::Future<bool> DoIpConnection::PerformAliveCheck()
{
    if (tcp_socket_ < 0) {
        throw std::runtime_error("Tcp socket invalid");
    }

    if (tcpConnectionState_ != DoIpConnectionState::kRegistered) {
        throw std::runtime_error(
            "Invalid connection state. PerformAliveCheck may only be called on "
            "connections that are in the "
            "\"registered\" state");
    }

    if (aliveCheckTimer_.IsRunning()) {
        throw std::runtime_error("Alive Check already running");
    }

    aliveCheckPromise_ = ara::core::Promise<bool>();
    auto result = aliveCheckPromise_.get_future();
    DoIpPacket aliveCheckRequest(DoIpPacket::kHost, GetLogicalAddress());
    aliveCheckRequest.SetProtocolVersion(kSupportedDoIpVersion);
    aliveCheckRequest.SetPayloadLength(0);
    aliveCheckRequest.payload_type_ = DoIpPayloadType::kAliveCheckRequest;

    bool isSocketOpen{true};
    SocketWrite(tcp_socket_, aliveCheckRequest, isSocketOpen, NULL);

    aliveCheckTimer_.StartOnce(doip::kTcpAliveCheckTimeout);

    return result;
}

void DoIpConnection::AliveCheckTimeout()
{
    tcpConnectionState_ = DoIpConnectionState::kFinalize;

    // We first need to call Cancel before notifying the client, because otherwise
    // in the case that the DoIpConnection goes out of scope immediately after the future.get()
    // is called, joining the tcp thread in Cancel() called from the timer thread and  ~DoIpConnection() will compete
    // and in some cases a runtime_exception with "invalid argument" is thrown in the destructor
    Cancel();
    aliveCheckPromise_.set_value(false);
}

DoIpConnectionState DoIpConnection::GetConnectionState() const
{
    return tcpConnectionState_;
}

} /* namespace connection */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
