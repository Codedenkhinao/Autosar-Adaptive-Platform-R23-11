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

#include "ara/exec/internal/local_socket.h"
#include "ara/exec/internal/constant.h"

#include "ara/log/logger.h"

#include <cerrno>
#include <cstddef>  // std::size_t
#include <cstdio>  // std::remove
#include <cstring>
#include <string>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>

namespace ara
{
namespace exec
{
namespace internal
{

namespace
{
ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("LSOC", "Execution Management Local Socket", ara::log::LogLevel::kInfo);
    return logger;
}
}  // namespace

LocalSocket::LocalSocket(const ara::core::String& socketPath, bool removeOnExit)
    : socketPath_(socketPath)
    , removeOnExit_(removeOnExit)
    , socketFd_(::socket(AF_UNIX, SOCK_DGRAM, 0))
{

    if (socketFd_ == kInvalidFileDescriptor) {
        GetLogger().LogError() << "Failed to open local socket, error:" << ::strerror(errno);
    }

    socketAddress_.sun_family = AF_UNIX;
    std::string(socketPath.data(), socketPath.size()).copy(socketAddress_.sun_path, sizeof(socketAddress_.sun_path));
}

LocalSocket::~LocalSocket()
{
    if (socketFd_ != kInvalidFileDescriptor) {
        if (::close(socketFd_) != 0) {
            GetLogger().LogError() << "Failed to close socket:" << socketPath_ << "with fd:" << socketFd_;
        }
    }

    if (removeOnExit_) {
        if (std::remove(socketPath_.c_str()) != 0) {
            GetLogger().LogError() << "Failed to remove socket:" << socketPath_;
        }
    }
}

void LocalSocket::Send(const ara::core::String& message)
{
    if (socketFd_ == kInvalidFileDescriptor) {
        GetLogger().LogError() << "Failed to send message, socket is closed";
        return;
    }

    const ssize_t bytesSent = ::sendto(socketFd_,
        message.data(),
        message.size(),
        0,
        reinterpret_cast<sockaddr*>(&socketAddress_),
        sizeof(socketAddress_));

    if (bytesSent < 0) {
        GetLogger().LogError() << "Failed to send message to local socket, error:" << ::strerror(errno);
        return;
    }

    if (static_cast<size_t>(bytesSent) != message.size()) {
        GetLogger().LogError() << "Incorrect number of bytes sent, requested:" << message.size()
                               << "sent:" << bytesSent;
        return;
    }

    GetLogger().LogDebug() << "Message successfully sent to local socket";
}

ara::core::String LocalSocket::Receive()
{
    if (!canReceive_) {
        int bind = ::bind(socketFd_, reinterpret_cast<sockaddr*>(&socketAddress_), sizeof(socketAddress_));
        if (bind != 0) {
            GetLogger().LogError() << "Failed to bind name" << socketAddress_.sun_path
                                   << "to local socket, error:" << ::strerror(errno);
            GetLogger().LogError() << "Failed to receive message in local socket";
            return "";
        }
        canReceive_ = true;
    }
    return Read();
}

ara::core::String LocalSocket::Read()
{
    if (socketFd_ == kInvalidFileDescriptor) {
        GetLogger().LogError() << "Failed to read message, socket is closed";
        return "";
    }

    constexpr size_t kBufferSize = 250u;
    char buffer[kBufferSize] = {};
    ara::core::String message;

    while (true) {
        const ssize_t bytesRead = ::read(socketFd_, buffer, kBufferSize);

        if (bytesRead < 0) {
            if (EINTR == errno) {
                GetLogger().LogDebug() << "EINTR in" << socketFd_;
                continue;
            } else {
                GetLogger().LogError() << "Failed to read from local socket, error:" << ::strerror(errno);
                return "";
            }
        }

        if ((bytesRead == 0) && message.empty()) {
            GetLogger().LogDebug() << "There is no new message in the socket" << socketFd_;
            return "";
        }

        ara::core::StringView readChunk(buffer, bytesRead);
        message += readChunk;

        if (static_cast<size_t>(bytesRead) < kBufferSize) {
            // end of message
            break;
        }
    }

    return message;
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
