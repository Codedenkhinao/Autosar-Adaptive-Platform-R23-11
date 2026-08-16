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

/// @file LookupMetaData is used to store meta information in the shared memory which is independant of the number of
/// possible applications.

#ifndef ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_META_DATA_H_
#define ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_META_DATA_H_

#include "posix_shared_robust_mutex_wrapper.h"

#include "ara/log/logger.h"

namespace ara
{
namespace exec
{
namespace internal
{
namespace findprocess
{

/// @brief Meta-Data structure containing a mutex and the number of possible apps
/// that may be running.
///
/// @note The data structure may reside inside of shared memory. Therefore the
/// constructor is empty. To initialize or free resource use the Init or Cleanup
/// functions.
struct LookupMetaData
{
public:
    /// @brief Dummy Constructor. To Initialise the object call Init.
    LookupMetaData() = default;
    LookupMetaData(const LookupMetaData&) = delete;
    LookupMetaData(LookupMetaData&&) = delete;

    LookupMetaData& operator=(const LookupMetaData&) = delete;
    LookupMetaData& operator=(LookupMetaData&&) = delete;

    /// @brief Get the number of stored apps.
    ///
    /// @returns Number of stored apps
    inline std::size_t GetNumAppEntries() const noexcept
    {
        return numAppEntries_;
    }

    /// @brief Get a reference to the mutex to lock the shared data.
    ///
    /// @returns Reference to locking mutex
    inline PosixSharedRobustMutexWrapper& GetLockRef() const noexcept
    {
        return lock_;
    }

    /// @brief Initialize the object. For cleanup after init call Cleanup.
    ///
    /// @param numAppEntries Number of applications to store
    /// @param log           Pointer to log
    void Init(const std::size_t numAppEntries, ara::log::Logger* const log);

    /// @brief Cleanup the underlying data structure
    /// @param log           Pointer to log
    void Cleanup(ara::log::Logger* const log);

private:
    std::size_t numAppEntries_;  ///< Number of applications
    mutable PosixSharedRobustMutexWrapper lock_;  ///< Mutex for locking
};

}  // namespace findprocess
}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_META_DATA_H_
