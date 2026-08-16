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

#include "gmock/gmock.h"
#include "ara/exec/internal/posix_interface.h"

namespace test
{

class POSIXInterfaceMock : public ara::exec::internal::POSIXInterface
{
public:
    MOCK_METHOD(int, sched_setscheduler, (pid_t, int, const struct sched_param*));
    MOCK_METHOD(int, sched_setaffinity, (pid_t, size_t, const cpu_set_t*));
    MOCK_METHOD(int, chdir, (const char*));
    MOCK_METHOD(int, clearenv, ());
    MOCK_METHOD(int, putenv, (char*));
    MOCK_METHOD(int, setenv, (const char*, const char*, int));
    MOCK_METHOD(int, kill, (pid_t, int));
    MOCK_METHOD(pid_t, fork, ());
    MOCK_METHOD(int, execv, (const char*, char* const[]));
    MOCK_METHOD(void, prctl, (int, unsigned long, unsigned long, unsigned long, unsigned long));
    MOCK_METHOD(pid_t, getpid, ());
    MOCK_METHOD(int, close, (int));
    MOCK_METHOD(int, dup, (int));
    MOCK_METHOD(int, dup2, (int, int));
    MOCK_METHOD(pid_t, waitpid, (int*, int));
    MOCK_METHOD(pid_t, waitpid, (pid_t, int*, int));
    MOCK_METHOD(int, ppoll, (struct pollfd*, nfds_t, const struct timespec*, const sigset_t*));
    MOCK_METHOD(int, sigemptyset, (sigset_t*));
    MOCK_METHOD(int, sigaddset, (sigset_t*, int));
};
}  // namespace test
