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

#include "ara/exec/internal/pipe_write_end.h"
#include "ara/exec/internal/errno_exception.h"

#include "ara/log/logger.h"

#include <unistd.h>
#include <fcntl.h>
#include <cerrno>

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
        = ara::log::CreateLogger("PPOP", "Execution Management PipeOutput", ara::log::LogLevel::kInfo);
    return logger;
}
}  // namespace

PipeInput::PipeInput(int writeFd)
    : fd_(writeFd)
    , buffer_(PIPE_BUF)
{
    if (-1 == fd_) {
        throw Exception("Invalid argument: pipe Fd cannot be equal -1");
    }

    int flags = ::fcntl(fd_, F_GETFL);
    if (-1 == flags) {
        throw ErrnoException(errno);
    }

    // If writeFd is not write-only
    if ((flags & O_ACCMODE) != O_WRONLY) {
        throw Exception("Invalid argument: pipe Fd should be O_WRONLY");
    }

    // If flag O_NONBLOCK is set then remove it because atomic writing works only in blocking mode
    if (flags & O_NONBLOCK) {
        flags &= ~O_NONBLOCK;
        if (-1 == ::fcntl(fd_, F_SETFL, flags)) {
            throw ErrnoException(errno);
        }
    }
}

void PipeInput::Write(std::uint32_t tag, std::uint32_t length, const void* data)
{
    size_t totalBytes = 0;

    ::memcpy(buffer_.data(), &tag, sizeof(tag));
    totalBytes += sizeof(tag);

    ::memcpy(buffer_.data() + totalBytes, &length, sizeof(length));
    totalBytes += sizeof(length);

    ::memcpy(buffer_.data() + totalBytes, data, length);
    totalBytes += length;

    if (-1 == ::write(fd_, buffer_.data(), totalBytes)) {
        throw ErrnoException(errno);
    }

    ::fsync(fd_);

    GetLogger().LogDebug() << "Wrote" << length << "bytes to fd" << fd_;
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
