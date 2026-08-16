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

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <chrono>
#include <thread>

#include "ara/core/array.h"

#include "boost/property_tree/ptree.hpp"
#include "gmock/gmock.h"
using testing::Eq;
using testing::DoAll;
#include "gtest/gtest.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "ara/diag/uds_transport/uds_message.h"
using ara::diag::uds_transport::UdsMessage;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "common/thread_pool.h"
using ara::diag::common::ThreadPool;
#include "dcm/connection/connection.h"
using ara::diag::dcm::connection::Connection;
#include "connection/do_ip_connection.h"
using ara::diag::dcm::connection::DoIpConnection;
#include "connection/do_ip_connection_manager.h"
using ara::diag::dcm::connection::DoIpConnectionManager;
#include "dcm/connection/entity_identification.h"
using ara::diag::dcm::connection::EntityIdentification;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;
#include "connection/do_ip_connection_state.h"
using ara::diag::dcm::connection::DoIpConnectionState;
#include "connection/do_ip_packet.h"
using ara::diag::dcm::connection::DoIpNackCodes;
using ara::diag::dcm::connection::DoIpPayloadType;
using ara::diag::dcm::connection::DoIpPacket;
using ara::diag::dcm::connection::kSupportedDoIpVersion;
using ara::diag::dcm::connection::kDoIp_HeaderTotal_length;
using ara::diag::dcm::connection::kDoIp_PayloadLength_offset;
#include "connection/do_ip_handler.h"
using ara::diag::dcm::connection::kDoIp_Tcp_maxQueueLength;

#include "common/multi_byte_type.h"
using ara::diag::GetByte;

static bool operator==(const struct in_addr& left, const struct in_addr& right)
{
    return left.s_addr == right.s_addr;
}

namespace
{
const uint16_t kLogicalAddress = 0xAAAA;

class EntityIdentificationMock : public EntityIdentification
{
public:
    using EntityIdentification::EntityIdentification;
    virtual ~EntityIdentificationMock() = default;

    MOCK_METHOD2(GetEntityIdentification, bool(const int, ByteVector&));

    using EntityIdentification::FillBufferWithInvalidValue;
};

class ConversationManagerMock : public ConversationManager
{
public:
    using ConversationManager::ConversationManager;
    virtual ~ConversationManagerMock() = default;
    MOCK_METHOD2(FindOrCreateConversation,
        Conversation::Ptr(const ara::diag::uds_transport::UdsMessageExt&, Connection::Ptr));

    MOCK_METHOD0(GetServiceValidationVector, ServiceValidationVector&());
    MOCK_METHOD0(GetThreadPool, ThreadPool&());
};

class GenericDoIpConnectionMock : public DoIpConnection
{
public:
    typedef std::shared_ptr<GenericDoIpConnectionMock> Ptr;
    using DoIpConnection::DoIpConnection;
    virtual ~GenericDoIpConnectionMock() = default;

    MOCK_METHOD0(GetVehicleIdentificationNumber, ByteVector());
    MOCK_METHOD0(GetGroupIdentification, ara::diag::GidStatusStruct());
    MOCK_METHOD0(AliveCheckTimeout, void());

    using DoIpConnection::SocketReadPayload;
    using DoIpConnection::SocketWrite;

    // Use this to call AliveCheckTimeout() defined in DoIpConnection.
    void ConnectionAliveCheckTimeout()
    {
        return DoIpConnection::AliveCheckTimeout();
    }

    auto& TcpSocket()
    {
        return tcp_socket_;
    }

    template <class T>
    void ForceEntityIdentification(T& eid)
    {
        entityIdentificationPtr_ = eid;
    }
};

struct DoIpConnectionBaseTest : ara::diag::internal::test::DiagBaseTest
{ };

class DoIpConnectionFixture : public DoIpConnectionBaseTest
{
public:
    DoIpConnectionFixture()
        : config_{StringToPropertyTree(R"..({
            "Conversation": {
              "WorkerThreads": 0,
              "cmwDiagStatusSvcInstId": 100,
              "p2Timings": [{
                "Session": 1,
                "timing": {
                  "p2": 50,
                  "p2_star": 100
                }
              }]
            },
            "DoIp": {
              "NodeType": 1,
              "MaxConcurrentTcpSockets": 3,
              "MaxDataSize": 4294967295
            },
            "EcuInstance": {
              "diagnosticAddress": 48059
            },
            "ServiceProcessors": [
              {
                "SID": 16,
                "class": "builtin_SessionControl"
              },
              {
                "SID": 34,
                "class": "builtin_ReadDid",
                "allowedSessions": [ 1, 2, 3 ],
                "multiplexer": [
                  {
                    "id": 1,
                    "cmwServiceId": 26891,
                    "cmwServiceInstanceId": 1402
                  },
                  {
                    "id": 2,
                    "cmwServiceId": 26891,
                    "cmwServiceInstanceId": 1402
                  },
                  {
                    "id": 3,
                    "cmwServiceId": 12879,
                    "cmwServiceInstanceId": 1402
                  }
                ]
              },
              {
                "SID": 46,
                "class": "builtin_WriteDid",
                "allowedSessions": [ 1, 2, 3 ],
                "multiplexer": [
                  {
                    "id": 1,
                    "cmwServiceId": 26891,
                    "cmwServiceInstanceId": 1402
                  },
                  {
                    "id": 2,
                    "cmwServiceId": 26891,
                    "cmwServiceInstanceId": 1402
                  }
                ]
              },
              {
                "SID": 49,
                "class": "builtin_RoutineService",
                "allowedSessions": [ 2, 3 ],
                "multiplexer": [
                  {
                    "id": 512,
                    "cmwServiceId": 35679,
                    "cmwServiceInstanceId": 1402
                  },
                  {
                    "id": 513,
                    "cmwServiceId": 15347,
                    "cmwServiceInstanceId": 1401
                  }
                ]
              },
              {
                "SID": 62,
                "class": "builtin_TesterPresent"
              }
            ],
            "representsVin": 1
          })..")}
        , conversation_manager_(std::make_shared<::ConversationManagerMock>(config_.get_child({"Conversation"})))
        , connectionManager_(*conversation_manager_, config_)
        , connection_(std::make_shared<GenericDoIpConnectionMock>(1,
              client_addr_,
              server_addr_,
              connectionManager_,
              *conversation_manager_,
              config_))
        , eid_(std::make_shared<EntityIdentificationMock>())
    {
        connection_->ForceEntityIdentification(eid_);
    }
    ~DoIpConnectionFixture() = default;

