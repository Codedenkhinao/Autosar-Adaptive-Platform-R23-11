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

#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/fcntl.h>
#include <sys/un.h>
#include <errno.h>

#include <cstdint>
#include <string>
#include <memory>

#include "ara/iam/internal/ipc/ipc_common.h"
#include "ara/iam/ifc/ipc/ipc_server_adapter_impl.h"

namespace ara
{
namespace iam
{
namespace ifc
{
namespace ipc
{

#define xstr(s) strxx(s)
#define strxx(s) #s

namespace
{
constexpr std::uint32_t kConnectionQueueSize = 32u;
constexpr std::uint32_t kSelectTimeoutMicroSecs = 100000u;
constexpr std::uint32_t kIoTimeoutSecs = 2u;
// constexpr int kNoConnectionAttempt = 0;
// constexpr int kInvalidDescriptor = -1;
// constexpr int kSocketError = -1;
}  // namespace

IPCServerAdapterImpl::IPCServerAdapterImpl()
    : serverSocketDescriptor_(ara::iam::internal::ipc::kInvalidDescriptor)
    , sendTimeout_({0, 0})
    , recvTimeout_({0, 0})
{
    // empty
}

IPCServerAdapterImpl::IPCServerAdapterImpl(IPCServerAdapterImpl&& other)
    : IPCServerAdapterImpl()
{
    this->operator=(std::move(other));
}

IPCServerAdapterImpl::~IPCServerAdapterImpl()
{
    CloseServerConnection();
}

IPCServerAdapterImpl& IPCServerAdapterImpl::operator=(IPCServerAdapterImpl&& other)
{
    if (&other != this) {
        CloseServerConnection();
        serverSocketDescriptor_
            = std::atomic_exchange(&other.serverSocketDescriptor_, ara::iam::internal::ipc::kInvalidDescriptor);
    }
    return *this;
}

bool IPCServerAdapterImpl::ConnectServerSocket(const ara::core::String& serverIPCPath,
    const timeval& sendTimeout,
    const timeval& recvTimeout,
    int type,
    bool block)
{
    CloseServerConnection();

    if ((serverSocketDescriptor_ = socket(AF_UNIX, type, 0)) <= ara::iam::internal::ipc::kInvalidDescriptor) {
        return false;
    }

    // Delete any previously existing socket - to avoid errors on bind()
    unlink(serverIPCPath.c_str());

    // Bind to a filesystem path
    sockaddr_un addressStruct;
    memset(&addressStruct, 0, sizeof(addressStruct));
    addressStruct.sun_family = AF_UNIX;
    strncpy(addressStruct.sun_path, serverIPCPath.data(), sizeof(addressStruct.sun_path));
    addressStruct.sun_path[sizeof(addressStruct.sun_path) - 1] = '\0';

    if (::bind(serverSocketDescriptor_, reinterpret_cast<sockaddr*>(&addressStruct), sizeof(addressStruct))
        == ara::iam::internal::ipc::kSocketError) {
        return false;
    }

    // Set the socket to listening mode
    if (listen(serverSocketDescriptor_, kConnectionQueueSize) == ara::iam::internal::ipc::kSocketError) {
        CloseServerConnection();
        return false;
    }

    if (!block) {
        // Set socket to be non-blocking
        int socketFlags = fcntl(serverSocketDescriptor_, F_GETFL);
        socketFlags |= O_NONBLOCK;
        if (-1 == fcntl(serverSocketDescriptor_, F_SETFL, socketFlags)) {
            CloseServerConnection();
            return false;
        }
    }

    sendTimeout_ = sendTimeout;
    recvTimeout_ = recvTimeout;

    return true;
}

void IPCServerAdapterImpl::CloseServerConnection()
{
    if (serverSocketDescriptor_ > ara::iam::internal::ipc::kInvalidDescriptor) {
        close(serverSocketDescriptor_);

        serverSocketDescriptor_ = ara::iam::internal::ipc::kInvalidDescriptor;
    }
}

void IPCServerAdapterImpl::CloseClientConnection(const int clientSocketDescriptor)
{
    if (clientSocketDescriptor > ara::iam::internal::ipc::kInvalidDescriptor) {
        close(clientSocketDescriptor);
    }
}

bool IPCServerAdapterImpl::CheckConnection(const int clientSocketDescriptor) const noexcept
{
    if (clientSocketDescriptor > ara::iam::internal::ipc::kInvalidDescriptor) {
        int error_code = 1;
        socklen_t error_code_size = sizeof(error_code);
        const int retval = getsockopt(clientSocketDescriptor, SOL_SOCKET, SO_ERROR, &error_code, &error_code_size);
        return (retval == 0 && error_code == 0);
    }
    return false;
}

int IPCServerAdapterImpl::EstablishNewClientConnection(const timeval& selectTimeout)
{
    const int waitResult = WaitForConnectionAttempt(selectTimeout);
    if (kNoConnectionAttempt == waitResult || ara::iam::internal::ipc::kSocketError == waitResult) {
        return ara::iam::internal::ipc::kInvalidDescriptor;
    }

    const int serverSocketDescriptor = serverSocketDescriptor_;
    if (ara::iam::internal::ipc::kInvalidDescriptor == serverSocketDescriptor) {
        return ara::iam::internal::ipc::kInvalidDescriptor;
    }

    const int clientSocketDescriptor = accept(serverSocketDescriptor, nullptr, nullptr);

#ifdef __linux__
    // Enable the transmission of credential information
    // This has to be set at an very early stage. Otherwise no valid data is transmitted.
    int passCredentials = 1u;
    static_cast<void>(
        setsockopt(clientSocketDescriptor, SOL_SOCKET, SO_PASSCRED, &passCredentials, sizeof(passCredentials)));
#endif

    if (clientSocketDescriptor > ara::iam::internal::ipc::kInvalidDescriptor) {
        AdjustSocketTimeouts(clientSocketDescriptor);
    }

    return clientSocketDescriptor;
}

int IPCServerAdapterImpl::WaitForConnectionAttempt(const timeval& selectTimeout) const noexcept
{
    // Build a descriptor set, containing only the server socket
    fd_set descriptorSet;

    const int serverSocketDescriptor = serverSocketDescriptor_;
    if (ara::iam::internal::ipc::kInvalidDescriptor == serverSocketDescriptor) {
        return -1;
    }

    FD_ZERO(&descriptorSet);
    FD_SET(serverSocketDescriptor, &descriptorSet);

    // Define the maximum waiting time
    timeval timeout = selectTimeout;

    // Note: The +1 is an actual requirement for the correct usage of select()
    return select(serverSocketDescriptor + 1, &descriptorSet, NULL, NULL, &timeout);
}

void IPCServerAdapterImpl::AdjustSocketTimeouts(const int socketDescriptor) const noexcept
{
    setsockopt(socketDescriptor, SOL_SOCKET, SO_RCVTIMEO, &recvTimeout_, sizeof(timeval));
    setsockopt(socketDescriptor, SOL_SOCKET, SO_SNDTIMEO, &sendTimeout_, sizeof(timeval));
}

ara::core::Result<pid_t> IPCServerAdapterImpl::ReceiveClientPID(const int clientSocketDescriptor) const
{
    using Res = ara::core::Result<pid_t>;

#ifdef __linux__
    // Enable the transmission of credential information
    int passCredentials = 1u;
    if (0 != setsockopt(clientSocketDescriptor, SOL_SOCKET, SO_PASSCRED, &passCredentials, sizeof(passCredentials))) {
        return Res::FromError(IPCAdapterErrc::kError);
    }
    // Buffer with the appropriate size for a control message holding ucred credential information
    char controlMessageBuffer[CMSG_SPACE(sizeof(ucred))];

    // Buffer structure for non-control data to be received with the message.
    // Necessary for technical reasons, but the contents are not used.
    std::uint8_t data;  // The received dummy data will be written into this variable
    iovec dataStructure;
    dataStructure.iov_base = &data;
    dataStructure.iov_len = sizeof(std::uint8_t);

    // Header structure pointing to both of the other buffers, among other information.
    msghdr messageHeader;
    messageHeader.msg_control = &controlMessageBuffer;
    messageHeader.msg_controllen = sizeof(controlMessageBuffer);
    messageHeader.msg_iov = &dataStructure;
    messageHeader.msg_iovlen = 1u;  // Number of elements if there was an array passed into msg_iov
    messageHeader.msg_name = nullptr;  // Could be used to receive the address of the peer socket - unneeded here
    messageHeader.msg_namelen = 0u;

    // Receive message
    const int returnValue = recvmsg(clientSocketDescriptor, &messageHeader, 0);
    if (returnValue == ara::iam::internal::ipc::kSocketError) {
        close(clientSocketDescriptor);
        return Res::FromError(IPCAdapterErrc::kError);
    }

    cmsghdr* controlMessageHeader = CMSG_FIRSTHDR(&messageHeader);

    // Verify correctness of header data
    if (controlMessageHeader == nullptr || controlMessageHeader->cmsg_len != CMSG_LEN(sizeof(ucred))
        || controlMessageHeader->cmsg_level != SOL_SOCKET || controlMessageHeader->cmsg_type != SCM_CREDENTIALS) {
        return Res::FromError(IPCAdapterErrc::kError);
    }

    // Extract credentials
    const ucred* const credentials = reinterpret_cast<ucred*>(CMSG_DATA(controlMessageHeader));

    return Res::FromValue(static_cast<pid_t>(credentials->pid));

#else
    return Res::FromError(IPCAdapterErrc::kError);
#endif
}

ara::core::Result<pid_t> IPCServerAdapterImpl::GetPeerPID(const int clientSocketDescriptor) const
{
    using Res = ara::core::Result<pid_t>;

#ifdef __linux__
    struct ucred data;
    memset(&data, 0, sizeof(data));
    socklen_t len = static_cast<socklen_t>(sizeof(struct ucred));
    if (0 == getsockopt(clientSocketDescriptor, SOL_SOCKET, SO_PEERCRED, &data, &len)) {
        return Res::FromValue(data.pid);
    } else {
        return Res::FromError(IPCAdapterErrc::kError);
    }
#else
    return Res::FromError(IPCAdapterErrc::kError);
#endif
}

ara::core::Result<ssize_t> IPCServerAdapterImpl::Receive(void* buffer,
    const std::size_t buffer_size,
    const int clientSocketDescriptor) const
{
    using Res = ara::core::Result<ssize_t>;

    if (nullptr == buffer) {
        return Res::FromError(IPCAdapterErrc::kInvalidParameters);
    }
    if (clientSocketDescriptor <= ara::iam::internal::ipc::kInvalidDescriptor) {
        return Res::FromError(IPCAdapterErrc::kNoIpcConnection);
    }

    const ssize_t bytesRead = read(clientSocketDescriptor, buffer, buffer_size);
    const int err = errno;

    if (bytesRead >= 0) {
        return bytesRead;
    }

    switch (err) {
    case EWOULDBLOCK:
        return Res::FromError(IPCAdapterErrc::kEWOULDBLOCK);
    default:
        return Res::FromError(IPCAdapterErrc::kError);
    }
}

ara::core::Result<void> IPCServerAdapterImpl::Send(const void* message,
    const std::size_t length,
    const int clientSocketDescriptor) const
{
    using Res = ara::core::Result<void>;

    if (clientSocketDescriptor <= ara::iam::internal::ipc::kInvalidDescriptor) {
        return Res::FromError(IPCAdapterErrc::kNoIpcConnection);
    }

    // In case of a closed halve opened socket the result may be SIGPIPE
    // which has to get the return value EPIPE.
    const ssize_t sentLength = write(clientSocketDescriptor, message, length);
    const int err = errno;

    if (0 <= sentLength && static_cast<std::size_t>(sentLength) == length) {
        return Res::FromValue();
    }

    switch (err) {
    case EWOULDBLOCK:
        return Res::FromError(IPCAdapterErrc::kEWOULDBLOCK);
    case EPIPE:
        return Res::FromError(IPCAdapterErrc::kEPIPE);
    default:
        return Res::FromError(IPCAdapterErrc::kError);
    }
}

}  // namespace ipc
}  // namespace ifc
}  // namespace iam
}  // namespace ara
