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

#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <thread>
#include <chrono>
#include <future>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "ipc_temp_file_wrapper.h"
#include "ara/iam/ifc/ipc/ipc_server_adapter_impl.h"
#include "ara/iam/ifc/ipc/ipc_client_adapter_impl.h"

using ara::iam::ifc::ipc::GetIPCAdapterErrorDomain;
using ara::iam::ifc::ipc::IPCAdapterErrc;
using ara::iam::ifc::ipc::IPCClientAdapterImpl;
using ara::iam::ifc::ipc::IPCServerAdapterImpl;

/// Global timout settings
static const timeval global_timeouts{2, 0};

/// @brief Open a connection, let the client send its credentials and check if the pid is identical
/// @param type SOCK_SEQPACKET or SOCK_STREAM
/// @param block true, if blocking io
static void TestSendCredentials(const int type, const bool block)
{
    // Wrapper for tempfile
    IPCTempFileWrapper ipcServerPath;

    // Server instance
    IPCServerAdapterImpl server;

    // Client instance
    IPCClientAdapterImpl client;

    // open the connection
    ASSERT_EQ(server.ConnectServerSocket(ipcServerPath.c_str(), global_timeouts, global_timeouts, type, block), true);

    int clientSocketDescriptor = -1;

    // Start the client in a new thread and send credentials
    std::thread clientThread(
        [&](int& clientSocketDescr) { clientSocketDescr = server.EstablishNewClientConnection(global_timeouts); },
        std::ref(clientSocketDescriptor));

    ASSERT_EQ(client.Connect(ipcServerPath.c_str(), global_timeouts, global_timeouts, type).HasValue(), true);
    // Separate thread no longer needed
    clientThread.join();

    ASSERT_EQ((clientSocketDescriptor != -1), true);
    ASSERT_EQ(client.SendCredentials().HasValue(), true);
    ara::core::Result<pid_t> rpid = server.ReceiveClientPID(clientSocketDescriptor);

    EXPECT_EQ(rpid.HasValue(), true);
    EXPECT_EQ(rpid.Value(), getpid());

    server.CloseClientConnection(clientSocketDescriptor);
    server.CloseServerConnection();
    client.Disconnect();
}

/// @brief Open a connection and get the pid at the time of the connect call
/// @param type SOCK_SEQPACKET or SOCK_STREAM
/// @param block true, if blocking io
static void TestGetPeerPID(const int type, const bool block)
{
    // Wrapper for tempfile
    IPCTempFileWrapper ipcServerPath;

    // Server instance
    IPCServerAdapterImpl server;

    // Client instance
    IPCClientAdapterImpl client;

    // open the connection
    ASSERT_EQ(server.ConnectServerSocket(ipcServerPath.c_str(), global_timeouts, global_timeouts, type, block), true);

    int clientSocketDescriptor = -1;

    // Start the client in a new thread and send credentials
    std::thread clientThread(
        [&](int& clientSocketDescr) { clientSocketDescr = server.EstablishNewClientConnection(global_timeouts); },
        std::ref(clientSocketDescriptor));

    ASSERT_EQ(client.Connect(ipcServerPath.c_str(), global_timeouts, global_timeouts, type).HasValue(), true);
    // Separate thread no longer needed
    clientThread.join();

    ASSERT_EQ((clientSocketDescriptor != -1), true);
    ara::core::Result<pid_t> rpid = server.GetPeerPID(clientSocketDescriptor);

    EXPECT_EQ(rpid.HasValue(), true);
    EXPECT_EQ(rpid.Value(), getpid());

    server.CloseClientConnection(clientSocketDescriptor);
    server.CloseServerConnection();
    client.Disconnect();
}