    boost::property_tree::ptree config_;
    std::shared_ptr<::ConversationManagerMock> conversation_manager_;
    DoIpConnectionManager connectionManager_;
    // Server IP
    struct in_addr server_addr_
    {
        0x0100007F
    };  // 127.0.0.1
    // Client IP
    struct in_addr client_addr_
    {
        0x0200007F
    };  // 127.0.0.2
    GenericDoIpConnectionMock::Ptr connection_;
    std::shared_ptr<EntityIdentificationMock> eid_;
};

class DoIpConnectionFixture_WithSocket : public DoIpConnectionFixture
{
public:
    using DoIpConnectionFixture::DoIpConnectionFixture;
    virtual ~DoIpConnectionFixture_WithSocket() = default;

    int server_listen_socket_{-1};
    int server_socket_{-1};
    int client_socket_{-1};
    struct sockaddr_in client_sockaddr_
    { };

    unsigned short server_port_{13404};

    std::thread accept_thread_;

    ByteVector expectedVin_{'A', 'd', 'a', 'p', 't', 'i', 'v', 'e', 'A', 'u', 't', 'o', 's', 'a', 'r', 'D', 'M'};
    ByteVector expectedEid_{0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC};
    ara::diag::GidStatusStruct expectedGid_{{0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD}, 0x00, 0x10};
    ara::core::Array<unsigned char, 39> expectedBuffer_{{
        0x02,
        0xFD,
        0x00,
        0x04,
        0x00,
        0x00,
        0x00,
        0x20,  // DoIpPacket stuff
        'A',
        'd',
        'a',
        'p',
        't',
        'i',
        'v',
        'e',
        'A',
        'u',
        't',
        'o',
        's',
        'a',
        'r',
        'D',
        'M',  // VIN
        0xBB,
        0xBB,  // Logical Address
        0xCC,
        0xCC,
        0xCC,
        0xCC,
        0xCC,
        0xCC,  // EID
        0xDD,
        0xDD,
        0xDD,
        0xDD,
        0xDD,
        0xDD  // GID
    }};
    ara::core::Array<unsigned char, 9> expectedErrorBuffer_{{
        0x02,
        0xFD,
        0x00,
        0x00,
        0x00,
        0x00,
        0x00,
        0x01,  // DoIpPacket stuff
        0x00  // NACK
    }};

    /**
     * \brief Thread entry point to accept on the server_listen_socket_
     */
    void AcceptThread()
    {
        socklen_t length = sizeof(sockaddr_in);
        server_socket_ = accept(server_listen_socket_, reinterpret_cast<sockaddr*>(&client_sockaddr_), &length);
        ASSERT_NE(-1, server_socket_);
        client_addr_ = client_sockaddr_.sin_addr;
    }

    void SetupListenSocket()
    {
        server_listen_socket_ = socket(AF_INET, SOCK_STREAM, 0);
        ASSERT_NE(-1, server_listen_socket_);

        {
            int optVal{1};
            ASSERT_EQ(0, setsockopt(server_listen_socket_, SOL_SOCKET, SO_REUSEADDR, &optVal, sizeof(int)));
        }

        struct sockaddr_in tcp_sockaddr;

        tcp_sockaddr.sin_family = AF_INET;
        tcp_sockaddr.sin_port = htons(server_port_);
        tcp_sockaddr.sin_addr = server_addr_;
        memset(&tcp_sockaddr.sin_zero, 0, 8);

        ASSERT_EQ(
            0, bind(server_listen_socket_, reinterpret_cast<sockaddr*>(&tcp_sockaddr), sizeof(struct sockaddr_in)))
            << "Errno: " << strerror(errno);

        // Accept on the Tcp socket
        ASSERT_EQ(0, listen(server_listen_socket_, kDoIp_Tcp_maxQueueLength));
    }

    void ConnectClientSocket()
    {
        client_socket_ = socket(AF_INET, SOCK_STREAM, 0);
        ASSERT_NE(-1, client_socket_);

        struct sockaddr_in tcp_sockaddr;

        tcp_sockaddr.sin_family = AF_INET;
        tcp_sockaddr.sin_port = htons(server_port_);
        tcp_sockaddr.sin_addr = server_addr_;
        memset(&tcp_sockaddr.sin_zero, 0, 8);

        ASSERT_EQ(0, connect(client_socket_, reinterpret_cast<sockaddr*>(&tcp_sockaddr), sizeof(struct sockaddr_in)));
    }

    void SetUp()
    {
        // Prepare server_listen_socket_;
        SetupListenSocket();

        ConnectTcpSocket();
    }

    void ConnectTcpSocket()
    {
        // Spawn a separate thread to call accept()
        accept_thread_ = std::thread(&DoIpConnectionFixture_WithSocket::AcceptThread, this);

        // Connect Client socket here
        ConnectClientSocket();

        // Wait for accept() to terminate
        accept_thread_.join();
    }

    void TearDown()
    {
        shutdown(server_listen_socket_, SHUT_RDWR);
        shutdown(server_socket_, SHUT_RDWR);
        shutdown(client_socket_, SHUT_RDWR);
        close(server_listen_socket_);
        close(server_socket_);
        close(client_socket_);
    }
};

class SendVehicleAnnouncementDoIpConnectionMock : public DoIpConnection
{
public:
    typedef std::shared_ptr<SendVehicleAnnouncementDoIpConnectionMock> Ptr;
    SendVehicleAnnouncementDoIpConnectionMock(int connectionID,
        const struct in_addr remote_addr,
        const struct in_addr local_addr,
        DoIpConnectionManager& connManager,
        ConversationManager& conversation_manager,
        const boost::property_tree::ptree& config)
        : DoIpConnection(connectionID, remote_addr, local_addr, connManager, conversation_manager, config)
    { }
    virtual ~SendVehicleAnnouncementDoIpConnectionMock() = default;

    MOCK_METHOD2(BuildVehicleAnnouncementMessage, void(const int, DoIpPacket&));

    template <class T>
    void ForceEntityIdentification(T& eid)
    {
        entityIdentificationPtr_ = eid;
    }
};

class SendVehicleAnnouncement_Fixture : public DoIpConnectionFixture_WithSocket
{
public:
    SendVehicleAnnouncementDoIpConnectionMock::Ptr connection_;

