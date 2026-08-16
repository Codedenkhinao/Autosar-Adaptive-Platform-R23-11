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

#include "ara/exec/internal/process_communicator.h"
#include "ara/exec/internal/logger.h"

#include "ara/core/vector.h"

#include <sys/wait.h>
#include <poll.h>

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
        = ara::log::CreateLogger("PRCO", "ProcessCommunicator", ara::exec::internal::kLogLevel);
    return logger;
}

const timespec kPollTimeout{0, 1000000};  // 1 millisecond

}  // namespace

ProcessCommunicator::ProcessCommunicator(std::set<std::shared_ptr<Process>>& executedProcesses,
    ara::core::Vector<int>& systemComponentsPids,
    std::shared_ptr<POSIXInterface> posix)
    : executedProcesses_(executedProcesses)
    , posix_(posix)
    , systemComponentsPids_(systemComponentsPids)
{ }

void ProcessCommunicator::ProcessExecutionStateReports()
{
    CheckReportsFromProcesses();
    CheckForTerminatedProcesses();
}

void ProcessCommunicator::CheckReportsFromProcesses()
{
    ara::core::Vector<std::shared_ptr<Process>> processes(executedProcesses_.size());
    ara::core::Vector<pollfd> pollFds(processes.size());

    std::size_t i = 0;
    for (std::shared_ptr<Process> process : executedProcesses_) {
        processes[i] = process;

        pollFds[i].fd = process->GetExecStateReadEndFd();
        pollFds[i].events = POLLIN;
        pollFds[i].revents = 0;

        ++i;
    }

    sigset_t sigset;
    posix_->sigemptyset(&sigset);
    posix_->sigaddset(&sigset, SIGCHLD);

    int ret = posix_->ppoll(pollFds.data(), pollFds.size(), &kPollTimeout, &sigset);
    const bool ppollHasTimeOut = ret != -1 && ret <= 0;
    if (ppollHasTimeOut) {
        GetLogger().LogDebug() << "ppoll timed out. Returning without any ExecutionState report checking.";
        return;
    }

    const bool ppollInterruptedBySIGCHLD = ret == -1;
    if (ppollInterruptedBySIGCHLD) {
        if (errno != EINTR) {
            GetLogger().LogError() << "Failed to poll for ExecutionState reports, errno:" << errno;
        } else {
            GetLogger().LogInfo()
                << "ppoll was interrupted by SIGCHLD. Returning without any ExecutionState report checking.";
        }
        return;
    }

    for (i = 0; i < pollFds.size(); ++i) {
        if (pollFds[i].revents & POLLIN) {
            pollFds[i].revents = 0;
            processes[i]->ProcessExecutionStateReport();
        }
    }
}

ara::core::Vector<std::pair<PipeMessage, std::shared_ptr<Process>>> ProcessCommunicator::PollForStateClientRequests()
{
    ara::core::Vector<std::shared_ptr<Process>> processes(executedProcesses_.size());
    ara::core::Vector<pollfd> pollFds(processes.size());

    size_t i = 0;
    for (std::shared_ptr<Process> process : executedProcesses_) {
        processes[i] = process;

        pollFds[i].fd = process->GetStateClientRequestReadEndFd();
        pollFds[i].events = POLLIN;
        pollFds[i].revents = 0;

        ++i;
    }

    sigset_t sigset;
    posix_->sigemptyset(&sigset);
    posix_->sigaddset(&sigset, SIGCHLD);

    int ret = posix_->ppoll(pollFds.data(), pollFds.size(), &kPollTimeout, &sigset);
    const bool ppollHasTimeout = (ret != -1) && (ret <= 0);
    if (ppollHasTimeout) {
        return {};
    }

    const bool ppollInterruptedBySIGCHLD = ret == -1;
    if (ppollInterruptedBySIGCHLD) {
        if (errno != EINTR) {
            GetLogger().LogError() << "Failed to poll for State Client requests";
        }
        return {};
    }

    ara::core::Vector<std::pair<PipeMessage, std::shared_ptr<Process>>> results{};
    for (i = 0; i < pollFds.size(); ++i) {
        if (pollFds[i].revents & POLLIN) {
            pollFds[i].revents = 0;

            ara::core::Optional<PipeMessage> message = processes[i]->GetStateClientRequest();

            if (message.has_value()) {
                results.emplace_back((*message), processes[i]);
            }
        }
    }

    return results;
}

std::size_t ProcessCommunicator::CheckForTerminatedProcesses()
{
    GetLogger().LogDebug() << "Checking if there are terminated child processes";

    std::size_t terminatedCount = 0;

    // The loop will break if there is no terminated child
    while (true) {

        int wstatus;
        int waitpidResult = posix_->waitpid(&wstatus, WNOHANG);
        if (-1 == waitpidResult) {
            if (ECHILD != errno) {
                GetLogger().LogError() << "waitpid() failed with errno " << errno;
            }

            break;
        } else if (waitpidResult == 0) {
            break;
        }

        GetLogger().LogDebug() << "Process with pid" << waitpidResult << "terminated.";

        // If some child process terminated then update its status
        ++terminatedCount;

        const int childPid = waitpidResult;
        auto hasPidPredicate
            = [childPid](const std::shared_ptr<Process> process) { return process->GetPid() == childPid; };

        // look whether the terminated process is part of the executed ModelledProcesses or the SystemComponents.
        const auto execProcessesIt
            = std::find_if(executedProcesses_.cbegin(), executedProcesses_.cend(), hasPidPredicate);

        if (execProcessesIt == executedProcesses_.cend()) {
            const auto execSystemCompIt
                = std::find(systemComponentsPids_.cbegin(), systemComponentsPids_.cend(), childPid);
            if (execSystemCompIt == systemComponentsPids_.end()) {
                GetLogger().LogWarn() << "Failed to find child with pid" << childPid;
            } else {
                GetLogger().LogWarn() << "Detected Termination of a SystemComponent Process with pid" << childPid;
                systemComponentsPids_.erase(execSystemCompIt);
            }
            break;
        } else {
            GetLogger().LogDebug() << "Handling Termination of Process" << (*execProcessesIt)->GetName() << "with pid"
                                   << childPid;
            (*execProcessesIt)->HandleTermination(wstatus);
        }
    }

    return terminatedCount;
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
