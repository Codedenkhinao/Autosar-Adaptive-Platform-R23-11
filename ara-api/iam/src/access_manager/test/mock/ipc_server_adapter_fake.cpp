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

#include <thread>
#include <chrono>
#include <algorithm>
#include "ipc_server_adapter_fake.h"

namespace ara
{
namespace iam
{
namespace internal
{
namespace ipc
{

IPCServerAdapterFake::IPCServerAdapterFake(const int maxNumConnections_)
    : maxNumConnections(maxNumConnections_)
{ }

bool IPCServerAdapterFake::ConnectServerSocket(const ara::core::String& serverIPCPath,
    const timeval& sendTimeout,
    const timeval& recvTimeout,
    int type,
    bool block)
{
    static_cast<void>(serverIPCPath);
    static_cast<void>(sendTimeout);
    static_cast<void>(recvTimeout);
    static_cast<void>(type);
    static_cast<void>(block);

    IPCServerAdapterFake::CloseServerConnection();

    // lock protected
    {
        std::lock_guard<std::mutex> lock(mutex);
        isServerConnectionOpened = true;
        connectionCounter = 0;
        openedClientConnectors.clear();
    }
    return true;
}

void IPCServerAdapterFake::CloseServerConnection()
{
    std::lock_guard<std::mutex> lock(mutex);
    isServerConnectionOpened = false;
    openedClientConnectors.clear();
}

void IPCServerAdapterFake::CloseClientConnection(const int clientSocketDescriptor)
{
    std::lock_guard<std::mutex> lock(mutex);
    auto iter = std::find(openedClientConnectors.begin(), openedClientConnectors.end(), clientSocketDescriptor);
    if (iter != openedClientConnectors.end()) {
        openedClientConnectors.erase(iter);
    }
}

bool IPCServerAdapterFake::CheckConnection(const int clientSocketDescriptor) const noexcept
{
    std::lock_guard<std::mutex> lock(mutex);
    return (std::find(openedClientConnectors.begin(), openedClientConnectors.end(), clientSocketDescriptor)
        != openedClientConnectors.end());
}

int IPCServerAdapterFake::EstablishNewClientConnection(const timeval& selectTimeout)
{
    static_cast<void>(selectTimeout);

    // Prevent continous polling of this function
    std::this_thread::yield();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    std::lock_guard<std::mutex> lock(mutex);
    if (!isServerConnectionOpened || connectionCounter >= maxNumConnections) {
        return -1;
    }

    const int result = fc_offset + connectionCounter++;
    openedClientConnectors.push_back(result);
    return result;
}

ara::core::Result<pid_t> IPCServerAdapterFake::ReceiveClientPID(const int clientSocketDescriptor) const
{
    // Not not supported
    static_cast<void>(clientSocketDescriptor);
    return ara::core::Result<pid_t>::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
}

ara::core::Result<pid_t> IPCServerAdapterFake::GetPeerPID(const int clientSocketDescriptor) const
{
    // Not not supported
    static_cast<void>(clientSocketDescriptor);
    return ara::core::Result<pid_t>::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
}

ara::core::Result<ssize_t> IPCServerAdapterFake::Receive(void* buffer,
    const std::size_t buffer_size,
    const int clientSocketDescriptor) const
{
    using res = ara::core::Result<ssize_t>;

    std::this_thread::yield();

    if (!isServerConnectionOpened || !IPCServerAdapterFake::CheckConnection(clientSocketDescriptor)) {
        return res::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
    }
    return this->Receive2(buffer, buffer_size, clientSocketDescriptor);
}

ara::core::Result<void> IPCServerAdapterFake::Send(const void* message,
    const std::size_t length,
    const int clientSocketDescriptor) const
{
    using res = ara::core::Result<void>;

    std::this_thread::yield();

    if (!isServerConnectionOpened || !IPCServerAdapterFake::CheckConnection(clientSocketDescriptor)) {
        return res::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
    }
    return this->Send2(message, length, clientSocketDescriptor);
}

ara::core::Result<ssize_t> IPCServerAdapterFake::Receive2(void* buffer,
    const std::size_t buffer_size,
    const int clientSocketDescriptor) const
{
    using res = ara::core::Result<ssize_t>;
    static_cast<void>(buffer);
    static_cast<void>(buffer_size);
    static_cast<void>(clientSocketDescriptor);
    return res::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
}

ara::core::Result<void> IPCServerAdapterFake::Send2(const void* message,
    const std::size_t length,
    const int clientSocketDescriptor) const
{
    using res = ara::core::Result<void>;
    static_cast<void>(message);
    static_cast<void>(length);
    static_cast<void>(clientSocketDescriptor);
    return res::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
}

}  // namespace ipc
}  // namespace internal
}  // namespace iam
}  // namespace ara