    SendVehicleAnnouncement_Fixture()
        : DoIpConnectionFixture_WithSocket()
        , connection_(std::make_shared<SendVehicleAnnouncementDoIpConnectionMock>(1,
              client_addr_,
              server_addr_,
              connectionManager_,
              *conversation_manager_,
              config_))
    {
        connection_->ForceEntityIdentification(eid_);
    }
    virtual ~SendVehicleAnnouncement_Fixture() = default;
};

auto SendAliveCheckResponse(int socket)
{
    DoIpPacket doIpResponseMessage{DoIpPacket::kHost, kLogicalAddress};
    doIpResponseMessage.SetProtocolVersion(kSupportedDoIpVersion);
    doIpResponseMessage.SetPayloadLength(0);
    doIpResponseMessage.payload_type_ = DoIpPayloadType::kAliveCheckResponse;

    auto scatterArray = doIpResponseMessage.GetScatterArray();

    struct msghdr messageHeader;
    messageHeader.msg_name = nullptr;
    messageHeader.msg_namelen = 0;
    messageHeader.msg_iov = scatterArray.begin();
    messageHeader.msg_iovlen = scatterArray.size();
    messageHeader.msg_control = nullptr;
    messageHeader.msg_controllen = 0;
    messageHeader.msg_flags = 0;

    doIpResponseMessage.Hton();
    return sendmsg(socket, &messageHeader, 0);
}
}  // namespace

TEST_F(DoIpConnectionFixture, GetAddress)
{
    EXPECT_EQ(client_addr_, connection_->GetRemoteAddr());
    EXPECT_EQ(server_addr_, connection_->GetLocalAddr());
}

TEST_F(DoIpConnectionFixture, Cancel_No_Start)
{
    EXPECT_NO_THROW(connection_->Cancel());
}

TEST_F(DoIpConnectionFixture, Accept_No_Socket)
{
    EXPECT_THROW(connection_->ReceiveMessages(), std::runtime_error);
}

TEST_F(DoIpConnectionFixture_WithSocket, ReopenSocket)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
    shutdown(client_socket_, SHUT_RDWR);
    close(client_socket_);
    ConnectTcpSocket();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
}

TEST_F(DoIpConnectionFixture_WithSocket, AddTcpSocket)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
    EXPECT_NO_THROW(connection_->Cancel());
}

