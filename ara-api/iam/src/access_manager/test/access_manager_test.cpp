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

#include <functional>
#include <thread>
#include <chrono>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "ara/core/optional.h"
#include "ara/iam/ifc/ipc/ipc_adapter_error_domain.h"
#include "ara/iam/ifc/parameters/ipc_parameters.h"
#include "ara/iam/ifc/grant/grant_demo_fc.h"
#include "ara/iam/ifc/grantqueryclient/grant_query_result.h"
#include "access_manager.h"
#include "mock/ipc_server_adapter_mock.h"
#include "ara/log/logger.h"

#include "test_environments.h"

using ::testing::_;
using ::testing::Return;
using ::testing::AtLeast;
using ::testing::Invoke;
using ::testing::Sequence;

using ara::iam::internal::ipc::IPCServerAdapterFake;
using ara::iam::internal::ipc::IPCServerAdapterMock;

namespace
{
const ara::iam::ifc::grant::GrantDemoFC allowedGrand(ara::exec::ProcessSpecifier("abc"),
    ara::core::InstanceSpecifier("xyz"));

const ara::iam::ifc::grant::GrantDemoFC forbiddenGrand(ara::exec::ProcessSpecifier("efg"),
    ara::core::InstanceSpecifier("zyx"));

ara::core::Result<ssize_t> FctReceive2(const ara::iam::ifc::grant::GrantDemoFC& grant,
    void* buf,
    const std::size_t buf_length,
    const int clientSocketDescriptor)
{
    using res = ara::core::Result<ssize_t>;
    static_cast<void>(clientSocketDescriptor);

    ara::core::Result<std::size_t> resSerialize = grant.Write(static_cast<char*>(buf), buf_length);
    if (resSerialize.HasValue()) {
        return res::FromValue(static_cast<ssize_t>(resSerialize.Value()));
    }
    return res::FromError(resSerialize.Error());
}

ara::core::Result<void> FctSend2(ara::core::Optional<ara::iam::ifc::grantqueryclient::GrantQueryResult>& result,
    const void* message,
    const std::size_t length,
    const int clientSocketDescriptor)
{
    using res = ara::core::Result<void>;
    static_cast<void>(clientSocketDescriptor);

    result.reset();

    if (length == sizeof(ara::iam::ifc::grantqueryclient::GrantQueryResult)) {
        ara::iam::ifc::grantqueryclient::GrantQueryResult temp;
        memcpy(&temp, message, sizeof(ara::iam::ifc::grantqueryclient::GrantQueryResult));
        result = temp;
    }
    return res::FromValue();
}

}  // namespace

TEST(AccessManager, OpenAndClose)
{
    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);
    Sequence sequence;

    std::unique_ptr<ara::iam::internal::ipc::IPCServerAdapterMock> queryServer
        = std::make_unique<ara::iam::internal::ipc::IPCServerAdapterMock>(0);

    EXPECT_CALL(*queryServer,
        ConnectServerSocket(ara::core::String(ara::iam::ifc::parameters::GetIPCServerPath()),
            _,
            _,
            ara::iam::ifc::parameters::kSocketType,
            _))
        .InSequence(sequence)
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::ConnectServerSocketConcrete));

    EXPECT_CALL(*queryServer, EstablishNewClientConnection(_))
        .InSequence(sequence)
        .WillRepeatedly(Invoke(queryServer.get(), &IPCServerAdapterMock::EstablishNewClientConnectionConcrete));

    EXPECT_CALL(*queryServer, CloseServerConnection())
        .InSequence(sequence)
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::CloseServerConnectionConcrete));

    std::unique_ptr<ara::iam::internal::GrantStorage> grantStorage
        = std::make_unique<ara::iam::internal::GrantStorage>();

    ara::iam::internal::AccessManager::InitServerAdapter(*queryServer, logger);

    std::unique_ptr<ara::iam::internal::AccessManager> accessManager
        = std::make_unique<ara::iam::internal::AccessManager>(std::move(queryServer), std::move(grantStorage), nullptr);

    std::thread runThread(&ara::iam::internal::AccessManager::RunEventLoop, accessManager.get());

    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    accessManager->EndEventLoop();
    runThread.join();

    // Wait until all threads are finished
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
}

