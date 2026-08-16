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

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "mock/ipc_client_adapter_mock.h"
#include "ara/iam/ifc/grantqueryclient/grant_query_client_impl.h"

using ::testing::_;
using ara::iam::internal::ipc::IPCClientAdapterImplFake;
using ara::iam::internal::ipc::IPCClientAdapterImplMock;

TEST(GrantQueryClientImpl, FakeIPCHasGrant)
{
    std::unique_ptr<IPCClientAdapterImplFake> ipc_client = std::make_unique<IPCClientAdapterImplFake>();
    ara::iam::ifc::grantqueryclient::IAMGrantQueryClientImpl grant_query_client(std::move(ipc_client));
    ara::core::Result<bool> res = grant_query_client.HasGrant(IPCClientAdapterImplMock::myHasGrant);
    ASSERT_EQ(res.HasValue(), true);
    ASSERT_EQ(res.Value(), true);
}

TEST(GrantQueryClientImpl, FakeIPCHasNotGrant)
{
    std::unique_ptr<IPCClientAdapterImplFake> ipc_client = std::make_unique<IPCClientAdapterImplFake>();
    ara::iam::ifc::grantqueryclient::IAMGrantQueryClientImpl grant_query_client(std::move(ipc_client));
    ara::core::Result<bool> res = grant_query_client.HasGrant(IPCClientAdapterImplMock::myHasNotGrant);
    ASSERT_EQ(res.HasValue(), true);
    ASSERT_EQ(res.Value(), false);
}

TEST(GrantQueryClientImpl, FakeIPCMultipleCalls)
{
    std::unique_ptr<IPCClientAdapterImplFake> ipc_client = std::make_unique<IPCClientAdapterImplFake>();
    ara::iam::ifc::grantqueryclient::IAMGrantQueryClientImpl grant_query_client(std::move(ipc_client));

    const ara::core::Result<bool> res1 = grant_query_client.HasGrant(IPCClientAdapterImplMock::myHasGrant);
    ASSERT_EQ(res1.HasValue(), true);
    ASSERT_EQ(res1.Value(), true);

    const ara::core::Result<bool> res2 = grant_query_client.HasGrant(IPCClientAdapterImplMock::myHasNotGrant);
    ASSERT_EQ(res2.HasValue(), true);
    ASSERT_EQ(res2.Value(), false);

    const ara::core::Result<bool> res3 = grant_query_client.HasGrant(IPCClientAdapterImplMock::myHasGrant);
    ASSERT_EQ(res3.HasValue(), true);
    ASSERT_EQ(res3.Value(), true);
}

TEST(GrantQueryClientImpl, ConnectFailure)
{
    using ::testing::Return;
    using ::testing::Invoke;
    using ::testing::_;

    std::unique_ptr<IPCClientAdapterImplMock> ipc_client = std::make_unique<IPCClientAdapterImplMock>();

    EXPECT_CALL(*ipc_client, Connect(_, _, _, _))
        .Times(1)
        .WillRepeatedly(Return(ara::core::Result<void>::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError)));

    EXPECT_CALL(*ipc_client, Send(_, _)).Times(0);

    EXPECT_CALL(*ipc_client, Receive(_, _)).Times(0);

    ara::iam::ifc::grantqueryclient::IAMGrantQueryClientImpl grant_query_client(std::move(ipc_client));
    const ara::core::Result<bool> res = grant_query_client.HasGrant(IPCClientAdapterImplMock::myHasGrant);
    ASSERT_EQ(res.HasValue(), false);
}

TEST(GrantQueryClientImpl, SendFailure)
{
    using ::testing::Return;
    using ::testing::Invoke;
    using ::testing::_;

    std::unique_ptr<IPCClientAdapterImplMock> ipc_client = std::make_unique<IPCClientAdapterImplMock>();

    EXPECT_CALL(*ipc_client, Connect(_, _, _, _)).Times(1);

    EXPECT_CALL(*ipc_client, Send(_, _))
        .Times(1)
        .WillRepeatedly(Return(ara::core::Result<void>::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError)));

    ara::iam::ifc::grantqueryclient::IAMGrantQueryClientImpl grant_query_client(std::move(ipc_client));
    const ara::core::Result<bool> res = grant_query_client.HasGrant(IPCClientAdapterImplMock::myHasGrant);
    ASSERT_EQ(res.HasValue(), false);
}

TEST(GrantQueryClientImpl, ReceiveFailure)
{
    using ::testing::Return;
    using ::testing::Invoke;
    using ::testing::_;

    std::unique_ptr<IPCClientAdapterImplMock> ipc_client = std::make_unique<IPCClientAdapterImplMock>();

    EXPECT_CALL(*ipc_client, Connect(_, _, _, _)).Times(1);

    EXPECT_CALL(*ipc_client, Send(_, _)).Times(1);

    EXPECT_CALL(*ipc_client, Receive(_, _))
        .Times(1)
        .WillRepeatedly(Return(ara::core::Result<ssize_t>::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError)));

    ara::iam::ifc::grantqueryclient::IAMGrantQueryClientImpl grant_query_client(std::move(ipc_client));
    const ara::core::Result<bool> res = grant_query_client.HasGrant(IPCClientAdapterImplMock::myHasGrant);
    ASSERT_EQ(res.HasValue(), false);
}