TEST_F(DoIpConnectionFixture_WithSocket, AddTcpSocket_Duplicate)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
    EXPECT_EQ(connection_->TcpSocket(), server_socket_);
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_ + 1));
    EXPECT_EQ(connection_->TcpSocket(), server_socket_ + 1);
    EXPECT_EQ(shutdown(server_socket_, SHUT_RDWR), -1);
    EXPECT_EQ(errno, EBADF);
    EXPECT_NO_THROW(connection_->Cancel());
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpResponse_Generic)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));

    // Send packet to Connection object
    DoIpPacket doip_response_message{DoIpPacket::kHost, kLogicalAddress};

    {
        doip_response_message.SetProtocolVersion(0x02);
        doip_response_message.SetPayloadLength(1);
        doip_response_message.payload_[0] = 1;

        auto scatter_array = doip_response_message.GetScatterArray();

        struct msghdr messageHeader;
        messageHeader.msg_name = nullptr;
        messageHeader.msg_namelen = 0;
        messageHeader.msg_iov = scatter_array.begin();
        messageHeader.msg_iovlen = scatter_array.size();
        messageHeader.msg_control = nullptr;
        messageHeader.msg_controllen = 0;
        messageHeader.msg_flags = 0;

        doip_response_message.Hton();
        EXPECT_NE(-1, sendmsg(client_socket_, &messageHeader, 0));
        doip_response_message.Ntoh();
    }

    // Read a response back. Buffer is header + 1 payload byte
    {
        const int bufSize = 9;
        ara::core::Array<unsigned char, bufSize> buffer;
        EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));
        EXPECT_THAT(buffer,
            ::testing::ElementsAre(
                0x02, 0xFD, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, static_cast<char>(DoIpNackCodes::kUnknownPayloadType)));
    }

    EXPECT_NO_THROW(connection_->Cancel());
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpResponse_RoutingActivation)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
    // Send packet to Connection object
    DoIpPacket doip_request_message{DoIpPacket::kHost, connection_->GetLogicalAddress()};

    doip_request_message.SetProtocolVersion(0x02);
    doip_request_message.payload_type_ = DoIpPayloadType::kRoutingActivationRequest;
    doip_request_message.SetPayloadLength(5);
    doip_request_message.payload_.at(0) = 0;
    doip_request_message.payload_.at(1) = 0;
    doip_request_message.payload_.at(2) = 0;
    doip_request_message.payload_.at(3) = 0;
    doip_request_message.payload_.at(4) = 0;

    auto scatter_array = doip_request_message.GetScatterArray();

    struct msghdr messageHeader;
    messageHeader.msg_name = nullptr;
    messageHeader.msg_namelen = 0;
    messageHeader.msg_iov = scatter_array.begin();
    messageHeader.msg_iovlen = scatter_array.size();
    messageHeader.msg_control = nullptr;
    messageHeader.msg_controllen = 0;
    messageHeader.msg_flags = 0;

    doip_request_message.Hton();
    EXPECT_NE(-1, sendmsg(client_socket_, &messageHeader, 0));
    doip_request_message.Ntoh();

    // Read the response back.
    const int bufSize = 17;
    ara::core::Array<unsigned char, bufSize> buffer{0};
    ara::core::Array<unsigned char, bufSize> expected_buffer{
        {0x02, 0xFD, 0x00, 0x06, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0xBB, 0xBB, 0x10, 0x00, 0x00, 0x00, 0x00}};
    EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));
    EXPECT_THAT(buffer, ::testing::ElementsAreArray(expected_buffer));

    EXPECT_NO_THROW(connection_->Cancel());
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpResponse_VehicleIdentificationRequest)
{
    // Send packet to Connection object
    DoIpPacket doip_request_message{DoIpPacket::kHost, kLogicalAddress};

    doip_request_message.SetPayloadLength(0);
    doip_request_message.SetProtocolVersion(0x02);
    doip_request_message.payload_type_ = DoIpPayloadType::kVehicleIdentificationRequest;

    auto scatter_array = doip_request_message.GetScatterArray();

    struct msghdr messageHeader;
    messageHeader.msg_name = nullptr;
    messageHeader.msg_namelen = 0;
    messageHeader.msg_iov = scatter_array.begin();
    messageHeader.msg_iovlen = scatter_array.size();
    messageHeader.msg_control = nullptr;
    messageHeader.msg_controllen = 0;
    messageHeader.msg_flags = 0;

    doip_request_message.Hton();
    EXPECT_NE(-1, sendmsg(client_socket_, &messageHeader, 0));
    doip_request_message.Ntoh();

    bool is_socket_open = true;

    EXPECT_CALL(*connection_, GetVehicleIdentificationNumber()).WillOnce(testing::Return(expectedVin_));

    EXPECT_CALL(*eid_, GetEntityIdentification(testing::_, testing::_))
        .WillOnce(DoAll(testing::SetArgReferee<1>(expectedEid_), testing::Return(true)));

    EXPECT_CALL(*connection_, GetGroupIdentification()).WillOnce(testing::Return(expectedGid_));

    unsigned char doipheader[kDoIp_HeaderTotal_length]{0};
    *(reinterpret_cast<unsigned int*>(doipheader + kDoIp_PayloadLength_offset))
        = ntohl(doip_request_message.payload_length_);

    EXPECT_NO_THROW(connection_->HandleUdpMessage(server_socket_,
        client_sockaddr_,
        kDoIp_HeaderTotal_length + doip_request_message.payload_length_,
        is_socket_open,
        doipheader));
    EXPECT_TRUE(is_socket_open);

    // Read the response back.
    const int bufSize = 39;
    ara::core::Array<char, bufSize> buffer{0};

    EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));
    EXPECT_THAT(buffer, ::testing::ElementsAreArray(expectedBuffer_));
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpResponse_VehicleIdentificationRequestWithEID)
{
    // ARRANGE //

    // Prepare mocked function calls
    EXPECT_CALL(*connection_, GetVehicleIdentificationNumber()).WillOnce(testing::Return(expectedVin_));
    EXPECT_CALL(*eid_, GetEntityIdentification(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(DoAll(testing::SetArgReferee<1>(expectedEid_), testing::Return(true)));
    EXPECT_CALL(*connection_, GetGroupIdentification()).WillOnce(testing::Return(expectedGid_));

    DoIpPacket doIpRequestMessage{DoIpPacket::kHost, connection_->GetLogicalAddress()};

    doIpRequestMessage.SetProtocolVersion(0x02);
    doIpRequestMessage.payload_type_ = DoIpPayloadType::kVehicleIdentificationRequestWithEid;

    doIpRequestMessage.SetPayloadLength(6);
    std::copy(expectedEid_.begin(), expectedEid_.end(), doIpRequestMessage.payload_.begin());

    auto scatterArray = doIpRequestMessage.GetScatterArray();

    struct msghdr messageHeader;
    messageHeader.msg_name = nullptr;
    messageHeader.msg_namelen = 0;
    messageHeader.msg_iov = scatterArray.begin();
    messageHeader.msg_iovlen = scatterArray.size();
    messageHeader.msg_control = nullptr;
    messageHeader.msg_controllen = 0;
    messageHeader.msg_flags = 0;

    doIpRequestMessage.Hton();
    EXPECT_NE(-1, sendmsg(client_socket_, &messageHeader, 0));
    doIpRequestMessage.Ntoh();

    bool isSocketOpen = true;

    unsigned char doipheader[kDoIp_HeaderTotal_length]{0};
    *(reinterpret_cast<unsigned int*>(doipheader + kDoIp_PayloadLength_offset))
        = ntohl(doIpRequestMessage.payload_length_);

    // ACT //
    EXPECT_NO_THROW(connection_->HandleUdpMessage(server_socket_,
        client_sockaddr_,
        kDoIp_HeaderTotal_length + doIpRequestMessage.payload_length_,
        isSocketOpen,
        doipheader));

    // ASSERT //
    EXPECT_TRUE(isSocketOpen);

    // Read the response back.
    const int bufSize = 39;
    ara::core::Array<char, bufSize> buffer{0};

    EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));
    EXPECT_THAT(buffer, ::testing::ElementsAreArray(expectedBuffer_));
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpResponse_VehicleIdentificationRequestWithWrongEID)
{
    // ARRANGE //

    // Prepare mocked function calls
    EXPECT_CALL(*eid_, GetEntityIdentification(testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(DoAll(testing::SetArgReferee<1>(expectedEid_), testing::Return(true)));

    DoIpPacket doIpRequestMessage{DoIpPacket::kHost, connection_->GetLogicalAddress()};

    doIpRequestMessage.SetProtocolVersion(0x02);
    doIpRequestMessage.payload_type_ = DoIpPayloadType::kVehicleIdentificationRequestWithEid;

    doIpRequestMessage.SetPayloadLength(6);
    std::fill(doIpRequestMessage.payload_.begin(), doIpRequestMessage.payload_.end(), 42);

    auto scatterArray = doIpRequestMessage.GetScatterArray();

    struct msghdr messageHeader;
    messageHeader.msg_name = nullptr;
    messageHeader.msg_namelen = 0;
    messageHeader.msg_iov = scatterArray.begin();
    messageHeader.msg_iovlen = scatterArray.size();
    messageHeader.msg_control = nullptr;
    messageHeader.msg_controllen = 0;
    messageHeader.msg_flags = 0;

    doIpRequestMessage.Hton();
    EXPECT_NE(-1, sendmsg(client_socket_, &messageHeader, 0));
    doIpRequestMessage.Ntoh();

    bool isSocketOpen = true;

    unsigned char doipheader[kDoIp_HeaderTotal_length]{0};
    *(reinterpret_cast<unsigned int*>(doipheader + kDoIp_PayloadLength_offset))
        = ntohl(doIpRequestMessage.payload_length_);

    // ACT //
    EXPECT_NO_THROW(connection_->HandleUdpMessage(server_socket_,
        client_sockaddr_,
        kDoIp_HeaderTotal_length + doIpRequestMessage.payload_length_,
        isSocketOpen,
        doipheader));

    // ASSERT //
    EXPECT_TRUE(isSocketOpen);

    // Read the response back.
    const int bufSize = 9;
    ara::core::Array<char, bufSize> buffer{0};

    EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));
    EXPECT_THAT(buffer, ::testing::ElementsAreArray(expectedErrorBuffer_));
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpResponse_VehicleIdentificationRequestWithVIN)
{
    // ARRANGE //

    // Prepare mocked function calls
    EXPECT_CALL(*connection_, GetVehicleIdentificationNumber()).Times(2).WillRepeatedly(testing::Return(expectedVin_));
    EXPECT_CALL(*eid_, GetEntityIdentification(testing::_, testing::_))
        .WillOnce(DoAll(testing::SetArgReferee<1>(expectedEid_), testing::Return(true)));
    EXPECT_CALL(*connection_, GetGroupIdentification()).WillOnce(testing::Return(expectedGid_));

    // Send packet with a payload (VIN) of "VINRECEIVEDFROMME" to the connection_ object
    DoIpPacket doIpRequestMessage{DoIpPacket::kHost, connection_->GetLogicalAddress()};

    doIpRequestMessage.SetProtocolVersion(0x02);
    doIpRequestMessage.payload_type_ = DoIpPayloadType::kVehicleIdentificationRequestWithVin;

    doIpRequestMessage.SetPayloadLength(17);
    std::copy(expectedVin_.begin(), expectedVin_.end(), doIpRequestMessage.payload_.begin());

    auto scatterArray = doIpRequestMessage.GetScatterArray();

    struct msghdr messageHeader;
    messageHeader.msg_name = nullptr;
    messageHeader.msg_namelen = 0;
    messageHeader.msg_iov = scatterArray.begin();
    messageHeader.msg_iovlen = scatterArray.size();
    messageHeader.msg_control = nullptr;
    messageHeader.msg_controllen = 0;
    messageHeader.msg_flags = 0;

    doIpRequestMessage.Hton();
    EXPECT_NE(-1, sendmsg(client_socket_, &messageHeader, 0));
    doIpRequestMessage.Ntoh();

    bool isSocketOpen = true;

    unsigned char doipheader[kDoIp_HeaderTotal_length]{0};
    *(reinterpret_cast<unsigned int*>(doipheader + kDoIp_PayloadLength_offset))
        = ntohl(doIpRequestMessage.payload_length_);

    // ACT //
    EXPECT_NO_THROW(connection_->HandleUdpMessage(server_socket_,
        client_sockaddr_,
        kDoIp_HeaderTotal_length + doIpRequestMessage.payload_length_,
        isSocketOpen,
        doipheader));

    // ASSERT //
    EXPECT_TRUE(isSocketOpen);

    // Read the response back.
    const int bufSize = 39;
    ara::core::Array<char, bufSize> buffer{0};

    EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));
    EXPECT_THAT(buffer, ::testing::ElementsAreArray(expectedBuffer_));
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpResponse_VehicleIdentificationRequestWithWrongVIN)
{
    // ARRANGE //

    // Prepare mocked function calls
    EXPECT_CALL(*connection_, GetVehicleIdentificationNumber()).Times(1).WillRepeatedly(testing::Return(expectedVin_));

    DoIpPacket doIpRequestMessage{DoIpPacket::kHost, connection_->GetLogicalAddress()};

    doIpRequestMessage.SetProtocolVersion(0x02);
    doIpRequestMessage.payload_type_ = DoIpPayloadType::kVehicleIdentificationRequestWithVin;

    doIpRequestMessage.SetPayloadLength(17);
    std::fill(doIpRequestMessage.payload_.begin(), doIpRequestMessage.payload_.end(), 42);

    auto scatterArray = doIpRequestMessage.GetScatterArray();

    struct msghdr messageHeader;
    messageHeader.msg_name = nullptr;
    messageHeader.msg_namelen = 0;
    messageHeader.msg_iov = scatterArray.begin();
    messageHeader.msg_iovlen = scatterArray.size();
    messageHeader.msg_control = nullptr;
    messageHeader.msg_controllen = 0;
    messageHeader.msg_flags = 0;

    doIpRequestMessage.Hton();
    EXPECT_NE(-1, sendmsg(client_socket_, &messageHeader, 0));
    doIpRequestMessage.Ntoh();

    bool isSocketOpen = true;

    unsigned char doipheader[kDoIp_HeaderTotal_length]{0};
    *(reinterpret_cast<unsigned int*>(doipheader + kDoIp_PayloadLength_offset))
        = ntohl(doIpRequestMessage.payload_length_);

    // ACT //
    EXPECT_NO_THROW(connection_->HandleUdpMessage(server_socket_,
        client_sockaddr_,
        kDoIp_HeaderTotal_length + doIpRequestMessage.payload_length_,
        isSocketOpen,
        doipheader));

    // ASSERT //
    EXPECT_TRUE(isSocketOpen);

    // Read the response back.
    const int bufSize = 9;
    ara::core::Array<char, bufSize> buffer{0};

    EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));
    EXPECT_THAT(buffer, ::testing::ElementsAreArray(expectedErrorBuffer_));
}

