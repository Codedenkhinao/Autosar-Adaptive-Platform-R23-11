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

/// @file LookupData is managing the shared data for the find process lookup
///       and is used to access the stored data.

#ifndef ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_DATA_H_
#define ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_DATA_H_

#include "ara/exec/find_process.h"
#include "ara/exec/find_process_error_domain.h"
#include "lookup_app_entry.h"
#include "ara/exec/process_specifier.h"

#include "ara/log/logger.h"
#include "ara/core/optional.h"
#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "ara/core/vector.h"

#include <sys/types.h>

namespace ara
{
namespace exec
{
namespace internal
{
namespace findprocess
{

// Forward declaration only needed
struct LookupAppEntryInternal;
struct LookupMetaData;

// Specify shared memory type. Currently
// posix shared memory is not usable due to
// https://jira.autosar.org/browse/AR-86847
//
// The tempfs system will be mounted to a different location and the
// folder in which the posix shared memory file is expected is different
// at the time of the initialization of the shared memory in em and
// the time the shared memory is opened by adaptive applications.
//
// Using a qemu setup you can compare the locations of the posix shared
// memory of vsomeip and the lookup (ara-exec_iam_lookup):
//
// bash-4.4# cd sys/fs/cgroup
// bash-4.4# ls
// ara-exec_iam_lookup  cpu  mem
// bash-4.4# cd /dev/shm/
// bash-4.4# ls
// vsomeip
//
// If filesystem_init is started before starting em
// the shared memory approach was working.
//
// Possible options
// 0 - Use system V shared memory
// 1 - Use posix shared memory (currently not usable, see above)
//
// NOTICE:
// If SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY is set to 1
// librt has to be added to linker flags.
#define SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY 0

/// @brief Main class for the mapping of pid to instance specifier.
class LookupData
{

public:
    /// @brief Construct of an uninitialized LookupData instance.
    LookupData() = default;
    LookupData(const LookupData&) = delete;
    LookupData(LookupData&&) = delete;

    /// @brief Destructor of LookupData. Closes the shared memory and (if configured) calls the system
    /// functions to remove it.
    ~LookupData();

    LookupData& operator=(const LookupData&) = delete;
    LookupData& operator=(const LookupData&&) = delete;

/// @brief Get the id or name of the shared memory object.
///
/// @returns name or id
#if (SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY)
    static const char* GetSharedMemoryID();
#else
    ara::core::String GetSharedMemoryID() const;
#endif

    /// @brief Calculated the number of bytes which have to allocated to store the data
    ///
    /// @param apps List of all adaptive applications that may be started
    /// @returns Required size in bytes
    static std::size_t GetMinRequiredMemorySizeBytes(const ara::core::Vector<LookupAppEntry>& apps) noexcept;

    /// @brief Get the required alignment of the data pointer
    ///
    /// @returns alignment
    static std::size_t GetMemAlignment() noexcept;

    /// @brief Create a shared mem object with the given data.
    ///
    /// @param apps                     List of all adaptive applications that may be started
    /// @param log                      Pointer to log if desired
    /// @param doUnlinkOnCleanup        Mark the shared object as to be delete if Cleanup is called or *this is
    ///                                 destructed
    /// @returns                        If an error occurs the error code FindProcessErrc is used
    ara::core::Result<void> CreateSharedMem(const ara::core::Vector<LookupAppEntry>& apps,
        ara::log::Logger* const log,
        bool doUnlinkOnCleanup) noexcept;

    /// @brief Initialize the given pointer with the given data.
    ///
    /// @param basePtr   Pointer
    /// @param sizeBytes Length of the allocated memory. Must be larger that the result of
    ///                  GetMinRequiredMemorySizeBytes.
    /// @param apps      List of all adaptive applications that may be started. Alignment of the pointer must be
    ///                  according to GetMemAlignment.
    /// @param log       Pointer to log if desired
    /// @returns         If an error occurs the error code FindProcessErrc is used
    ara::core::Result<void> InitDirect(void* basePtr,
        std::size_t sizeBytes,
        const ara::core::Vector<LookupAppEntry>& apps,
        ara::log::Logger* log) noexcept;

    /// @brief Load an existing shared memory.
    ///
    /// @param doUnlinkOnCleanup If true, mark the shared object as to be delete if Cleanup is called or *this is
    ///                          destructed
    /// @returns                 If an error occurs the error code  FindProcessErrc is used
    ara::core::Result<void> LoadSharedMem(bool doUnlinkOnCleanup = false) noexcept;

    /// @brief Load the data from the given pointer.
    ///
    /// @param basePtr Pointer to the data.
    /// @returns       If an error occurs the error code FindProcessErrc is used
    ///
    /// @note Only rudimentary checks are performed validate the data.
    ara::core::Result<void> LoadDirect(void* basePtr) noexcept;

    /// @brief Check if data has been loaded.
    ///
    /// @returns True if data has been loaded. False otherwise
    bool IsInitialized() const noexcept;

    /// @brief Free the loaded data. If the data has been marked to be removed the appropriate system calls are beeing
    /// called.

    void Cleanup() noexcept;

    /// @brief Disable removing of the underlying shared data.
    void ResetUnlinkOnCleanup();

    /// @brief Static function to remove the shared data.
    /// @returns true if shared data as been allocated and the remove call succeeded. false otherwise
    static bool UnlinkSharedMemory(void) noexcept;