TEST(AccessManager, HandleHasGrant)
{
    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    std::unique_ptr<ara::iam::internal::ipc::IPCServerAdapterMock> queryServer
        = std::make_unique<ara::iam::internal::ipc::IPCServerAdapterMock>(1);

    ara::core::Optional<ara::iam::ifc::grantqueryclient::GrantQueryResult> queryResult;

    EXPECT_CALL(*queryServer,
        ConnectServerSocket(ara::core::String(ara::iam::ifc::parameters::GetIPCServerPath()),
            _,
            _,
            ara::iam::ifc::parameters::kSocketType,
            _))
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::ConnectServerSocketConcrete));

    EXPECT_CALL(*queryServer, EstablishNewClientConnection(_))
        .WillRepeatedly(Invoke(queryServer.get(), &IPCServerAdapterMock::EstablishNewClientConnectionConcrete));

    EXPECT_CALL(*queryServer, Receive2(_, _, _))
        .WillOnce(Invoke(std::bind(FctReceive2,
            std::cref(allowedGrand),
            std::placeholders::_1,
            std::placeholders::_2,
            std::placeholders::_3)));

    EXPECT_CALL(*queryServer, Send2(_, _, _))
        .WillOnce(Invoke(std::bind(
            FctSend2, std::ref(queryResult), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)));

    EXPECT_CALL(*queryServer, CloseClientConnection(_))
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::CloseClientConnectionConcrete));

    EXPECT_CALL(*queryServer, CloseServerConnection())
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::CloseServerConnectionConcrete));

    std::unique_ptr<ara::iam::internal::GrantStorage> grantStorage
        = std::make_unique<ara::iam::internal::GrantStorage>();
    grantStorage->AppendGrant(std::make_unique<ara::iam::ifc::grant::GrantDemoFC>(allowedGrand));

    ara::iam::internal::AccessManager::InitServerAdapter(*queryServer, logger);

    std::unique_ptr<ara::iam::internal::AccessManager> accessManager
        = std::make_unique<ara::iam::internal::AccessManager>(std::move(queryServer), std::move(grantStorage), nullptr);

    std::thread runThread(&ara::iam::internal::AccessManager::RunEventLoop, accessManager.get());

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    accessManager->EndEventLoop();
    runThread.join();

    // Wait until all threads are finished
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    ASSERT_EQ(queryResult.has_value(), true);
    ASSERT_EQ(*queryResult == ara::iam::ifc::grantqueryclient::GrantQueryResult::kQueryResultHasGrant, true);
}

TEST(AccessManager, HandleHasNotGrant)
{
    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    std::unique_ptr<ara::iam::internal::ipc::IPCServerAdapterMock> queryServer
        = std::make_unique<ara::iam::internal::ipc::IPCServerAdapterMock>(1);

    ara::core::Optional<ara::iam::ifc::grantqueryclient::GrantQueryResult> queryResult;

    EXPECT_CALL(*queryServer,
        ConnectServerSocket(ara::core::String(ara::iam::ifc::parameters::GetIPCServerPath()),
            _,
            _,
            ara::iam::ifc::parameters::kSocketType,
            _))
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::ConnectServerSocketConcrete));

    EXPECT_CALL(*queryServer, EstablishNewClientConnection(_))
        .WillRepeatedly(Invoke(queryServer.get(), &IPCServerAdapterMock::EstablishNewClientConnectionConcrete));

    EXPECT_CALL(*queryServer, Receive2(_, _, _))
        .WillOnce(Invoke(std::bind(FctReceive2,
            std::cref(forbiddenGrand),
            std::placeholders::_1,
            std::placeholders::_2,
            std::placeholders::_3)));

    EXPECT_CALL(*queryServer, Send2(_, _, _))
        .WillOnce(Invoke(std::bind(
            FctSend2, std::ref(queryResult), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)));

    EXPECT_CALL(*queryServer, CloseClientConnection(_))
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::CloseClientConnectionConcrete));

    EXPECT_CALL(*queryServer, CloseServerConnection())
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::CloseServerConnectionConcrete));

    std::unique_ptr<ara::iam::internal::GrantStorage> grantStorage
        = std::make_unique<ara::iam::internal::GrantStorage>();
    grantStorage->AppendGrant(std::make_unique<ara::iam::ifc::grant::GrantDemoFC>(allowedGrand));

    ara::iam::internal::AccessManager::InitServerAdapter(*queryServer, logger);

    std::unique_ptr<ara::iam::internal::AccessManager> accessManager
        = std::make_unique<ara::iam::internal::AccessManager>(std::move(queryServer), std::move(grantStorage), nullptr);

    std::thread runThread(&ara::iam::internal::AccessManager::RunEventLoop, accessManager.get());

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    accessManager->EndEventLoop();
    runThread.join();

    // Wait until all threads are finished
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    ASSERT_EQ(queryResult.has_value(), true);
    ASSERT_EQ(*queryResult == ara::iam::ifc::grantqueryclient::GrantQueryResult::kQueryResultDoesNotHaveGrant, true);
}

