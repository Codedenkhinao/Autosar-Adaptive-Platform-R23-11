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

/// @file Fake ipc server implementation for testing

#ifndef ARA_IAM_INTERNAL_TEST_MOCK_IPC_SERVER_FAKE_H_
#define ARA_IAM_INTERNAL_TEST_MOCK_IPC_SERVER_FAKE_H_

#include <mutex>
#include <list>
#include "ara/iam/ifc/ipc/ipc_server_adapter_interface.h"

namespace ara
{
namespace iam
{
namespace internal
{
namespace ipc
{

/// @brief Interface class for IPC implementations that are to be used by the Access Manager.
class IPCServerAdapterFake : public ara::iam::ifc::ipc::IPCServerAdapterInterface
{
public:
    explicit IPCServerAdapterFake(const int maxNumConnections_);

    ~IPCServerAdapterFake() = default;

    bool ConnectServerSocket(const ara::core::String& serverIPCPath,
        const timeval& sendTimeout,
        const timeval& recvTimeout,
        int type,
        bool block) override;

    void CloseServerConnection() override;

    void CloseClientConnection(const int clientSocketDescriptor) override;

    bool CheckConnection(const int clientSocketDescriptor) const noexcept override;

    int EstablishNewClientConnection(const timeval& selectTimeout) override;

    ara::core::Result<pid_t> ReceiveClientPID(const int clientSocketDescriptor) const override;

    ara::core::Result<pid_t> GetPeerPID(const int clientSocketDescriptor) const override;

    ara::core::Result<ssize_t> Receive(void* buffer,
        const std::size_t buffer_size,
        const int clientSocketDescriptor) const override;

    ara::core::Result<void> Send(const void* message,
        const std::size_t length,
        const int clientSocketDescriptor) const override;

    // Internal mockable methods
    virtual ara::core::Result<ssize_t> Receive2(void* buffer,
        const std::size_t buffer_size,
        const int clientSocketDescriptor) const;

    virtual ara::core::Result<void> Send2(const void* message,
        const std::size_t length,
        const int clientSocketDescriptor) const;

private:
    mutable std::mutex mutex;  ///< Mutex to allow multithread usage
    bool isServerConnectionOpened = false;  ///< true, if server socket opened
    std::list<int> openedClientConnectors;  ///< List of opened connections
    const int maxNumConnections;  ///< Maximum number of opened connections
    int connectionCounter = 0;  ///< Counter to handle multiple connections
    const int fc_offset = 3;  ///< Offset for id of connection
};

}  // namespace ipc
}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_TEST_MOCK_IPC_SERVER_FAKE_H_
