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

#include <condition_variable>
#include <memory>
#include <mutex>
#include "arpa/inet.h"

#include "ara/core/array.h"
#include "ara/core/vector.h"

#include "boost/property_tree/ptree.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "connection/do_ip_connection.h"
using ara::diag::dcm::connection::DoIpConnection;
#include "connection/do_ip_connection_manager.h"
using ara::diag::dcm::connection::DoIpConnectionManager;
#include "connection/do_ip_handler.h"
using ara::diag::dcm::connection::DoIpHandler;
#include "connection/do_ip_packet.h"
using ara::diag::dcm::connection::DoIpPacket;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;

#include "common/exception/errno_exception.h"
using ara::diag::exception::ErrnoException;

namespace
{
const uint16_t kLogicalAddress = 0xAAAA;

class DoIpConnectionManagerMock : public DoIpConnectionManager
{
public:
    using DoIpConnectionManager::DoIpConnectionManager;
    virtual ~DoIpConnectionManagerMock() = default;

    MOCK_METHOD2(FindOrCreateConnection, DoIpConnection::Ptr(struct in_addr, struct in_addr));
    MOCK_METHOD4(FindOrCreateConnection_TCP,
        DoIpConnection::Ptr(struct in_addr, struct in_addr, unsigned short, unsigned short));
};

class DoIpConnectionMock : public DoIpConnection
{
public:
    using DoIpConnection::DoIpConnection;
    virtual ~DoIpConnectionMock() = default;

    MOCK_METHOD1(AddTcpSocket, void(int));
    MOCK_METHOD2(SendVehicleAnnouncement, bool(int, struct sockaddr_in&));
    MOCK_METHOD5(HandleUdpMessage, void(int, struct sockaddr_in&, unsigned int, bool&, const unsigned char*));
};

class DoIpHandlerTestAccess : public DoIpHandler
{
public:
    using DoIpHandler::DoIpHandler;
    virtual ~DoIpHandlerTestAccess() = default;

    int GetTcpSocket() const
    {
        return tcp_socket_;
    }
    int GetUdpSocket() const
    {
        return udp_socket_;
    }
    void SetMockDoIPConnectionMgr(DoIpConnectionManagerMock* mock)
    {
        doip_connection_mgr_.reset(mock);
    }
};

typedef std::tuple<unsigned, unsigned> DoIpHandlerTestFixture_ParamType;  // NOLINT

struct DoIpHandlerTestFixture
    : ara::diag::internal::test::DiagBaseTest
    , ::testing::WithParamInterface<DoIpHandlerTestFixture_ParamType>
{
    boost::property_tree::ptree config_;
    ConversationManager cm_;
    DoIpConnectionManagerMock* doip_con_mgr_{nullptr};
    DoIpHandlerTestAccess* handler_{nullptr};
    std::shared_ptr<DoIpConnectionMock> connection_{};

    struct in_addr handler_ip_
    { };

    volatile bool test_done_{false};
    std::mutex test_done_m_{};
    std::condition_variable test_done_cv_{};

    DoIpHandlerTestFixture()
        : config_(StringToPropertyTree(R"..({
            "Conversation": {
              "WorkerThreads": 0,
              "cmwDiagStatusSvcInstId": 1000,
              "p2Timings": [{
                "Session": 1,
                "timing": {
                  "p2": 50,
                  "p2_star": 100
                }
              }]
            },
            "EcuInstance": {
              "diagnosticAddress": 48059
            },
            "Network": {
              "local_ip": "0.0.0.0"
            }
          }).."))
        , cm_(config_.get_child({"Conversation"}))
    {
        config_.put("Network.TcpPort", std::to_string(std::get<0>(GetParam())));
        config_.put("Network.UdpPort", std::to_string(std::get<1>(GetParam())));
    }

    virtual ~DoIpHandlerTestFixture() = default;

    void SetUp()
    {
        test_done_ = false;
        handler_ = new DoIpHandlerTestAccess(cm_, config_);
        doip_con_mgr_ = new DoIpConnectionManagerMock(cm_, config_);
        handler_->SetMockDoIPConnectionMgr(doip_con_mgr_);
        inet_aton("127.0.0.1", &handler_ip_);
        connection_ = std::make_shared<DoIpConnectionMock>(1, handler_ip_, handler_ip_, *doip_con_mgr_, cm_, config_);
    }

    void TearDown()
    {
        delete handler_;
    }

    void NotifyTestDone()
    {
        std::unique_lock<std::mutex> lock(test_done_m_);
        test_done_ = true;
        test_done_cv_.notify_all();
        // return test_done_;
    }
};

class DoIpHandlerTestFixture_Ports : public DoIpHandlerTestFixture
{ };

class DoIpHandlerTestFixture_Tcp : public DoIpHandlerTestFixture
{
public:
    int tcp_client_socket_;