TEST(AccessManager, HandleInvalidGrant)
{
    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    std::unique_ptr<ara::iam::internal::ipc::IPCServerAdapterMock> queryServer
        = std::make_unique<ara::iam::internal::ipc::IPCServerAdapterMock>(1);

    ara::core::Optional<ara::iam::ifc::grantqueryclient::GrantQueryResult> queryResult;

    EXPECT_CALL(*queryServer,
        ConnectServerSocket(ara::core::String(ara::iam::ifc::parameters::GetIPCServerPath()),
            _,
            _,
            ara::iam::ifc::parameters::kSocketType,
            _))
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::ConnectServerSocketConcrete));

    EXPECT_CALL(*queryServer, EstablishNewClientConnection(_))
        .WillRepeatedly(Invoke(queryServer.get(), &IPCServerAdapterMock::EstablishNewClientConnectionConcrete));

    EXPECT_CALL(*queryServer, Receive2(_, _, _)).WillOnce(Return(ara::core::Result<ssize_t>(0)));

    EXPECT_CALL(*queryServer, Send2(_, _, _))
        .WillOnce(Invoke(std::bind(
            FctSend2, std::ref(queryResult), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)));

    EXPECT_CALL(*queryServer, CloseClientConnection(_))
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::CloseClientConnectionConcrete));

    EXPECT_CALL(*queryServer, CloseServerConnection())
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::CloseServerConnectionConcrete));

    std::unique_ptr<ara::iam::internal::GrantStorage> grantStorage
        = std::make_unique<ara::iam::internal::GrantStorage>();
    grantStorage->AppendGrant(std::make_unique<ara::iam::ifc::grant::GrantDemoFC>(allowedGrand));

    ara::iam::internal::AccessManager::InitServerAdapter(*queryServer, logger);

    std::unique_ptr<ara::iam::internal::AccessManager> accessManager
        = std::make_unique<ara::iam::internal::AccessManager>(std::move(queryServer), std::move(grantStorage), nullptr);

    std::thread runThread(&ara::iam::internal::AccessManager::RunEventLoop, accessManager.get());

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    accessManager->EndEventLoop();
    runThread.join();

    // Wait until all threads are finished
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    ASSERT_EQ(queryResult.has_value(), true);
    ASSERT_EQ(*queryResult == ara::iam::ifc::grantqueryclient::GrantQueryResult::kQueryResultInvalidQuery, true);
}

