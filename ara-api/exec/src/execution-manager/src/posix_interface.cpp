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

#include "ara/exec/internal/posix_interface.h"

#include <unistd.h>
#include <cstdlib>
#include <cstring>
#include <csignal>
#include <sys/prctl.h>
#include <sys/wait.h>

namespace ara
{
namespace exec
{
namespace internal
{

int POSIXInterface::sched_setscheduler(pid_t pid, int policy, const struct sched_param* param)
{
    return ::sched_setscheduler(pid, policy, param);
}

int POSIXInterface::sched_setaffinity(pid_t pid, size_t cpusetsize, const cpu_set_t* mask)
{
    return ::sched_setaffinity(pid, cpusetsize, mask);
}

int POSIXInterface::chdir(const char* path)
{
    return ::chdir(path);
}

int POSIXInterface::clearenv()
{
    return ::clearenv();
}

int POSIXInterface::putenv(char* string)
{
    return ::putenv(string);
}

int POSIXInterface::setenv(const char* key, const char* value, int overwrite)
{
    return ::setenv(key, value, overwrite);
}

int POSIXInterface::kill(pid_t pid, int sig)
{
    return ::kill(pid, sig);
}

pid_t POSIXInterface::fork()
{
    return ::fork();
}

int POSIXInterface::execv(const char* childPath, char* const childArgv[])
{
    return ::execv(childPath, childArgv);
}

void POSIXInterface::prctl(int option, unsigned long arg2, unsigned long arg3, unsigned long arg4, unsigned long arg5)
{
    ::prctl(option, arg2, arg3, arg4, arg5);
}

pid_t POSIXInterface::getpid()
{
    return ::getpid();
}

int POSIXInterface::close(int fd)
{
    return ::close(fd);
}

int POSIXInterface::dup(int oldFd)
{
    return ::dup(oldFd);
}

int POSIXInterface::dup2(int oldFd, int newFd)
{
    return ::dup2(oldFd, newFd);
}

pid_t POSIXInterface::waitpid(int* status, int options)
{
    return this->waitpid(-1, status, options);
}

pid_t POSIXInterface::waitpid(pid_t pid, int* status, int options)
{
    return ::waitpid(pid, status, options);
}

int POSIXInterface::ppoll(struct pollfd* fds, nfds_t nfds, const struct timespec* kPollTimeout, const sigset_t* sigset)
{
    return ::ppoll(fds, nfds, kPollTimeout, sigset);
}

int POSIXInterface::sigemptyset(sigset_t* sigset)
{
    return ::sigemptyset(sigset);
}

int POSIXInterface::sigaddset(sigset_t* sigset, int signum)
{
    return ::sigaddset(sigset, signum);
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