TEST_F(DoIpConnectionFixture_WithSocket, SendVehicleAnnouncementCorrectly)
{
    EXPECT_CALL(*connection_, GetVehicleIdentificationNumber()).WillOnce(testing::Return(expectedVin_));

    EXPECT_CALL(*eid_, GetEntityIdentification(testing::_, testing::_))
        .WillOnce(DoAll(testing::SetArgReferee<1>(expectedEid_), testing::Return(true)));

    EXPECT_CALL(*connection_, GetGroupIdentification()).WillOnce(testing::Return(expectedGid_));

    bool actual = false;

    EXPECT_NO_THROW(actual = connection_->SendVehicleAnnouncement(server_socket_, client_sockaddr_));
    EXPECT_TRUE(actual);

    // Read the response back.
    const int bufSize = 39;
    ara::core::Array<char, bufSize> buffer{0};
    EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));
    EXPECT_THAT(buffer, ::testing::ElementsAreArray(expectedBuffer_));
}

class TestThreadPool : public ThreadPool
{
public:
    using ThreadPool::ThreadPool;
    virtual ~TestThreadPool() = default;

    using ThreadPool::WorkOne;
};

TEST_F(DoIpConnectionFixture_WithSocket, TcpResponse_Diagnostics)
{
    TestThreadPool pool{0};

    auto conversation = std::make_shared<Conversation>(conversation_manager_, connection_, 0, 0, 0);
    EXPECT_CALL(*conversation_manager_, FindOrCreateConversation(::testing::_, ::testing::_))
        .Times(1)
        .WillRepeatedly(::testing::Return(conversation));
    EXPECT_CALL(*conversation_manager_, GetThreadPool()).Times(1).WillRepeatedly(::testing::ReturnRef(pool));

    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));

    // Send packet to Connection object
    DoIpPacket doip_response_message{DoIpPacket::kHost, kLogicalAddress};
    {
        const ByteVector payload{UdsServices::kDiagnosticSessionControl};
        const UdsMessageExt udsMessage{1, 0x800E, payload};

        doip_response_message.SetProtocolVersion(0x02);
        doip_response_message.payload_type_ = DoIpPayloadType::kDiagnosticMessage;
        doip_response_message.SetPayloadLength((2 * sizeof(UdsMessage::Address)) + payload.size());
        doip_response_message.payload_[0] = GetByte(udsMessage.GetSa(), 0);
        doip_response_message.payload_[1] = GetByte(udsMessage.GetSa(), 1);
        doip_response_message.payload_[2] = GetByte(udsMessage.GetTa(), 0);
        doip_response_message.payload_[3] = GetByte(udsMessage.GetTa(), 1);
        memcpy(&doip_response_message.payload_[2 * sizeof(UdsMessage::Address)], &*(payload.begin()), payload.size());

        auto scatter_array = doip_response_message.GetScatterArray();

        struct msghdr messageHeader;
        messageHeader.msg_name = nullptr;
        messageHeader.msg_namelen = 0;
        messageHeader.msg_iov = scatter_array.begin();
        messageHeader.msg_iovlen = scatter_array.size();
        messageHeader.msg_control = nullptr;
        messageHeader.msg_controllen = 0;
        messageHeader.msg_flags = 0;

        doip_response_message.Hton();
        EXPECT_NE(-1, sendmsg(client_socket_, &messageHeader, 0));
        doip_response_message.Ntoh();
    }
    // Read the Diagnostic positive acknowledgement
    {
        const int bufSize = 13;
        ara::core::Array<unsigned char, bufSize> buffer;
        EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));
        ara::core::Array<unsigned char, bufSize> expected_buffer
            = {0x02, 0xFD, 0x80, 0x02, 0x00, 0x00, 0x00, 0x05, 0x0E, 0x80, 0x01, 0x00, 0x0};
        EXPECT_THAT(buffer, ::testing::ElementsAreArray(expected_buffer));
    }

    ConversationManager::ServiceValidationVector manufacturer_indication_dispatch_list;

    EXPECT_CALL(*conversation_manager_, GetServiceValidationVector())
        .Times(2)
        .WillRepeatedly(::testing::ReturnRef(manufacturer_indication_dispatch_list));

    // Execute the current WorkUnit from the Threadpool
    EXPECT_NO_THROW(pool.WorkOne());

    // Read the actual response
    {
        const int bufSize = 15;
        ara::core::Array<unsigned char, bufSize> buffer;
        EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));
        ara::core::Array<unsigned char, bufSize> expected_buffer
            = {0x02, 0xFD, 0x80, 0x01, 0x00, 0x00, 0x00, 0x07, 0x0E, 0x80, 0x01, 0x00, 0x7F, 0x10, 0x11};
        EXPECT_THAT(buffer, ::testing::ElementsAreArray(expected_buffer));
    }

    EXPECT_NO_THROW(connection_->Cancel());
}

