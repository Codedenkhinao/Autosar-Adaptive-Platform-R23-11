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

#include "ara/exec/internal/pipe_read_end.h"
#include "ara/exec/internal/errno_exception.h"
#include "ara/exec/execution_client.h"
#include "ara/exec/internal/constant.h"

#include "ara/log/logger.h"

#include <cstring>
#include <cerrno>
#include <climits>
#include <fcntl.h>
#include <unistd.h>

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

PipeOutput::PipeOutput(int readFd)
    : fd_(readFd)
    , readBytes_(0U)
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
    if ((flags & O_ACCMODE) != O_RDONLY) {
        throw Exception("Invalid argument: pipe Fd should be O_RDONLY");
    }
}

std::unique_ptr<PipeMessage> PipeOutput::Read()
{
    ExecutionState state;

    // Create a result
    std::unique_ptr<PipeMessage> result = std::make_unique<PipeMessage>();
    result->header.tag = ara::exec::internal::ExecutionClientOperation::kReportExecutionState;
    result->header.length = sizeof(state);
    result->data.emplace_back(static_cast<std::uint8_t>(ExecutionState::kRunning));
    return result;
}

Pipe::Pipe(bool isParentToChild)
    : isParentToChild_(isParentToChild)
    , pipe_{-1, -1}
{
    // TODO: check and reduce the pipe buffer to 1 page

    // Note:
    //   * pipe_[0] refers to the read end of the pipe
    //   * pipe_[1] refers to the write end of the pipe.
    if (-1 == ::pipe2(pipe_, O_DIRECT | O_CLOEXEC)) {
        throw ErrnoException(errno);
    }

    int& readEndFd = pipe_[0];

    int readEndFlags = ::fcntl(readEndFd, F_GETFD);
    if (-1 == readEndFlags) {
        ::close(pipe_[0]);
        ::close(pipe_[1]);
        throw ErrnoException(errno);
    }

    if (-1 == ::fcntl(readEndFd, F_SETFL, readEndFlags | O_NONBLOCK)) {
        ::close(pipe_[0]);
        ::close(pipe_[1]);
        throw ErrnoException(errno);
    }
}

Pipe::~Pipe()
{
    if (pipe_[0] != -1) {
        ::close(pipe_[0]);
    }

    if (pipe_[1] != -1) {
        ::close(pipe_[1]);
    }
}

Pipe::Pipe(Pipe&& other)
    : isParentToChild_(other.isParentToChild_)
    , pipe_{other.pipe_[0], other.pipe_[1]}
{
    other.pipe_[0] = -1;
    other.pipe_[1] = -1;
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
