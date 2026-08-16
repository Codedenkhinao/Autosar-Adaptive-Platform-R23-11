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

/// @file PosixSharedRobustMutexWrapper acts as a wrapper for a mutex instance stored
///       in shared memory.

#ifndef ARA_EXEC_INTERNAL_FIND_PROCESS_POSIX_SHARED_ROBUST_MUTEX_WRAPPER_H_
#define ARA_EXEC_INTERNAL_FIND_PROCESS_POSIX_SHARED_ROBUST_MUTEX_WRAPPER_H_

#include "ara/log/logger.h"

#include <pthread.h>
#include <stdexcept>

namespace ara
{
namespace exec
{
namespace internal
{
namespace findprocess
{

struct PosixSharedRobustMutexWrapper
{
public:
    /// @brief Special instance of class std::exception to indicate an exception
    /// occured during the lock call.
    class PosixSharedRobustMutexWrapperException : std::exception
    {
    public:
        using std::exception::exception;
    };

    /// @brief Pseudo constructor.
    ///
    /// @note The instance is not initialized to allow the storage of the object in
    /// shared memory. The mutex is robust but not recursive. The same also applys
    /// the destructor. It a cleanup is needed call the Cleanup function.
    PosixSharedRobustMutexWrapper() = default;

    /// @brief Pseudo destructor.
    ///
    /// @note This destructor does not cleanup the unterlying data structure.
    /// If the underlying data structure has to be removed Cleanup has to be called.
    ~PosixSharedRobustMutexWrapper() = default;

    PosixSharedRobustMutexWrapper(const PosixSharedRobustMutexWrapper&) = delete;
    PosixSharedRobustMutexWrapper(PosixSharedRobustMutexWrapper&&) = delete;

    PosixSharedRobustMutexWrapper& operator=(const PosixSharedRobustMutexWrapper&) = delete;
    PosixSharedRobustMutexWrapper& operator=(PosixSharedRobustMutexWrapper&&) = delete;

    /// @brief Initializes the underlying mutex object.
    /// @param log Pointer log if logging desired
    /// @note This function is not called in the constructor.
    void Init(ara::log::Logger* log);

    /// @brief Frees the resources of the unterlying mutex object
    /// @note This function is not called in the destructor.
    /// @param log Pointer log if logging desired
    void Cleanup(ara::log::Logger* log);

    /// @brief Locks the mutex.
    ///
    /// @note: May throw an PosixSharedRobustMutexWrapperException
    void lock();

    /// @brief Unlocks the mutex.
    void unlock() noexcept;

private:
    pthread_mutex_t lock_;  ///< Underlying pthread_mutex_t data structure
};

}  // namespace findprocess
}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_FIND_PROCESS_POSIX_SHARED_ROBUST_MUTEX_WRAPPER_H_
