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

/// @file Class to manage system calls.

#ifndef ARA_EXEC_INTERNAL_POSIX_INTERFACE_H_
#define ARA_EXEC_INTERNAL_POSIX_INTERFACE_H_

#include <sys/types.h>
#include <sched.h>
#include <poll.h>

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief Class to manage system call.

class POSIXInterface
{
public:
    virtual ~POSIXInterface()
    { }

    virtual int sched_setscheduler(pid_t pid, int policy, const struct sched_param* param);

    virtual int sched_setaffinity(pid_t pid, size_t cpusetsize, const cpu_set_t* mask);

    virtual int chdir(const char* path);

    virtual int clearenv();

    virtual int putenv(char* string);

    virtual int setenv(const char* key, const char* value, int overwrite);

    virtual int kill(pid_t pid, int sig);

    virtual pid_t fork();

    virtual int execv(const char* childPath, char* const childArgv[]);

    virtual void prctl(int option,
        unsigned long arg2 = 0,
        unsigned long arg3 = 0,
        unsigned long arg4 = 0,
        unsigned long arg5 = 0);

    virtual pid_t getpid();

    virtual int close(int fd);

    virtual int dup(int oldFd);

    virtual int dup2(int oldFd, int newFd);

    virtual pid_t waitpid(int* status, int options);

    virtual pid_t waitpid(pid_t pid, int* status, int options);

    virtual int ppoll(struct pollfd* fds, nfds_t nfds, const struct timespec* kPollTimeout, const sigset_t* sigset);

    virtual int sigemptyset(sigset_t* set);

    virtual int sigaddset(sigset_t* set, int signum);
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_POSIX_INTERFACE_H_
