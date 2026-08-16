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
#include <sys/un.h>
#include <sys/errno.h>
#include <unistd.h>
#include <string>
#include <memory>

#include "ara/iam/internal/ipc/ipc_common.h"
#include "ara/iam/ifc/ipc/ipc_client_adapter_impl.h"

namespace ara
{
namespace iam
{
namespace ifc
{
namespace ipc
{

IPCClientAdapterImpl::IPCClientAdapterImpl()
    : /* IPCClientAdapterInterface(), */
    socketDescriptor_(ara::iam::internal::ipc::kInvalidDescriptor)
{ }

IPCClientAdapterImpl::~IPCClientAdapterImpl()
{
    Disconnect();
}

void IPCClientAdapterImpl::Disconnect() noexcept
{
    if (socketDescriptor_ > ara::iam::internal::ipc::kInvalidDescriptor) {
        close(socketDescriptor_);
        socketDescriptor_ = ara::iam::internal::ipc::kInvalidDescriptor;
    }
}

ara::core::Result<void> IPCClientAdapterImpl::Connect(const ara::core::String& serverIPCPath,
    const timeval& sendTimeout,
    const timeval& recvTimeout,
    const int type)
{
    using Res = ara::core::Result<void>;

    // Clean up any remaining connection
    Disconnect();

    // Get a new socket
    if ((socketDescriptor_ = socket(AF_UNIX, type, 0)) <= ara::iam::internal::ipc::kInvalidDescriptor) {
        return Res::FromError(IPCAdapterErrc::kError);
    }

    AdjustSocketTimeouts(sendTimeout, recvTimeout);
    Res res = ConnectSocketToServer(serverIPCPath);
    if (!res.HasValue()) {
        // Clean up any remaining connection
        Disconnect();
    }
    return res;
}

void IPCClientAdapterImpl::AdjustSocketTimeouts(const timeval& sendTimeout, const timeval& recvTimeout) const noexcept
{
    setsockopt(socketDescriptor_, SOL_SOCKET, SO_SNDTIMEO, &sendTimeout, sizeof(timeval));
    setsockopt(socketDescriptor_, SOL_SOCKET, SO_RCVTIMEO, &recvTimeout, sizeof(timeval));
}

bool IPCClientAdapterImpl::CheckConnection() const
{
    if (socketDescriptor_ > ara::iam::internal::ipc::kInvalidDescriptor) {
        int error_code = 1;
        socklen_t error_code_size = sizeof(error_code);
        const int retval = getsockopt(socketDescriptor_, SOL_SOCKET, SO_ERROR, &error_code, &error_code_size);
        return (retval == 0 && error_code == 0);
    }
    return false;
}

ara::core::Result<void> IPCClientAdapterImpl::ConnectSocketToServer(const ara::core::String& serverIPCPath) const
{
    using Res = ara::core::Result<void>;

    sockaddr_un addressStruct;
    memset(&addressStruct, 0, sizeof(addressStruct));
    addressStruct.sun_family = AF_UNIX;

    strncpy(addressStruct.sun_path, serverIPCPath.c_str(), sizeof(addressStruct.sun_path));
    addressStruct.sun_path[sizeof(addressStruct.sun_path) - 1] = '\0';

    const int res = connect(socketDescriptor_, reinterpret_cast<sockaddr*>(&addressStruct), sizeof(addressStruct));

    if (res == ara::iam::internal::ipc::kInvalidDescriptor) {
        const int err = errno;
        switch (err) {
        case EACCES:
        case EPERM:
            return Res::FromError(IPCAdapterErrc::kAccessError);
        case ETIMEDOUT:
            return Res::FromError(IPCAdapterErrc::kTimeout);
        default:
            return Res::FromError(IPCAdapterErrc::kError);
        }
    }
    return Res::FromValue();
}

ara::core::Result<void> IPCClientAdapterImpl::SendCredentials()
{
    using Res = ara::core::Result<void>;

#ifdef __linux__
    // Buffer structure for non-control data to be sent with the message.
    // Necessary for technical reasons, but the contents are not used.
    std::uint8_t dummyData = 0u;
    iovec dataStructure;
    dataStructure.iov_base = &dummyData;
    dataStructure.iov_len = sizeof(std::uint8_t);

    // Header structure for the message, pointing to the buffer and implicitly including credential information.
    msghdr messageHeader;
    messageHeader.msg_control = nullptr;  // The control structure is automatically filled with correct credentials
    messageHeader.msg_controllen = 0u;
    messageHeader.msg_iov = &dataStructure;
    messageHeader.msg_iovlen = 1u;
    messageHeader.msg_name = nullptr;
    messageHeader.msg_namelen = 0u;

    const int sendResult = sendmsg(socketDescriptor_, &messageHeader, 0);
    if (sendResult == ara::iam::internal::ipc::kSocketError) {
        return Res::FromError(IPCAdapterErrc::kCommunicationError);
    } else {
        return Res::FromValue();
    }
#else
    return Res::FromError(IPCAdapterErrc::kError);
#endif
}

ara::core::Result<ssize_t> IPCClientAdapterImpl::Receive(void* buffer, const std::size_t buffer_size) const
{
    using Res = ara::core::Result<ssize_t>;

    if (nullptr == buffer) {
        return Res::FromError(IPCAdapterErrc::kInvalidParameters);
    }
    if (socketDescriptor_ <= ara::iam::internal::ipc::kInvalidDescriptor) {
        return Res::FromError(IPCAdapterErrc::kNoIpcConnection);
    }

    const ssize_t bytesRead = read(socketDescriptor_, buffer, buffer_size);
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

ara::core::Result<void> IPCClientAdapterImpl::Send(const void* message, const std::size_t length) const
{
    using Res = ara::core::Result<void>;

    if (socketDescriptor_ <= ara::iam::internal::ipc::kInvalidDescriptor) {
        return Res::FromError(IPCAdapterErrc::kNoIpcConnection);
    }

    // In case of a closed halve opened socket the result may be SIGPIPE
    // which has to get the return value EPIPE.
    const ssize_t sentLength = write(socketDescriptor_, message, length);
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
