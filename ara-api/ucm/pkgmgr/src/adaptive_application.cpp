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

#include "adaptive_application.h"

#include <unistd.h>

#include <atomic>
#include <csignal>

#include "ara/exec/execution_client.h"
#include "ara/log/logger.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

// File descriptors for pipe ends
int AdaptiveApplication::selfpipe[2] = {0, 0};

// Atomic flag for exit after SIGTERM caught, ctor is constexpr
std::atomic_bool AdaptiveApplication::exit_requested_(false);

void AdaptiveApplication::SigTermHandler(int sig) noexcept
{
    if (sig == SIGTERM) {
        // set atomic exit flag
        exit_requested_ = true;
        // write to self pipe
        const auto ignored = write(selfpipe[PipeWritingEnd], "\0", 1);
        static_cast<void>(ignored);
    }
}

bool AdaptiveApplication::OnInitialize() noexcept
{
    return true;
}

void AdaptiveApplication::OnTerminate() const noexcept
{ }

void AdaptiveApplication::WaitUntilTermination() const noexcept
{
    log_.LogDebug() << "enter WaitUntilTermination() pkgmgr";
    // self pipe trick waiting
    while (!exit_requested_) {
        // reading from self pipe
        int buf;
        const auto ignored = read(selfpipe[PipeReadingEnd], &buf, sizeof(buf));
        static_cast<void>(ignored);
    }
    log_.LogDebug() << "exit WaitUntilTermination() pkgmgr";
}

void AdaptiveApplication::ReportRunningState() const noexcept
{
    ara::exec::ExecutionClient exec_client;
    exec_client.ReportExecutionState(ara::exec::ExecutionState::kRunning);
}

int AdaptiveApplication::Execute() noexcept
{
    if (Initialize()) {
        Run();
        Terminate();
        return EXIT_SUCCESS;
    }
    return EXIT_FAILURE;
}

bool AdaptiveApplication::Initialize() noexcept
{
    if (!OnInitialize())
        return false;
    // Creating a pipe
    if (pipe(selfpipe) == -1) {
        // Could not create a pipe for performing a classic self pipe trick
        log_.LogFatal() << "Execution stopped. Unable to create a pipe";
        return false;
    }
    struct sigaction sa;
    sa.sa_handler = SigTermHandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    // register signal handler
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        // Could not register a SIGTERM signal handler
        log_.LogFatal() << "Execution stopped. Unable to register signal handler";
        CloseSelfPipe();
        return false;
    }
    return true;
}

void AdaptiveApplication::Terminate() const noexcept
{
    OnTerminate();
    CloseSelfPipe();
}

void AdaptiveApplication::CloseSelfPipe() const noexcept
{
    close(selfpipe[PipeReadingEnd]);
    close(selfpipe[PipeWritingEnd]);
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
