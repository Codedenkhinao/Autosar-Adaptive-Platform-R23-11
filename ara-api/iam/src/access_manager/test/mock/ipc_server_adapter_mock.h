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

/// @file Mockable implementation of the ipc server

#ifndef ARA_IAM_INTERNAL_TEST_MOCK_IPC_SERVER_MOCK_H_
#define ARA_IAM_INTERNAL_TEST_MOCK_IPC_SERVER_MOCK_H_

#include <gmock/gmock.h>
#include "ipc_server_adapter_fake.h"

namespace ara
{
namespace iam
{
namespace internal
{
namespace ipc
{

class IPCServerAdapterMock : public IPCServerAdapterFake
{
public:
    explicit IPCServerAdapterMock(const int maxNumConnections_);
    ~IPCServerAdapterMock() override = default;

    using IPCServerAdapterFake::ConnectServerSocket;
    MOCK_METHOD5(ConnectServerSocket,
        bool(const ara::core::String& serverIPCPath, const timeval&, const timeval&, int, bool));

    bool ConnectServerSocketConcrete(const ara::core::String& serverIPCPath,
        const timeval& sendTimeout,
        const timeval& recvTimeout,
        int type,
        bool block);

    using IPCServerAdapterFake::CloseServerConnection;
    MOCK_METHOD0(CloseServerConnection, void());
    void CloseServerConnectionConcrete();

    using IPCServerAdapterFake::CloseClientConnection;
    MOCK_METHOD1(CloseClientConnection, void(int));
    void CloseClientConnectionConcrete(const int clientSocketDescriptor);

    // using IPCServerAdapterFake::CheckConnection;

    using IPCServerAdapterFake::EstablishNewClientConnection;
    MOCK_METHOD1(EstablishNewClientConnection, int(const timeval&));
    int EstablishNewClientConnectionConcrete(const timeval& selectTimeout);

    // using IPCServerAdapterFake::ReceiveClientPID;
    // using IPCServerAdapterFake::GetPeerPID;

    // using IPCServerAdapterFake::Receive;
    // MOCK__CONST_METHOD3(Receive, ara::core::Result<ssize_t>(void*, const std::size_t, const int));

    // using IPCServerAdapterFake::Send;
    // MOCK__CONST_METHOD3(Send, ara::core::Result<void>(void*, const std::size_t, const int));

    // Internal mockable methods
    using IPCServerAdapterFake::Receive2;
    MOCK_CONST_METHOD3(Receive2, ara::core::Result<ssize_t>(void*, const std::size_t, const int));

    using IPCServerAdapterFake::Send2;
    MOCK_CONST_METHOD3(Send2, ara::core::Result<void>(const void*, const std::size_t, const int));
};

}  // namespace ipc
}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_TEST_MOCK_IPC_SERVER_MOCK_H_