/// @brief Let the sever wait for a connection and wait for a timeout since no connection attempt is made
/// @param type SOCK_SEQPACKET or SOCK_STREAM
/// @param block true, if blocking io
/// @param connectionTimeout connection timeout
static void TestServerSocketTimeout(const int type, const bool block, const timeval& connectionTimeout)
{
    // Wrapper for tempfile
    std::shared_ptr<IPCTempFileWrapper> ipcServerPath = std::make_shared<IPCTempFileWrapper>();

    // Server instance
    std::shared_ptr<IPCServerAdapterImpl> server = std::make_shared<IPCServerAdapterImpl>();

    // open the connection
    ASSERT_EQ(server->ConnectServerSocket(ipcServerPath->c_str(), global_timeouts, global_timeouts, type, block), true);

    std::shared_ptr<std::promise<int>> promise = std::make_shared<std::promise<int>>();
    auto future = promise->get_future();

    std::thread(
        [&connectionTimeout](std::shared_ptr<std::promise<int>> result,
            std::shared_ptr<IPCTempFileWrapper> ipcPath,
            std::shared_ptr<IPCServerAdapterImpl> ipcServer,
            const timeval timeout) {
            static_cast<void>(ipcPath);
            result->set_value(ipcServer->EstablishNewClientConnection(timeout));
        },
        std::ref(promise),
        std::ref(ipcServerPath),
        std::ref(server),
        std::ref(connectionTimeout))
        .detach();

    // Allow additional 500ms timeout
    const auto waitTime = std::chrono::seconds(connectionTimeout.tv_sec)
        + std::chrono::microseconds(connectionTimeout.tv_usec) + std::chrono::milliseconds(500);

    EXPECT_TRUE(future.wait_for(waitTime) != std::future_status::timeout);

    EXPECT_TRUE(future.get() == -1);

    server->CloseServerConnection();
}

/// @brief Open a connection and send data to the sever and let the serve reply
/// @param type SOCK_SEQPACKET or SOCK_STREAM
/// @param block true, if blocking io
static void TestConnectAndReply(const int type, const bool block)
{
    // Wrapper for tempfile
    IPCTempFileWrapper ipcServerPath;

    // Server instance
    IPCServerAdapterImpl server;

    // Client instance
    IPCClientAdapterImpl client;

    // open the connection
    ASSERT_EQ(server.ConnectServerSocket(ipcServerPath.c_str(), global_timeouts, global_timeouts, type, block), true);

    int clientSocketDescriptor = -1;

    // Start the client in a new thread and send credentials
    std::thread clientThread(
        [&](int& clientSocketDescr) { clientSocketDescr = server.EstablishNewClientConnection(global_timeouts); },
        std::ref(clientSocketDescriptor));

    ASSERT_EQ(client.Connect(ipcServerPath.c_str(), global_timeouts, global_timeouts, type).HasValue(), true);
    // Separate thread no longer needed
    clientThread.join();

    ASSERT_EQ((clientSocketDescriptor != -1), true);
    ASSERT_EQ(client.SendCredentials().HasValue(), true);
    ara::core::Result<pid_t> rpid = server.ReceiveClientPID(clientSocketDescriptor);

    EXPECT_EQ(rpid.HasValue(), true);
    EXPECT_EQ(rpid.Value(), getpid());

    // Send data client -> server
    int sendData = 0x123456;
    {
        auto res = client.Send(&sendData, sizeof(sendData));
        ASSERT_EQ(res.HasValue(), true);
    }

    // Receive data
    {
        // Allow more bytes to be received
        int recvData[2] = {0, 0};
        auto res = server.Receive(recvData, sizeof(recvData), clientSocketDescriptor);

        ASSERT_EQ(res.HasValue(), true);
        ASSERT_EQ(res.Value(), sizeof(sendData));
        ASSERT_EQ(recvData[0], sendData);
    }

    if (!block) {
        // Sleep in case on non blocking connection
        usleep(250 * 1000);
    }

    // Send data server -> client
    {
        // Allow more bytes to be received
        auto res = server.Send(&sendData, sizeof(sendData), clientSocketDescriptor);
        ASSERT_EQ(res.HasValue(), true);
    }

    if (!block) {
        // Sleep in case on non blocking connection
        usleep(250 * 1000);
    }

    // Receive data
    {
        // Allow more bytes to be received
        int recvData[2] = {0, 0};
        auto res = client.Receive(recvData, sizeof(recvData));

        ASSERT_EQ(res.HasValue(), true);
        ASSERT_EQ(res.Value(), sizeof(sendData));
        ASSERT_EQ(recvData[0], sendData);
    }

    ASSERT_EQ(client.CheckConnection(), true);
    ASSERT_EQ(server.CheckConnection(clientSocketDescriptor), true);

    server.CloseClientConnection(clientSocketDescriptor);
    server.CloseServerConnection();
    client.Disconnect();

    ASSERT_EQ(server.CheckConnection(clientSocketDescriptor), false);
    ASSERT_EQ(client.CheckConnection(), false);
}