    void ConnectTcpSocket()
    {
        // Setup the client socket

        tcp_client_socket_ = socket(AF_INET, SOCK_STREAM, 0);

        int socketOptions{1};
        ASSERT_GE(setsockopt(tcp_client_socket_, SOL_SOCKET, SO_REUSEADDR, &socketOptions, sizeof(socketOptions)), 0);

        struct sockaddr_in tcp_sockaddr;

        tcp_sockaddr.sin_family = AF_INET;
        tcp_sockaddr.sin_port = htons(std::get<0>(GetParam()));
        tcp_sockaddr.sin_addr = handler_ip_;
        memset(&tcp_sockaddr.sin_zero, 0, 8);

        ASSERT_EQ(
            0, connect(tcp_client_socket_, reinterpret_cast<sockaddr*>(&tcp_sockaddr), sizeof(struct sockaddr_in)));
    }

    void CloseTcpSocket()
    {
        shutdown(tcp_client_socket_, SHUT_RDWR);
        EXPECT_EQ(0, close(tcp_client_socket_));
    }

    void TearDown()
    {
        CloseTcpSocket();
        EXPECT_NO_THROW(handler_->Stop());
        DoIpHandlerTestFixture::TearDown();
    }
};

class DoIpHandlerTestFixture_Udp : public DoIpHandlerTestFixture
{
public:
    int udp_client_socket_;

    void ConnectUdpSocket()
    {
        udp_client_socket_ = socket(AF_INET, SOCK_DGRAM, 0);

        struct sockaddr_in udp_sockaddr;

        udp_sockaddr.sin_family = AF_INET;
        udp_sockaddr.sin_port = htons(std::get<1>(GetParam()));
        udp_sockaddr.sin_addr = handler_ip_;
        memset(&udp_sockaddr.sin_zero, 0, 8);

        ASSERT_EQ(0, connect(udp_client_socket_, reinterpret_cast<sockaddr*>(&udp_sockaddr), sizeof(udp_sockaddr)));
    }

    void CloseUdpSocket()
    {
        shutdown(udp_client_socket_, SHUT_RDWR);
        EXPECT_EQ(0, close(udp_client_socket_));
    }

    void TearDown()
    {
        CloseUdpSocket();
        EXPECT_NO_THROW(handler_->Stop());
        DoIpHandlerTestFixture::TearDown();
    }
};
}  // namespace

TEST_P(DoIpHandlerTestFixture_Ports, PrivilegedPort)
{
    DoIpHandlerTestFixture_ParamType param{GetParam()};

    // It might happen that a call to FindOrCreateConnection returns a nullptr
    // so we have to make sure that a valid connection object is returned
    // so that the subsequent call to SendVehicleAnnouncement does not SEGFAULT
    EXPECT_CALL(*doip_con_mgr_, FindOrCreateConnection(::testing::_, ::testing::_))
        .Times(::testing::AtMost(1))
        .WillRepeatedly(::testing::Return(connection_));

    // We want to ignore the call to SendVehicleAnnouncement here
    // as it is not important for this test and is tested elsewhere
    EXPECT_CALL(*connection_, SendVehicleAnnouncement(::testing::_, ::testing::_))
        .Times(::testing::AtMost(1))
        .WillOnce(::testing::Return(true));

    EXPECT_EQ(-1, handler_->GetTcpSocket());
    EXPECT_EQ(-1, handler_->GetUdpSocket());

    EXPECT_THROW(handler_->Start(), ErrnoException);
    EXPECT_NE(-1, handler_->GetTcpSocket());
    if (std::get<0>(param) < 1024) {
        EXPECT_EQ(-1, handler_->GetUdpSocket());
    } else {
        EXPECT_NE(-1, handler_->GetUdpSocket());
    }
    // Wait a moment for the system to settle
    sleep(1);
    EXPECT_NO_THROW(handler_->Stop());
    EXPECT_EQ(-1, handler_->GetTcpSocket());
    EXPECT_EQ(-1, handler_->GetUdpSocket());
}

