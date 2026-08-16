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

// #include <boost/filesystem.hpp>
// using namespace boost::filesystem;

#include "ara/phm/named_pipe.h"
#include "ara/phm/exception/errno_exception.h"
#include "ara/phm/exception/open_pipe_exception.h"

namespace ara
{
namespace phm
{
namespace internal
{

NamedPipe::NamedPipe(const std::string& pathname)
    : pathname_(pathname)
{
    if ((::mkfifo(pathname.c_str(), 0664) == -1) && (errno != EEXIST)) {
        throw OpenPipeException("Cannot create file: " + pathname);
    }
}

void NamedPipe::NamedPipeOpen(const std::string& pathname, Direction direction)
{
    int flags(0);
    switch (direction) {
    case READ:
        // O_NONBLOCK could be set if one need the file to be opened without waiting for the counterpart.
        // The flag will be removed after the call to open()

        flags |= O_RDONLY | O_NONBLOCK;
        break;
    case WRITE:
        flags |= O_WRONLY;
        break;
    default:
        std::abort();
    }

    if ((pipe_ = open(pathname.c_str(), flags)) == kInvalidFD)
        throw OpenPipeException("Cannot open file: " + pathname);
    // Remove the O_NONBLOCK flag
    if (direction == READ) {
        flags &= ~O_NONBLOCK;
        if (-1 == fcntl(pipe_, F_SETFL, flags)) {
            pipe_ = kInvalidFD;
            throw OpenPipeException(errno);
        }
    }
}

std::size_t NamedPipe::NamedPipeWrite(const void* buff, std::size_t buffSize)
{
    ssize_t bytesWritten = write(pipe_, buff, buffSize);

    if (bytesWritten == -1) {
        throw ErrnoException(errno);
    }
    return static_cast<std::size_t>(bytesWritten);
}

std::size_t NamedPipe::NamedPipeRead(void* buff, std::size_t buffSize)
{
    memset(buff, '\0', buffSize);
    ssize_t bytesRead = read(pipe_, buff, buffSize);

    if (bytesRead == -1) {
        throw ErrnoException(errno);
    }
    return static_cast<std::size_t>(bytesRead);
}

NamedPipe::~NamedPipe()
{
    if (pipe_ > 0) {
        ::close(pipe_);
    }
}

} /* namespace internal */
} /* namespace phm */
} /* namespace ara */