    /// @brief Perform the lookup of the given pid.
    ///
    /// @param pid pid
    /// @param log Pointer to log if desired
    /// @returns   If the lookup is not possible (e.g. error or no shared data
    ///            access) an error code (FindProcessErrc) is returned. If
    ///            the lookup is possible but no data is found for the given pid nullopt is
    ///            returned. Otherwise  the lookup data is returned
    ara::core::Result<ara::core::Optional<FindProcessResult>> FindProcess(const pid_t pid,
        ara::log::Logger* const log) const;

    /// @brief Perform the lookup of the given process specifier.
    ///
    /// @param process_specifier  Process specifier
    /// @param log                Pointer to log if desired
    /// @returns                  If the lookup is not possible (e.g. error or no shared data
    ///                           access) an error code (FindProcessErrc) is returned. If
    ///                           the lookup is possible but no data is found for the given pid nullopt is
    ///                           returned. Otherwise  the lookup data is returned
    ara::core::Result<ara::core::Optional<LookupAppEntry>> FindProcessFromProcessSpecifier(
        const ara::core::StringView process_specifier,
        ara::log::Logger* const log) const;

    /// @brief Perform the lookup of the given instance specifier.
    ///
    /// @param process_specifier  Process specifier
    /// @param log                Pointer to log if desired
    /// @returns                  If the lookup is not possible (e.g. error or no shared data
    ///                           access) an error code (FindProcessErrc) is returned. If
    ///                           the lookup is possible but no data is found for the given pid nullopt is
    ///                           returned. Otherwise  the lookup data is returned
    inline ara::core::Result<ara::core::Optional<LookupAppEntry>> FindProcessFromProcessSpecifier(
        const ara::exec::ProcessSpecifier& process_specifier,
        ara::log::Logger* const log) const
    {
        return this->FindProcessFromProcessSpecifier(process_specifier.ToString(), log);
    }

    /// @brief Set all occurrences of given pid no terminated.
    ///
    /// @param pid                       pid
    /// @param log                       Pointer to log if desired
    /// @returns ara::core::Result<void>  If an error occurs the error code FindProcessErrc is used
    ara::core::Result<void> ResetPID(const pid_t pid, ara::log::Logger* const log);

    /// @brief Update the pid for a given processSpecifier.
    ///
    /// @param processSpecifier  Process Specifier
    /// @param new_pid           New pid of the instance specifier
    /// @param bResetExisting    true, if all other occurrences of the given pid
    ///                          are marked as terminated
    /// @param log               Pointer to log if desired
    /// @returns                 If an error occurs the error code FindProcessErrc is used
    ara::core::Result<bool> UpdatePID(const ara::core::StringView& processSpecifier,
        const pid_t new_pid,
        const bool bResetExisting,
        ara::log::Logger* const log);

    /// @brief Update the pid for a given instanceSpecifier.
    ///
    /// @param processSpecifier  Process Specifier
    /// @param new_pid           New pid of the instance specifier
    /// @param bResetExisting    true, if all other occurrences of the given pid
    ///                          are marked as terminated
    /// @param log               Pointer to log if desired
    /// @returns                 If an error occurs the error code FindProcessErrc is used
    inline ara::core::Result<bool> UpdatePID(const ara::exec::ProcessSpecifier& processSpecifier,
        const pid_t new_pid,
        const bool bResetExisting,
        ara::log::Logger* const log)
    {
        return this->UpdatePID(processSpecifier.ToString(), new_pid, bResetExisting, log);
    }

private:
    LookupMetaData* basePtr_ = nullptr;  ///< (Base pointer) of the shared memory to the
                                         ///< LookupMetaData

    bool doUnlinkOnCleanup_ = false;  ///< If not empty, unlink settings for cleanup call

#if (SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY)
    ara::core::Optional<std::size_t> mmapSize_;  ///< If not empty, unmap settings for cleanup call
#else
    int shmid_ = -1;  ///< IF of the shared memory
    bool detachSharedMem_ = false;  ///< true if shared memory must be detached on cleanup
#endif

    /// @brief Get pointer at offset
    ///
    /// @tparam Output type
    /// @param pBase   Base pointer
    /// @param offset  offset
    /// @returns T     pointer with address (offset + x)
    template <typename T>
    static T* getDataPtr(void* pBase, std::size_t offset) noexcept;

    /// @brief Get the Offset Aligned object
    ///
    /// @param offset    Base offset
    /// @param alignment Alignment
    /// @returns         offset + x with minimal non negative x with (offset + x) mod alignment == 0
    static std::size_t getOffsetAligned(std::size_t offset, std::size_t alignment) noexcept;

    /// @brief Initialize.
    ///
    /// @param apps  Applications
    /// @param log   Pointer to log if desired
    /// @returns Result with error code if an ereror occurs
    ara::core::Result<void> init(const ara::core::Vector<LookupAppEntry>& apps, ara::log::Logger* log);

    /// @brief Sets all occurrences with the given pid to marked as terminated.
    ///
    /// @param pApps Pointer to the array containing the LookupAppEntryInternal elements
    /// @param pid   pid to be set to terminated
    ///
    /// @note This function assumes that pApps can be modified an no further
    /// locking is required
    void resetPIDInternal(LookupAppEntryInternal* pApps, const pid_t pid) noexcept;
};

}  // namespace findprocess
}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_DATA_H_