TEST_F(DoIpConnectionFixture_WithSocket, UdpInvalidSocket)
{
    bool is_socket_open = true;

    unsigned char doipheader[kDoIp_HeaderTotal_length]{0};
    *(reinterpret_cast<unsigned int*>(doipheader + kDoIp_PayloadLength_offset)) = ntohl(0);

    EXPECT_THROW(
        connection_->HandleUdpMessage(-1, client_sockaddr_, 3, is_socket_open, doipheader), std::runtime_error);
    EXPECT_TRUE(is_socket_open);
}

TEST_F(DoIpConnectionFixture_WithSocket, UdpInsufficientLength)
{
    bool is_socket_open = true;
    const int bufSize = 7;
    ara::core::Array<uint8_t, bufSize> dummy_buffer = {0x00, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x01};
    EXPECT_EQ(bufSize, send(client_socket_, &dummy_buffer[0], dummy_buffer.size(), 0));

    unsigned char doipheader[kDoIp_HeaderTotal_length]{0};
    *(reinterpret_cast<unsigned int*>(doipheader + kDoIp_PayloadLength_offset)) = ntohl(0);

    EXPECT_THROW(connection_->HandleUdpMessage(
                     server_socket_, client_sockaddr_, kDoIp_HeaderTotal_length - 1, is_socket_open, doipheader),
        std::runtime_error);
    EXPECT_TRUE(is_socket_open);
}

TEST_F(DoIpConnectionFixture_WithSocket, UdpSocketNotOpen)
{
    bool is_socket_open = false;

    unsigned char doipheader[kDoIp_HeaderTotal_length]{0};
    *(reinterpret_cast<unsigned int*>(doipheader + kDoIp_PayloadLength_offset)) = ntohl(1);

    EXPECT_NO_THROW(connection_->HandleUdpMessage(
        server_socket_, client_sockaddr_, kDoIp_HeaderTotal_length + 1, is_socket_open, doipheader));
    EXPECT_FALSE(is_socket_open);
}

class ConversationMock : public Conversation
{
public:
    using Conversation::Conversation;
    MOCK_METHOD1(HandleMessage, void(const ara::diag::uds_transport::UdsMessageExt&));
};

TEST_F(DoIpConnectionFixture_WithSocket, UdpResponse_Diagnostics)
{
    // Send packet to Connection object
    const ByteVector payload{0x73};
    const UdsMessageExt request_message{0xAFFE, 0xBEEF, payload};

    DoIpPacket doip_response_message{DoIpPacket::kHost, kLogicalAddress};
    {
        doip_response_message.SetProtocolVersion(0x02);
        doip_response_message.SetPayloadType(DoIpPayloadType::kDiagnosticMessage);
        doip_response_message.SetPayloadLength(request_message.GetPayload().size() + 4);
        auto it = doip_response_message.payload_.begin();
        *it++ = GetByte(request_message.GetSa(), 1);
        *it++ = GetByte(request_message.GetSa(), 0);
        *it++ = GetByte(request_message.GetTa(), 1);
        *it++ = GetByte(request_message.GetTa(), 0);
        std::copy(payload.begin(), payload.end(), it);

        auto scatter_array = doip_response_message.GetScatterArray();

        struct msghdr messageHeader;
        messageHeader.msg_name = nullptr;
        messageHeader.msg_namelen = 0;
        messageHeader.msg_iov = scatter_array.begin();
        messageHeader.msg_iovlen = scatter_array.size();
        messageHeader.msg_control = nullptr;
        messageHeader.msg_controllen = 0;
        messageHeader.msg_flags = 0;

        doip_response_message.Hton();
        EXPECT_NE(-1, sendmsg(client_socket_, &messageHeader, 0));
        doip_response_message.Ntoh();
    }

    auto conversation = std::make_shared<ConversationMock>(ConversationManager::Ptr(), connection_, 10, 20, 0);
    EXPECT_CALL(*conversation, HandleMessage(Eq(request_message))).Times(1);
    EXPECT_CALL(*conversation_manager_, FindOrCreateConversation(::testing::_, ::testing::_))
        .Times(1)
        .WillRepeatedly(::testing::Return(conversation));

    bool is_socket_open = true;

    unsigned char doipheader[kDoIp_HeaderTotal_length]{0};
    *(reinterpret_cast<unsigned int*>(doipheader + kDoIp_PayloadLength_offset))
        = ntohl(doip_response_message.payload_length_);

    EXPECT_NO_THROW(connection_->HandleUdpMessage(server_socket_,
        client_sockaddr_,
        kDoIp_HeaderTotal_length + doip_response_message.payload_length_,
        is_socket_open,
        doipheader));
    EXPECT_TRUE(is_socket_open);
}