TEST(AccessManager, HandleReceiveTimeout)
{
    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    std::unique_ptr<ara::iam::internal::ipc::IPCServerAdapterMock> queryServer
        = std::make_unique<ara::iam::internal::ipc::IPCServerAdapterMock>(1);

    EXPECT_CALL(*queryServer,
        ConnectServerSocket(ara::core::String(ara::iam::ifc::parameters::GetIPCServerPath()),
            _,
            _,
            ara::iam::ifc::parameters::kSocketType,
            _))
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::ConnectServerSocketConcrete));

    EXPECT_CALL(*queryServer, EstablishNewClientConnection(_))
        .WillRepeatedly(Invoke(queryServer.get(), &IPCServerAdapterMock::EstablishNewClientConnectionConcrete));

    EXPECT_CALL(*queryServer, Receive2(_, _, _))
        .WillOnce(Return(ara::core::Result<ssize_t>::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kTimeout)));

    EXPECT_CALL(*queryServer, CloseClientConnection(_))
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::CloseClientConnectionConcrete));

    EXPECT_CALL(*queryServer, CloseServerConnection())
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::CloseServerConnectionConcrete));

    std::unique_ptr<ara::iam::internal::GrantStorage> grantStorage
        = std::make_unique<ara::iam::internal::GrantStorage>();
    grantStorage->AppendGrant(std::make_unique<ara::iam::ifc::grant::GrantDemoFC>(allowedGrand));

    ara::iam::internal::AccessManager::InitServerAdapter(*queryServer, logger);

    std::unique_ptr<ara::iam::internal::AccessManager> accessManager
        = std::make_unique<ara::iam::internal::AccessManager>(std::move(queryServer), std::move(grantStorage), nullptr);

    std::thread runThread(&ara::iam::internal::AccessManager::RunEventLoop, accessManager.get());

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    accessManager->EndEventLoop();
    runThread.join();

    // Wait until all threads are finished
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
}

TEST(AccessManager, HandleSendError)
{
    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    std::unique_ptr<ara::iam::internal::ipc::IPCServerAdapterMock> queryServer
        = std::make_unique<ara::iam::internal::ipc::IPCServerAdapterMock>(1);

    EXPECT_CALL(*queryServer,
        ConnectServerSocket(ara::core::String(ara::iam::ifc::parameters::GetIPCServerPath()),
            _,
            _,
            ara::iam::ifc::parameters::kSocketType,
            _))
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::ConnectServerSocketConcrete));

    EXPECT_CALL(*queryServer, EstablishNewClientConnection(_))
        .WillRepeatedly(Invoke(queryServer.get(), &IPCServerAdapterMock::EstablishNewClientConnectionConcrete));

    EXPECT_CALL(*queryServer, Receive2(_, _, _))
        .WillOnce(Invoke(std::bind(FctReceive2,
            std::cref(allowedGrand),
            std::placeholders::_1,
            std::placeholders::_2,
            std::placeholders::_3)));

    EXPECT_CALL(*queryServer, Send2(_, _, _))
        .WillOnce(Return(ara::core::Result<void>::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError)));

    EXPECT_CALL(*queryServer, CloseClientConnection(_))
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::CloseClientConnectionConcrete));

    EXPECT_CALL(*queryServer, CloseServerConnection())
        .WillOnce(Invoke(queryServer.get(), &IPCServerAdapterMock::CloseServerConnectionConcrete));

    std::unique_ptr<ara::iam::internal::GrantStorage> grantStorage
        = std::make_unique<ara::iam::internal::GrantStorage>();
    grantStorage->AppendGrant(std::make_unique<ara::iam::ifc::grant::GrantDemoFC>(allowedGrand));

    ara::iam::internal::AccessManager::InitServerAdapter(*queryServer, logger);

    std::unique_ptr<ara::iam::internal::AccessManager> accessManager
        = std::make_unique<ara::iam::internal::AccessManager>(std::move(queryServer), std::move(grantStorage), nullptr);

    std::thread runThread(&ara::iam::internal::AccessManager::RunEventLoop, accessManager.get());

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    accessManager->EndEventLoop();
    runThread.join();

    // Wait until all threads are finished
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
}

TEST(AccessManager, InitGrantStorage)
{
    using ara::iam::internal::GrantStorage;
    using ara::iam::internal::AccessManager;

    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    GrantStorage grantStorage;

    TestEnvironmentComplete env;
    const bool res = AccessManager::InitGrantStorage(grantStorage, env.root.GetPath(), logger);
    ASSERT_EQ(res, true);

    ASSERT_EQ(grantStorage.GetGrantCount(), 3);
    ASSERT_EQ(grantStorage.HasGrant(env.rootApp0EtcACLGrant), true);
    ASSERT_EQ(grantStorage.HasGrant(env.rootApp1EtcACLGrant1), true);
    ASSERT_EQ(grantStorage.HasGrant(env.rootApp1EtcACLGrant2), true);
}