INSTANTIATE_TEST_CASE_P(PrivilegedPort,
    DoIpHandlerTestFixture_Ports,
    ::testing::Values(std::make_tuple(135, 13400), std::make_tuple(13400, 135), std::make_tuple(135, 135)));

TEST_P(DoIpHandlerTestFixture, StartStop)
{
    // It might happen that a call to FindOrCreateConnection returns a nullptr
    // so we have to make sure that a valid connection object is returned
    // so that the subsequent call to SendVehicleAnnouncement does not SEGFAULT
    EXPECT_CALL(*doip_con_mgr_, FindOrCreateConnection(::testing::_, ::testing::_))
        .Times(::testing::AtMost(1))
        .WillRepeatedly(::testing::Return(connection_));

    // We want to ignore the call to SendVehicleAnnouncement here
    // as it is not important for this test and is tested elsewhere
    EXPECT_CALL(*connection_, SendVehicleAnnouncement(::testing::_, ::testing::_))
        .Times(::testing::AtMost(1))
        .WillOnce(::testing::Return(true));

    EXPECT_EQ(-1, handler_->GetTcpSocket());
    EXPECT_EQ(-1, handler_->GetUdpSocket());
    ASSERT_NO_THROW(handler_->Start());
    EXPECT_NE(-1, handler_->GetTcpSocket());
    EXPECT_NE(-1, handler_->GetUdpSocket());
    EXPECT_NO_THROW(handler_->Stop());
    EXPECT_EQ(-1, handler_->GetTcpSocket());
    EXPECT_EQ(-1, handler_->GetUdpSocket());
}

INSTANTIATE_TEST_CASE_P(StartStop, DoIpHandlerTestFixture, ::testing::Values(std::make_tuple(13400, 13400)));

TEST(DoIpHandler, IsSocketClosed)
{
    EXPECT_TRUE(DoIpHandler::IsSocketClosed(ECONNRESET));
    EXPECT_FALSE(DoIpHandler::IsSocketClosed(EPERM));
}

TEST_P(DoIpHandlerTestFixture_Tcp, TcpMessage)
{
    // Mock action closes the newly created socket.
    EXPECT_CALL(*connection_, AddTcpSocket(::testing::_))
        .Times(1)
        .WillOnce(::testing::IgnoreResult(DoAll(::testing::IgnoreResult(::testing::Invoke(&close)),
            ::testing::InvokeWithoutArgs(this, &DoIpHandlerTestFixture::NotifyTestDone),
            ::testing::Return(5))));

    // It might happen that a call to FindOrCreateConnection returns a nullptr
    // so we have to make sure that a valid connection object is returned
    // so that the subsequent call to SendVehicleAnnouncement does not SEGFAULT
    EXPECT_CALL(*doip_con_mgr_, FindOrCreateConnection(::testing::_, ::testing::_))
        .Times(::testing::AtMost(2))
        .WillRepeatedly(::testing::Return(connection_));

    EXPECT_CALL(*doip_con_mgr_, FindOrCreateConnection_TCP(::testing::_, ::testing::_, ::testing::_, ::testing::_))
        .Times(::testing::AtMost(2))
        .WillRepeatedly(::testing::Return(connection_));

    // We want to ignore the call to SendVehicleAnnouncement here
    // as it is not important for this test and is tested elsewhere
    EXPECT_CALL(*connection_, SendVehicleAnnouncement(::testing::_, ::testing::_))
        .Times(::testing::AtMost(1))
        .WillOnce(::testing::Return(true));

    ASSERT_NO_THROW(handler_->Start());
    ConnectTcpSocket();

    // Attempt to send a message to the handler
    // Should be escalated to DoIpConnectionMock::AddTcpSocket

    DoIpPacket packet{DoIpPacket::kHost, kLogicalAddress};
    packet.SetPayloadLength(1);
    auto scatter_array = packet.GetScatterArray();

    // Create Message Header for a scattered send
    struct msghdr messageHeader;
    messageHeader.msg_name = nullptr;
    messageHeader.msg_namelen = 0;
    messageHeader.msg_iov = scatter_array.begin();
    messageHeader.msg_iovlen = scatter_array.size();
    messageHeader.msg_control = nullptr;
    messageHeader.msg_controllen = 0;
    messageHeader.msg_flags = 0;

    packet.Hton();
    EXPECT_EQ(9, sendmsg(tcp_client_socket_, &messageHeader, 0));

    /* Make this thread stick around for a while so the connection object still exists when the other thread wants to
     * call it */
    {
        std::unique_lock<std::mutex> lock(test_done_m_);
        while (!test_done_) {
            test_done_cv_.wait(lock);
        }
    }
    EXPECT_TRUE(true);
}