TEST_F(DoIpConnectionFixture_WithSocket, UdpResponse_Uds)
{
    // Send packet to Connection object
    DoIpPacket doip_response_message{DoIpPacket::kHost, kLogicalAddress};

    {
        doip_response_message.SetProtocolVersion(0x02);
        doip_response_message.SetPayloadLength(1);
        doip_response_message.payload_[0] = 1;

        auto scatter_array = doip_response_message.GetScatterArray();

        struct msghdr messageHeader;
        messageHeader.msg_name = nullptr;
        messageHeader.msg_namelen = 0;
        messageHeader.msg_iov = scatter_array.begin();
        messageHeader.msg_iovlen = scatter_array.size();
        messageHeader.msg_control = nullptr;
        messageHeader.msg_controllen = 0;
        messageHeader.msg_flags = 0;

        doip_response_message.Hton();
        EXPECT_NE(-1, sendmsg(client_socket_, &messageHeader, 0));
        doip_response_message.Ntoh();
    }

    bool is_socket_open = true;

    unsigned char doipheader[kDoIp_HeaderTotal_length]{0};
    *(reinterpret_cast<unsigned int*>(doipheader + kDoIp_PayloadLength_offset))
        = ntohl(doip_response_message.payload_length_);

    EXPECT_NO_THROW(connection_->HandleUdpMessage(server_socket_,
        client_sockaddr_,
        kDoIp_HeaderTotal_length + doip_response_message.payload_length_,
        is_socket_open,
        doipheader));
    EXPECT_TRUE(is_socket_open);

    // Read a response back. Buffer is header + 1 payload byte
    {
        const int bufSize = 9;
        ara::core::Array<unsigned char, bufSize> buffer;
        EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));
        EXPECT_THAT(buffer,
            ::testing::ElementsAre(0x02,
                0xFD,
                0x00,
                0x00,
                0x00,
                0x00,
                0x00,
                0x01,
                static_cast<unsigned char>(DoIpNackCodes::kUnknownPayloadType)));
    }

    EXPECT_NO_THROW(connection_->Cancel());
}

TEST_F(DoIpConnectionFixture_WithSocket, UdpResponse_EntityStatusRequest)
{
    // Send packet to Connection object
    DoIpPacket doIpRequestMessage{DoIpPacket::kHost, kLogicalAddress};

    doIpRequestMessage.SetPayloadLength(0);
    doIpRequestMessage.SetProtocolVersion(0x02);
    doIpRequestMessage.payload_type_ = DoIpPayloadType::kDoIpEntityStatusRequest;

    auto scatter_array = doIpRequestMessage.GetScatterArray();

    struct msghdr messageHeader;
    messageHeader.msg_name = nullptr;
    messageHeader.msg_namelen = 0;
    messageHeader.msg_iov = scatter_array.begin();
    messageHeader.msg_iovlen = scatter_array.size();
    messageHeader.msg_control = nullptr;
    messageHeader.msg_controllen = 0;
    messageHeader.msg_flags = 0;

    doIpRequestMessage.Hton();
    EXPECT_NE(-1, sendmsg(client_socket_, &messageHeader, 0));
    doIpRequestMessage.Ntoh();

    bool is_socket_open = true;

    unsigned char doipheader[kDoIp_HeaderTotal_length]{0};
    *(reinterpret_cast<unsigned int*>(doipheader + kDoIp_PayloadLength_offset))
        = ntohl(doIpRequestMessage.payload_length_);

    EXPECT_NO_THROW(connection_->HandleUdpMessage(server_socket_,
        client_sockaddr_,
        kDoIp_HeaderTotal_length + doIpRequestMessage.payload_length_,
        is_socket_open,
        doipheader));
    EXPECT_TRUE(is_socket_open);

    // Read back the response. The buffer is header + 7 bytes payload.
    {
        const int bufSize = 15;
        ara::core::Array<unsigned char, bufSize> buffer;
        EXPECT_EQ(bufSize, read(client_socket_, buffer.begin(), buffer.size()));

        ara::core::Array<unsigned char, bufSize> expectedBuffer
            = {0x02, 0xFD, 0x40, 0x02, 0x00, 0x00, 0x00, 0x07, 0x01, 0x03, 0x00, 0xFF, 0xFF, 0xFF, 0xFF};
        EXPECT_THAT(buffer, ::testing::ElementsAreArray(expectedBuffer));
    }
}

TEST_F(DoIpConnectionFixture, transmit)
{
    ByteVector dummy_payload{};
    UdsMessageExt dummy_message{0, 0, dummy_payload};
    EXPECT_THROW(connection_->Transmit(dummy_message), std::runtime_error);
}

TEST_F(DoIpConnectionFixture, SocketWrite)
{
    DoIpPacket dummy_packet{DoIpPacket::kHost, kLogicalAddress};
    bool is_socket_open = true;
    // Invalid socket claimed to be open
    EXPECT_THROW(connection_->SocketWrite(-1, dummy_packet, is_socket_open, NULL), std::runtime_error);
    EXPECT_FALSE(is_socket_open);
    // Invalid socket claimed to be closed
    is_socket_open = false;
    EXPECT_THROW(connection_->SocketWrite(-1, dummy_packet, is_socket_open, NULL), std::runtime_error);
    EXPECT_FALSE(is_socket_open);
}

TEST_F(DoIpConnectionFixture, SocketReadPayload_ClosedSocket)
{
    DoIpPacket dummy_packet{DoIpPacket::kHost, kLogicalAddress};
    bool is_socket_open = false;
    EXPECT_NO_THROW(connection_->SocketReadPayload(-1, dummy_packet, is_socket_open));
}

TEST_F(DoIpConnectionFixture, SocketReadPayload_NoBytesRead)
{
    DoIpPacket dummy_packet{DoIpPacket::kHost, kLogicalAddress};
    dummy_packet.SetPayloadLength(1);
    bool is_socket_open = true;
    EXPECT_NO_THROW(connection_->SocketReadPayload(-1, dummy_packet, is_socket_open));
}