/// @brief Open a connection and send data to the sever and let the serve reply.
///        Additionally ensure that the send data is read as separate packets.
/// @param block true, if blocking io
static void TestConnectAndReplySEQPACKET(const bool block)
{
    // Wrapper for tempfile
    IPCTempFileWrapper ipcServerPath;

    // Server instance
    IPCServerAdapterImpl server;

    // Client instance
    IPCClientAdapterImpl client;

    // open the connection
    ASSERT_EQ(
        server.ConnectServerSocket(ipcServerPath.c_str(), global_timeouts, global_timeouts, SOCK_SEQPACKET, block),
        true);

    int clientSocketDescriptor = -1;

    // Start the client in a new thread and send credentials
    std::thread clientThread(
        [&](int& clientSocketDescr) { clientSocketDescr = server.EstablishNewClientConnection(global_timeouts); },
        std::ref(clientSocketDescriptor));

    ASSERT_EQ(client.Connect(ipcServerPath.c_str(), global_timeouts, global_timeouts, SOCK_SEQPACKET).HasValue(), true);
    // Separate thread no longer needed
    clientThread.join();

    ASSERT_EQ((clientSocketDescriptor != -1), true);
    ASSERT_EQ(client.SendCredentials().HasValue(), true);
    ara::core::Result<pid_t> rpid = server.ReceiveClientPID(clientSocketDescriptor);

    EXPECT_EQ(rpid.HasValue(), true);
    EXPECT_EQ(rpid.Value(), getpid());

    // Send data client -> server
    const std::uint8_t bytesToSend = 16;

    for (std::uint8_t ui = 0; ui < bytesToSend; ++ui) {
        const std::uint8_t data = ui;
        auto res = client.Send(&data, sizeof(data));
        ASSERT_EQ(res.HasValue(), true);
    }

    // Allow all data to arrive at the server
    usleep(250 * 1000);

    // Receive data
    for (std::uint8_t ui = 0; ui < bytesToSend; ++ui) {
        // Allow more bytes to be received
        std::uint8_t recvData[4] = {0, 0, 0, 0};
        auto res = server.Receive(recvData, sizeof(recvData), clientSocketDescriptor);

        ASSERT_EQ(res.HasValue(), true);
        ASSERT_EQ(res.Value(), sizeof(std::uint8_t));
        ASSERT_EQ(recvData[0], ui);
    }

    // Send data server -> client
    for (std::uint8_t ui = 0; ui < bytesToSend; ++ui) {
        const std::uint8_t data = ui;
        auto res = server.Send(&data, sizeof(data), clientSocketDescriptor);
        ASSERT_EQ(res.HasValue(), true);
    }

    // Allow all data to arrive at the server
    usleep(250 * 1000);

    // Received data
    for (std::uint8_t ui = 0; ui < bytesToSend; ++ui) {
        // Allow more bytes to be received
        std::uint8_t recvData[4] = {0, 0, 0, 0};
        auto res = client.Receive(recvData, sizeof(recvData));

        ASSERT_EQ(res.HasValue(), true);
        ASSERT_EQ(res.Value(), sizeof(std::uint8_t));
        ASSERT_EQ(recvData[0], ui);
    }

    server.CloseClientConnection(clientSocketDescriptor);
    server.CloseServerConnection();
    client.CheckConnection();
}

/// @brief Open a connection, let the client wait for data until a timeout occurs.
/// @param type SOCK_SEQPACKET or SOCK_STREAM
/// @param block true, if blocking io
static void TestClientReceiveTimeout(const int type, const bool block)
{
    // Wrapper for tempfile
    IPCTempFileWrapper ipcServerPath;

    // Server instance
    IPCServerAdapterImpl server;

    // Client instance
    IPCClientAdapterImpl client;

    // Client timeout
    timeval timeout{0, 100 * 1000};

    // open the connection
    ASSERT_EQ(server.ConnectServerSocket(ipcServerPath.c_str(), global_timeouts, global_timeouts, type, block), true);

    int clientSocketDescriptor = -1;

    // Start the client in a new thread and send credentials
    std::thread clientThread(
        [&](int& clientSocketDescr) { clientSocketDescr = server.EstablishNewClientConnection(global_timeouts); },
        std::ref(clientSocketDescriptor));

    ASSERT_EQ(client.Connect(ipcServerPath.c_str(), timeout, timeout, type).HasValue(), true);
    // Separate thread no longer needed
    clientThread.join();

    // Receive data
    int data = 0;
    auto res = client.Receive(&data, sizeof(data));

    ASSERT_EQ(res.HasValue(), false);
    EXPECT_EQ(res.Error().Domain().Id(), GetIPCAdapterErrorDomain().Id());
    EXPECT_EQ(
        res.Error().Value(), static_cast<std::underlying_type<IPCAdapterErrc>::type>(IPCAdapterErrc::kEWOULDBLOCK));

    server.CloseClientConnection(clientSocketDescriptor);
    server.CloseServerConnection();
    client.CheckConnection();
}