INSTANTIATE_TEST_CASE_P(TcpHandler, DoIpHandlerTestFixture_Tcp, ::testing::Values(std::make_tuple(13401, 13401)));

/**
 * \brief Mock Action that consumes the given DoIp Packet
 */
static void consumeBuffer(int udp_socket,
    struct sockaddr_in& /*remote_addr*/,
    ssize_t bytes_available,
    bool& /*is_socket_open*/,
    const unsigned char* /*doipheader*/)
{
    ara::core::Vector<uint8_t> buffer;
    buffer.resize(bytes_available, 0);
    EXPECT_EQ(bytes_available, read(udp_socket, buffer.data(), bytes_available));
}

TEST_P(DoIpHandlerTestFixture_Udp, UdpMessage)
{
    // Mock call reads the entire packet from the socket and discards it
    EXPECT_CALL(*connection_, HandleUdpMessage(::testing::_, ::testing::_, ::testing::_, ::testing::_, ::testing::_))
        .Times(1)
        .WillOnce(::testing::IgnoreResult(DoAll(::testing::Invoke(&consumeBuffer),
            ::testing::InvokeWithoutArgs(this, &DoIpHandlerTestFixture::NotifyTestDone),
            ::testing::Return(5))));

    // It might happen that a call to FindOrCreateConnection returns a nullptr
    // so we have to make sure that a valid connection object is returned
    // so that the subsequent call to SendVehicleAnnouncement does not SEGFAULT
    EXPECT_CALL(*doip_con_mgr_, FindOrCreateConnection(::testing::_, ::testing::_))
        .Times(::testing::AtMost(2))
        .WillRepeatedly(::testing::Return(connection_));

    // We want to ignore the call to SendVehicleAnnouncement here
    // as it is not important for this test and is tested elsewhere
    EXPECT_CALL(*connection_, SendVehicleAnnouncement(::testing::_, ::testing::_))
        .Times(::testing::AtMost(1))
        .WillOnce(::testing::Return(true));

    ASSERT_NO_THROW(handler_->Start());
    ConnectUdpSocket();

    // Attempt to send a message to the handler
    // Should be escalated to DoIpConnectionMock::AddTcpSocket

    DoIpPacket packet{DoIpPacket::kHost, kLogicalAddress};
    packet.SetPayloadLength(1);
    auto scatter_array = packet.GetScatterArray();

    // Create Message Header for a scattered send
    struct msghdr messageHeader;
    messageHeader.msg_name = nullptr;
    messageHeader.msg_namelen = 0;
    messageHeader.msg_iov = scatter_array.begin();
    messageHeader.msg_iovlen = scatter_array.size();
    messageHeader.msg_control = nullptr;
    messageHeader.msg_controllen = 0;
    messageHeader.msg_flags = 0;

    packet.Hton();
    EXPECT_EQ(9, sendmsg(udp_client_socket_, &messageHeader, 0));

    /* Make this thread stick around for a while so the connection object still exists when the other thread wants to
     * call it */
    {
        std::unique_lock<std::mutex> lock(test_done_m_);
        while (!test_done_) {
            test_done_cv_.wait(lock);
        }
    }
}

INSTANTIATE_TEST_CASE_P(UdpMessage, DoIpHandlerTestFixture_Udp, ::testing::Values(std::make_tuple(13412, 13412)));
