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

#include "smtool_interaction/smtool_server.h"
#include "constants.h"
#include "ara/log/logger.h"

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <sys/fcntl.h>
#include <sys/poll.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <thread>
#include <unistd.h>

namespace apd
{
namespace sm
{

namespace
{

ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger = ara::log::CreateLogger("SMSS", "SmtoolServer");
    return logger;
}

}  // namespace

SmtoolServer::~SmtoolServer()
{
    if (isRunning_) {
        isRunning_ = false;
        listenerThread_.join();
        CloseAndRemovePipe(kInputPipePath, inputPipeFd_);
        CloseAndRemovePipe(kOutputPipePath, outputPipeFd_);
    }
}

void SmtoolServer::Run()
{
    if (!isRunning_) {
        isRunning_ = true;

        // create named pipes for communication with smtool clients
        for (auto pipePath : {kInputPipePath, kOutputPipePath}) {
            if (::mkfifo(pipePath, kDefaultPipeMode) != 0) {
                Log().LogError() << "Failed to create pipe:" << pipePath;
                return;
            }
        }

        listenerThread_ = std::thread(&SmtoolServer::ListenerThreadFunc, this);
    }
}

void SmtoolServer::ListenerThreadFunc()
{

    pollfd pollFileDescriptor{};
    pollFileDescriptor.events = POLLIN;

    while (isRunning_) {
        if (inputPipeFd_ == kInvalidFileDescriptor) {
            // open fifo for reading requests from smtool clients
            int inputPipeFlags = (O_RDONLY | O_NONBLOCK);
            inputPipeFd_ = ::open(kInputPipePath, inputPipeFlags);

            if (inputPipeFd_ == kInvalidFileDescriptor) {
                if ((errno == EWOULDBLOCK) || (errno == EAGAIN)) {
                    Log().LogDebug() << "EWOULDBLOCK/EAGAIN in input pipe";
                } else {
                    Log().LogError() << "Failed to open input pipe:" << ::strerror(errno);
                }

                std::this_thread::sleep_for(std::chrono::seconds(1));
                continue;
            }

            // remove O_NONBLOCK flag
            inputPipeFlags &= ~O_NONBLOCK;
            if (::fcntl(inputPipeFd_, F_SETFL, inputPipeFlags) == -1) {
                Log().LogError() << "Failed to change input pipe flags:" << ::strerror(errno);
            }
        }

        pollFileDescriptor.fd = inputPipeFd_;
        int pollResult = ::poll(&pollFileDescriptor, kFileDescriptorsCount, kPollTimeoutMs);

        // open fifo for writing response before reading the command to avoid read failure at the other end
        OpenOutputPipe();

        if (pollResult < 0) {
            Log().LogError() << "Failed to receive message, an error occurred";
            continue;
        }

        const ara::core::String messageReceived = ReadMessage();

        if (messageReceived.empty()) {
            return;
        }

        const ara::core::String responseMessage = commandHandler_.HandleCommand(messageReceived);

        WriteMessage(responseMessage);

        // the output fifo is not usable after closing it by the other end
        CloseOutputPipe();
    }
}

void SmtoolServer::OpenOutputPipe()
{
    if (outputPipeFd_ != kInvalidFileDescriptor) {
        Log().LogInfo() << "Output pipe is already open";
        return;
    }

    outputPipeFd_ = ::open(kOutputPipePath, O_WRONLY);
    if (outputPipeFd_ == kInvalidFileDescriptor) {
        Log().LogError() << "Failed to open output pipe";
    }
}

void SmtoolServer::CloseOutputPipe()
{
    if (outputPipeFd_ == kInvalidFileDescriptor) {
        Log().LogInfo() << "Output pipe is already closed";
        return;
    }

    if (::close(outputPipeFd_) == 0) {
        outputPipeFd_ = kInvalidFileDescriptor;
    } else {
        Log().LogError() << "Failed to close output pipe";
    }
}

void SmtoolServer::CloseAndRemovePipe(const char* pipePath, int& pipeFd)
{
    if (pipeFd != kInvalidFileDescriptor) {
        if (::close(pipeFd) != 0) {
            Log().LogError() << "Failed to close pipe:" << pipePath << "with fd:" << pipeFd;
        } else {
            pipeFd = kInvalidFileDescriptor;
        }
    }

    if (std::remove(pipePath) != 0) {
        Log().LogError() << "Failed to remove pipe:" << pipePath;
    }
}

ara::core::String SmtoolServer::ReadMessage()
{
    if (inputPipeFd_ == kInvalidFileDescriptor) {
        Log().LogError() << "Failed to read message, input pipe is closed";
        return "";
    }

    char buffer[kBufferSize] = {};
    ara::core::String message;

    while (true) {

        const ssize_t bytesRead = ::read(inputPipeFd_, buffer, kBufferSize);

        if ((bytesRead == 0) && message.empty()) {
            // pipe is closed at the other side or there is no new message
            Log().LogVerbose() << "There is no new message in the pipe";
            return "";
        }

        if (bytesRead < 0) {
            Log().LogError() << "Failed to receive message, reading from pipe failed";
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

void SmtoolServer::WriteMessage(const ara::core::String& message)
{
    if (outputPipeFd_ == kInvalidFileDescriptor) {
        Log().LogError() << "Failed to send message, output pipe is closed";
        return;
    }

    const ssize_t bytesWritten = ::write(outputPipeFd_, message.data(), message.size());

    if (static_cast<size_t>(bytesWritten) != message.size()) {
        Log().LogError() << "Failed to send message, writing to pipe failed";
    }
}

}  // namespace sm
}  // namespace apd