TEST_F(SendVehicleAnnouncement_Fixture, SendVehicleAnnouncementDoesNotWarn)
{
    DoIpPacket vehicle_announce_message{DoIpPacket::kHost, connection_->GetLogicalAddress()};
    vehicle_announce_message.SetProtocolVersion(kSupportedDoIpVersion);

    EXPECT_CALL(*connection_, BuildVehicleAnnouncementMessage(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::SetArgReferee<1>(vehicle_announce_message));

    bool actual = false;

    testing::internal::CaptureStdout();

    EXPECT_NO_THROW(actual = connection_->SendVehicleAnnouncement(server_socket_, client_sockaddr_));
    EXPECT_TRUE(actual);

    EXPECT_THAT(testing::internal::GetCapturedStdout(),
        ::testing::Not(::testing::HasSubstr("Vehicle Announcement was not sent correctly")));
}

TEST_F(SendVehicleAnnouncement_Fixture, SendVehicleAnnouncementWarnsWrongSocket)
{
    DoIpPacket vehicle_announce_message{DoIpPacket::kHost, connection_->GetLogicalAddress()};
    vehicle_announce_message.SetProtocolVersion(kSupportedDoIpVersion);

    EXPECT_CALL(*connection_, BuildVehicleAnnouncementMessage(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::SetArgReferee<1>(vehicle_announce_message));

    bool actual = false;
    server_socket_ = -1;

    testing::internal::CaptureStdout();

    EXPECT_NO_THROW(actual = connection_->SendVehicleAnnouncement(server_socket_, client_sockaddr_));
    EXPECT_FALSE(actual);

    EXPECT_THAT(
        testing::internal::GetCapturedStdout(), ::testing::HasSubstr("Vehicle Announcement was not sent correctly"));
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpAliveCheck_Timeout)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
    connection_->tcpConnectionState_ = DoIpConnectionState::kRegistered;
    auto result = connection_->PerformAliveCheck();

    std::this_thread::sleep_for(std::chrono::milliseconds(400));

    // socket should still be open
    ASSERT_TRUE(connection_->TcpSocket() > 0);

    // redirect AliveCheckTimeout mock method to real implementation
    EXPECT_CALL(*connection_, AliveCheckTimeout())
        .WillOnce(::testing::Invoke(&(*connection_), &GenericDoIpConnectionMock::ConnectionAliveCheckTimeout));

    ASSERT_FALSE(result.get());

    // socket was closed because of timeout
    ASSERT_TRUE(connection_->TcpSocket() < 0);
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpAliveCheck_FutureAlreadyRetrieved)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
    connection_->tcpConnectionState_ = DoIpConnectionState::kRegistered;
    auto result = connection_->PerformAliveCheck();
    // throws exception if alive check already in progress
    EXPECT_THROW(connection_->PerformAliveCheck(), std::runtime_error);

    // redirect AliveCheckTimeout mock method to real implementation
    EXPECT_CALL(*connection_, AliveCheckTimeout())
        .WillOnce(::testing::Invoke(&(*connection_), &GenericDoIpConnectionMock::ConnectionAliveCheckTimeout));

    ASSERT_FALSE(result.get());

    // wait for socket to close
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // socket was closed because of timeout
    ASSERT_TRUE(connection_->TcpSocket() < 0);
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpAliveCheck_CheckIfPromiseIsResetAfterResponse)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
    connection_->tcpConnectionState_ = DoIpConnectionState::kRegistered;
    auto firstAliveCheckRespReceived = connection_->PerformAliveCheck();
    EXPECT_CALL(*connection_, AliveCheckTimeout()).Times(0);

    SendAliveCheckResponse(client_socket_);
    ASSERT_TRUE(firstAliveCheckRespReceived.get());

    auto secondAliveCheckRespReceived = connection_->PerformAliveCheck();

    SendAliveCheckResponse(client_socket_);
    ASSERT_TRUE(secondAliveCheckRespReceived.get());

    EXPECT_NO_THROW(connection_->Cancel());
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpAliveCheck_CheckIfPromiseIsResetAfterTimeout)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
    connection_->tcpConnectionState_ = DoIpConnectionState::kRegistered;
    auto firstAliveCheckRespReceived = connection_->PerformAliveCheck();

    // redirect AliveCheckTimeout mock method to real implementation
    EXPECT_CALL(*connection_, AliveCheckTimeout())
        .WillOnce(::testing::Invoke(&(*connection_), &GenericDoIpConnectionMock::ConnectionAliveCheckTimeout));

    ASSERT_FALSE(firstAliveCheckRespReceived.get());
    // wait for socket to be closed
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // reopen socket
    ConnectTcpSocket();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));

    // send another alive request
    connection_->tcpConnectionState_ = DoIpConnectionState::kRegistered;
    auto secondAliveCheckRespReceived = connection_->PerformAliveCheck();
    SendAliveCheckResponse(client_socket_);
    ASSERT_TRUE(secondAliveCheckRespReceived.get());

    EXPECT_NO_THROW(connection_->Cancel());
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpAliveCheck_Timeout_Blocking)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
    connection_->tcpConnectionState_ = DoIpConnectionState::kRegistered;
    auto result = connection_->PerformAliveCheck();

    // redirect AliveCheckTimeout mock method to real implementation
    EXPECT_CALL(*connection_, AliveCheckTimeout())
        .WillOnce(::testing::Invoke(&(*connection_), &GenericDoIpConnectionMock::ConnectionAliveCheckTimeout));

    // blocks current thread
    bool aliveRespReceived = result.get();
    ASSERT_FALSE(aliveRespReceived);

    // wait for socket to close
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // socket was closed because of timeout
    ASSERT_TRUE(connection_->TcpSocket() < 0);
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpAliveCheck_ConnectionNotRegistered)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
    EXPECT_CALL(*connection_, AliveCheckTimeout()).Times(0);

    connection_->tcpConnectionState_ = DoIpConnectionState::kFinalize;
    EXPECT_THROW(connection_->PerformAliveCheck(), std::runtime_error);

    connection_->tcpConnectionState_ = DoIpConnectionState::kListen;
    EXPECT_THROW(connection_->PerformAliveCheck(), std::runtime_error);

    EXPECT_NO_THROW(connection_->Cancel());
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpAliveCheck_InvalidSocket)
{
    EXPECT_CALL(*connection_, AliveCheckTimeout()).Times(0);

    // no tcp socket has been added -> throws runtime exception
    EXPECT_THROW(connection_->PerformAliveCheck(), std::runtime_error);

    EXPECT_NO_THROW(connection_->Cancel());
}

TEST_F(DoIpConnectionFixture_WithSocket, TcpAliveCheck_ResponseReceived)
{
    EXPECT_NO_THROW(connection_->AddTcpSocket(server_socket_));
    connection_->tcpConnectionState_ = DoIpConnectionState::kRegistered;

    auto responseReceived = connection_->PerformAliveCheck();

    SendAliveCheckResponse(client_socket_);

    EXPECT_CALL(*connection_, AliveCheckTimeout()).Times(0);

    std::this_thread::sleep_for(std::chrono::milliseconds(500 + 10));
    ASSERT_TRUE(connection_->TcpSocket() > 0);
    ASSERT_TRUE(responseReceived.get());

    EXPECT_NO_THROW(connection_->Cancel());
}

TEST(DoIpConnection, fillBufferWithInvalidValue)
{
    ByteVector expected{0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    ByteVector actual{0x01, 0x02, 0x03};
    EntityIdentificationMock entityIdentification{};

    entityIdentification.FillBufferWithInvalidValue(actual);

    EXPECT_EQ(expected, actual);
}