/// @brief Open a connection to an invalid path
/// @param type SOCK_SEQPACKET or SOCK_STREAM
static void TestInvalidPath(const int type)
{
    // Wrapper for tempfile
    static const char* path = "";

    // Client instance
    IPCClientAdapterImpl client;
    auto res = client.Connect(path, global_timeouts, global_timeouts, type);

    ASSERT_EQ(res.HasValue(), false);
    EXPECT_EQ(res.Error().Domain().Id(), GetIPCAdapterErrorDomain().Id());
    EXPECT_EQ(res.Error().Value(), static_cast<std::underlying_type<IPCAdapterErrc>::type>(IPCAdapterErrc::kError));

    ASSERT_EQ(client.CheckConnection(), false);
}

/// @brief Caller of internal test function TestServerSocketTimeout
TEST(libiamipc, TestServerTimeout)
{
    // Socket timeout
    static const timeval connectTimeout{0, 500 * 1000};

    // Non Blocking
    TestServerSocketTimeout(SOCK_SEQPACKET, false, connectTimeout);

    // Blocking
    TestServerSocketTimeout(SOCK_SEQPACKET, true, connectTimeout);

    // Non Blocking
    TestServerSocketTimeout(SOCK_STREAM, false, connectTimeout);

    // Blocking
    TestServerSocketTimeout(SOCK_STREAM, true, connectTimeout);
}

/// \brief Caller of internal test function TestSendCredentials
TEST(libiamipc, TestSendCredentials)
{
    // Non Blocking
    TestSendCredentials(SOCK_SEQPACKET, false);

    // Blocking
    TestSendCredentials(SOCK_SEQPACKET, true);

    // Non Blocking
    TestSendCredentials(SOCK_STREAM, false);

    // Blocking
    TestSendCredentials(SOCK_STREAM, true);
}

/// \brief Caller of internal test function TestGetPeerPID
TEST(libiamipc, TestGetPeerPID)
{
    // Non Blocking
    TestGetPeerPID(SOCK_SEQPACKET, false);

    // Blocking
    TestGetPeerPID(SOCK_SEQPACKET, true);

    // Non Blocking
    TestGetPeerPID(SOCK_STREAM, false);

    // Blocking
    TestGetPeerPID(SOCK_STREAM, true);
}

/// @brief Caller of internal test function TestConnectAndReply
TEST(libiamipc, TestConnectAndReply)
{
    // Non Blocking
    TestConnectAndReply(SOCK_SEQPACKET, false);

    // Blocking
    TestConnectAndReply(SOCK_SEQPACKET, true);

    // Non Blocking
    TestConnectAndReply(SOCK_STREAM, false);

    // Blocking
    TestConnectAndReply(SOCK_STREAM, true);
}

/// @brief Caller of internal test function TestConnectAndReplySEQPACKET
TEST(libiamipc, TestConnectAndReplySEQPACKET)
{
    // Non Blocking
    TestConnectAndReplySEQPACKET(false);

    // Blocking
    TestConnectAndReplySEQPACKET(true);
}

/// @brief Caller of internal test function TestClientReceiveTimeout
TEST(libiamipc, TestClientReceiveTimeout)
{
    // Non Blocking
    TestClientReceiveTimeout(SOCK_SEQPACKET, false);

    // Blocking
    TestClientReceiveTimeout(SOCK_SEQPACKET, true);

    // Non Blocking
    TestClientReceiveTimeout(SOCK_STREAM, false);

    // Blocking
    TestClientReceiveTimeout(SOCK_STREAM, true);
}

/// @brief Caller of internal test function TestInvalidPath
TEST(libiamipc, TestInvalidPath)
{
    // Non Blocking
    TestInvalidPath(SOCK_SEQPACKET);
    TestInvalidPath(SOCK_STREAM);
}
