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

#ifndef ARA_EXEC_INTERNAL_PIPE_READ_END_H_
#define ARA_EXEC_INTERNAL_PIPE_READ_END_H_

#include "pipe_message.h"

#include "ara/core/vector.h"

#include <memory>
#include <cstdint>
#include <vector>
#include <cstddef>

namespace ara
{
namespace exec
{
namespace internal
{

class Pipe
{
public:
    explicit Pipe(bool isParentToChild);
    ~Pipe();

    Pipe() = delete;
    Pipe(Pipe&& other);

    Pipe(const Pipe&) = delete;
    Pipe& operator=(const Pipe& other) = delete;
    Pipe& operator=(Pipe&& other) = delete;

    int GetReadEndFd() const
    {
        return pipe_[0];
    }
    int GetWriteEndFd() const
    {
        return pipe_[1];
    }

private:
    bool isParentToChild_;
    int pipe_[2];
};

class PipeOutput
{
public:
    explicit PipeOutput(int readFd);

    PipeOutput() = delete;
    PipeOutput(const PipeOutput&) = delete;
    PipeOutput(PipeOutput&&) = delete;
    PipeOutput& operator=(const PipeOutput&) = delete;
    PipeOutput& operator=(PipeOutput&&) = delete;

    std::unique_ptr<PipeMessage> Read();

private:
    const int fd_;
    size_t readBytes_;
    ara::core::Vector<std::uint8_t> buffer_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_PIPE_READ_END_H_
