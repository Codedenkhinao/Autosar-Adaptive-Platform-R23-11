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

#include "ara/exec/internal/findprocess/posix_shared_robust_mutex_wrapper.h"

#include <cerrno>

namespace ara
{
namespace exec
{
namespace internal
{
namespace findprocess
{

void PosixSharedRobustMutexWrapper::lock()
{
    // Loop to allow make consistent, unlock and
    // lock without a recursive call.
    while (true) {
        switch (::pthread_mutex_lock(&lock_)) {
        case 0:
            return;
            break;
        case EOWNERDEAD:
            if (0 != ::pthread_mutex_consistent(&lock_)) {
                ::pthread_mutex_unlock(&lock_);
                throw PosixSharedRobustMutexWrapperException();
            } else {
                // The last owner of this mutex died while holding the mutex.
                // This mutex is now owned by the caller.
                ::pthread_mutex_unlock(&lock_);

                // Retry looking with a clean mutex
                continue;
            }
            return;
            break;
        default:
            throw PosixSharedRobustMutexWrapperException();
            break;
        }
        // no code should be reached here...
    }
}

void PosixSharedRobustMutexWrapper::Init(ara::log::Logger* log)
{
    // Initialize a shared and robust mutex
    pthread_mutexattr_t attr;
    if (0 != ::pthread_mutexattr_init(&attr)) {
        if (log) {
            log->LogError() << "Error in " << __FUNCTION__ << ": pthread_mutexattr_init failed";
        }
        throw PosixSharedRobustMutexWrapperException();
    }

    if (0 != ::pthread_mutexattr_setrobust(&attr, PTHREAD_MUTEX_ROBUST)) {
        if (log) {
            log->LogError() << "Error in " << __FUNCTION__ << ": pthread_mutexattr_setrobust failed";
        }
        throw PosixSharedRobustMutexWrapperException();
    }

    if (0 != ::pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED)) {
        if (log) {
            log->LogError() << "Error in " << __FUNCTION__ << ": pthread_mutexattr_setpshared failed";
        }
        throw PosixSharedRobustMutexWrapperException();
    }

    if (0 != ::pthread_mutex_init(&lock_, &attr)) {
        if (log) {
            log->LogError() << "Error in " << __FUNCTION__ << ": pthread_mutex_init failed";
        }
        throw PosixSharedRobustMutexWrapperException();
    }

    // cleanup
    if (0 != ::pthread_mutexattr_destroy(&attr)) {
        // remove the lock instance before throwing the exception
        static_cast<void>(::pthread_mutex_destroy(&lock_));

        if (log) {
            log->LogError() << "Error in " << __FUNCTION__ << ": pthread_mutex_destroy failed";
        }
        throw PosixSharedRobustMutexWrapperException();
    }
}

void PosixSharedRobustMutexWrapper::unlock() noexcept
{
    // BasicLockable required that no exception shall be thrown
    // return value is ignored.
    static_cast<void>(::pthread_mutex_unlock(&lock_));
}

void PosixSharedRobustMutexWrapper::Cleanup(ara::log::Logger* log)
{
    if (0 != ::pthread_mutex_destroy(&lock_)) {
        if (log) {
            log->LogError() << "Error in " << __FUNCTION__ << ": pthread_mutex_destroy failed";
        }
        throw PosixSharedRobustMutexWrapperException();
    }
}

}  // namespace findprocess
}  // namespace internal
}  // namespace exec
}  // namespace ara
