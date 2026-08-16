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

#ifndef ARA_EXEC_INTERNAL_LOCAL_SOCKET_H_
#define ARA_EXEC_INTERNAL_LOCAL_SOCKET_H_

#include "ara/core/string.h"

#include <sys/socket.h>
#include <sys/un.h>

namespace ara
{
namespace exec
{
namespace internal
{
/// @brief LocalSocket - wrapper for UNIX local socket
class LocalSocket
{
public:
    /// @brief Constructs LocalSocket object
    ///
    /// @param socketPath - path in the filesystem of the socket underlying special file
    /// @param removeOnExit - if set to yes, then the socket special file will be removed from filesystem while the
    ///                       object destruction
    ///
    explicit LocalSocket(const ara::core::String& socketPath, bool removeOnExit = false);
    ~LocalSocket();

    LocalSocket(LocalSocket&& other) = delete;
    LocalSocket(const LocalSocket&) = delete;
    LocalSocket& operator=(const LocalSocket& other) = delete;
    LocalSocket& operator=(LocalSocket&& other) = delete;

    /// @brief Sends a message to the socket
    ///
    /// @param message - a message to be sent
    void Send(const ara::core::String& message);

    /// @brief Blocks until there is a new message in the socket available
    ///
    /// @returns a string with received message
    ///
    ara::core::String Receive();

private:
    ara::core::String Read();

    const ara::core::String socketPath_;
    bool removeOnExit_;
    int socketFd_;
    sockaddr_un socketAddress_ = {};
    bool canReceive_ = false;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_LOCAL_SOCKET_H_
