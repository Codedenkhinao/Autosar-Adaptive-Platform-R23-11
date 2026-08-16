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

// lookup_data has to be included first to access
// SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY
#include "ara/exec/internal/findprocess/lookup_data.h"
#include "ara/exec/internal/findprocess/lookup_app_entry_internal.h"
#include "ara/exec/internal/findprocess/lookup_meta_data.h"
#include "ara/exec/internal/findprocess/posix_shared_robust_mutex_wrapper.h"

#if (SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY)
#    include <sys/mman.h>
#    include <sys/stat.h>
#    include <sys/shm.h>
#else
#    include <array>
#    include <sstream>
#    include <sys/ipc.h>
#    include <sys/shm.h>
#    include <sys/types.h>
#endif

#include <numeric>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <mutex>
#include <stdio.h>
#include <unistd.h>

namespace ara
{
namespace exec
{
namespace internal
{
namespace findprocess
{

#if (SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY)
namespace
{
const char* sharedMemName_ = "/ara-exec_iam_lookup";  ///< Name of the posix shared memory
}
#else
namespace
{
key_t generateShmKey()
{
    // List of files/paths on which the generated key may be based
    constexpr std::array<const char*, 4> ftokFiles_ = {"/etc/system/MachineManifest.json", "/etc", "/opt", "/"};

    constexpr int shm_proj_id = '?';

    key_t key = -1;
    for (const auto& item : ftokFiles_) {
        key = ftok(item, shm_proj_id);
        if (-1 != key) {
            return key;
        }
    }
    // ftok was unable to generate any valid key
    return key;
}
}  // namespace
#endif

#if (SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY)
const char* LookupData::GetSharedMemoryID()
{
    return sharedMemName_;
}
#else
ara::core::String LookupData::GetSharedMemoryID() const
{
    std::ostringstream s;
    s << shmid_;
    return ara::core::String(s.str().c_str());
}
#endif

std::size_t LookupData::getOffsetAligned(std::size_t offset, std::size_t alignment) noexcept
{
    const std::size_t mod = (offset % alignment);
    return ((0 == mod) ? offset : offset + (alignment - mod));
}

template <typename T>
T* LookupData::getDataPtr(void* pBase, std::size_t offset) noexcept
{
    return reinterpret_cast<T*>(static_cast<char*>(pBase) + offset);
}

std::size_t LookupData::GetMinRequiredMemorySizeBytes(const ara::core::Vector<LookupAppEntry>& apps) noexcept
{
    // Obtain the total length of all strings including zero termination
    std::size_t result = 0;

    result += sizeof(LookupMetaData);

    // assume max padding (+1) is required
    result += alignof(LookupAppEntryInternal);

    // Each application needs its own instanceSpecifiers
    result += apps.size() * sizeof(LookupAppEntryInternal);

    // assume max padding (+1) is required
    result += alignof(ara::core::StringView::value_type);

    // size of all strings combined with an additional zero termination after each
    // string.
    result = std::accumulate(apps.begin(), apps.end(), result, [](std::size_t res, const auto& item) {
        return res + (sizeof(ara::core::StringView::value_type) * (item.GetProcessSpecifier().ToString().length() + 1));
    });

    return result;
}

std::size_t LookupData::GetMemAlignment() noexcept
{
    // Workaround. The base address must be aligned in
    // order to allow the placement of each of the internal
    // data structures at offset 0.
    union max_align
    {
        LookupMetaData dummy0;
        LookupAppEntryInternal dummy1;
        ara::core::StringView::value_type dummy2;
    };

    return alignof(max_align);
}

ara::core::Result<void> LookupData::LoadDirect(void* basePtr) noexcept
{
    Cleanup();
    if (nullptr != basePtr) {
        return ara::core::Result<void>::FromError(ara::exec::FindProcessErrc::kInvalidArgument);
    }
    basePtr_ = static_cast<LookupMetaData*>(basePtr);
    return ara::core::Result<void>::FromValue();
}

ara::core::Result<void> LookupData::InitDirect(void* basePtr,
    std::size_t sizeBytes,
    const ara::core::Vector<LookupAppEntry>& apps,
    ara::log::Logger* log) noexcept
{
    using Res = ara::core::Result<void>;

    Cleanup();

    // Calculate the required memory size
    const size_t requiredSize = GetMinRequiredMemorySizeBytes(apps);

    if (requiredSize > sizeBytes) {
        return Res::FromError(ara::exec::FindProcessErrc::kInvalidArgument);
    }

    basePtr_ = static_cast<LookupMetaData*>(basePtr);

    // Setup the data for the applications
    {
        auto res = init(apps, log);
        if (!res.HasValue()) {
            Cleanup();
            return res;
        }
    }

    return Res::FromValue();
}

ara::core::Result<void> LookupData::init(const ara::core::Vector<LookupAppEntry>& apps, ara::log::Logger* const log)
{
    using Res = ara::core::Result<void>;

    // Layout of the shared Memory:
    //
    //  - LookupMetaData
    //  - [optional padding for alignment]
    //  - LookupAppEntryInternal[0]
    //  - LookupAppEntryInternal[1]
    //    ...
    //  - LookupAppEntryInternal[n]
    //  - [optional padding for alignment]
    //  - <InstanceSpecififer[0]>\0
    //  - <InstanceSpecififer[1]>\0
    //    ...
    //  - <InstanceSpecififer[n]>\0
    //
    // All data except the pid values will be initialized never change its
    // value after the initialisation in this function.
    //
    // The number n is specified in the struct LookupMetaData.
    // The minimum required amount of shared memory is
    // sizeof(LookupMetaData) if no apps are registered.
    //
    // The total amount required amount of memory has to be calculated via
    // the function GetMinRequiredMemorySizeBytes, since it depends on the length
    // of the instance specifiers.
    //
    // Alignment will not be rechecked. Types intptr_t or uintptr_t or only
    // optional and may not be available on the target platform.

    static_assert(sizeof(char) == 1, "Addressing of memory positions has to be reworked");

    // Offset in bytes from the starting position.
    // Mapping of the shared data requires has to be relative to the starting
    // position. The starting position might be different for seperate instances
    // of this class.
    size_t offset = 0;

    // Set the pointer to LookupMetaData*
    char* basePtrChar = reinterpret_cast<char*>(basePtr_);

    offset += sizeof(LookupMetaData);

    // Init the Metadata
    try {
        basePtr_->Init(apps.size(), log);
    } catch (PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException&) {
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }

    // Set the pointer to the first LookupAppEntryInternal entry
    offset = getOffsetAligned(offset, alignof(LookupAppEntryInternal));
    LookupAppEntryInternal* pApp = getDataPtr<LookupAppEntryInternal>(basePtr_, offset);
    offset += apps.size() * sizeof(LookupAppEntryInternal);

    // Copy the string data to shared memory
    offset = getOffsetAligned(offset, alignof(ara::core::StringView::value_type));

    // Store the data of apps in the shared memory.
    // All contents except the ProcessSpecifier is stored as an array of type
    // LookupAppEntryInternal. The ProcessSpecifier is stored as
    // offset to basePtr in memory.
    for (size_t ui = 0; ui < apps.size(); ++ui) {
        // Pointer to first item of string
        const size_t identifierOffset = offset;

        // Copy the string data
        memcpy(&basePtrChar[offset],
            apps[ui].GetProcessSpecifier().ToString().data(),
            apps[ui].GetProcessSpecifier().ToString().length() * sizeof(ara::core::StringView::value_type));

        offset += apps[ui].GetProcessSpecifier().ToString().length() * sizeof(ara::core::StringView::value_type);

        // Append zero termination
        memset(&basePtrChar[offset], 0, sizeof(ara::core::StringView::value_type));
        offset += sizeof(ara::core::StringView::value_type);

        // Init the internal data structure.
        // ProcessSpecifier references offset to basePtr
        pApp[ui].Init(identifierOffset, apps[ui].IsPlatformApplication(), apps[ui].GetPID());
    }

    return Res::FromValue();
}

ara::core::Result<ara::core::Optional<FindProcessResult>> LookupData::FindProcess(const pid_t pid,
    ara::log::Logger* const log) const
{
    using Res = ara::core::Result<ara::core::Optional<FindProcessResult>>;

    if (nullptr == basePtr_) {

        // Not initialized
        return Res::FromError(ara::exec::FindProcessErrc::kNotInitialized);
    }

    // See init for the internal data structure
    const LookupAppEntryInternal* pApps = getDataPtr<LookupAppEntryInternal>(
        basePtr_, getOffsetAligned(sizeof(LookupMetaData), alignof(LookupAppEntryInternal)));

    // PosixSharedRobustMutexWrapper might thrown an exception
    try {
        // Acessing PID data from pApps requires locking.
        std::lock_guard<PosixSharedRobustMutexWrapper> guard(basePtr_->GetLockRef());

        for (size_t ui = 0; ui < basePtr_->GetNumAppEntries(); ++ui) {
            if (pApps[ui].GetPID() == pid) {
                return Res::FromValue(
                    FindProcessResult{ara::exec::ProcessSpecifier(pApps[ui].GetProcessSpecifier(basePtr_)),
                        pApps[ui].IsPlatformApplication()});
            }
        }
    } catch (PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException&) {
        if (log) {
            log->LogError() << "Error in " << __FUNCTION__
                            << ": Caught PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException";
        }
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }

    // PID not found
    return Res::FromValue(ara::core::nullopt);
}

ara::core::Result<ara::core::Optional<LookupAppEntry>> LookupData::FindProcessFromProcessSpecifier(
    const ara::core::StringView instance_specifier,
    ara::log::Logger* const log) const
{
    using Res = ara::core::Result<ara::core::Optional<LookupAppEntry>>;

    if (nullptr == basePtr_) {

        // Not initialized
        return Res::FromError(ara::exec::FindProcessErrc::kNotInitialized);
    }

    // See init for the internal data structure
    const LookupAppEntryInternal* pApps = getDataPtr<LookupAppEntryInternal>(
        basePtr_, getOffsetAligned(sizeof(LookupMetaData), alignof(LookupAppEntryInternal)));

    // PosixSharedRobustMutexWrapper might thrown an exception
    try {
        // Acessing pid data from pApps requires locking.
        std::lock_guard<PosixSharedRobustMutexWrapper> guard(basePtr_->GetLockRef());

        for (size_t ui = 0; ui < basePtr_->GetNumAppEntries(); ui++) {
            if (0 == instance_specifier.compare(pApps[ui].GetProcessSpecifier(basePtr_))) {
                return Res::FromValue(LookupAppEntry{
                    pApps[ui].GetProcessSpecifier(basePtr_), pApps[ui].IsPlatformApplication(), pApps[ui].GetPID()});
            }
        }
    } catch (PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException&) {
        if (log) {
            log->LogError() << "Error in " << __FUNCTION__
                            << ": Caught PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException";
        }
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }

    // PID not found
    return Res::FromValue(ara::core::nullopt);
}

ara::core::Result<void> LookupData::ResetPID(const pid_t pid, ara::log::Logger* const log)
{
    using Res = ara::core::Result<void>;

    if (nullptr == basePtr_) {
        return Res::FromError(ara::exec::FindProcessErrc::kNotInitialized);
    }

    // See init for the internal data structure
    LookupAppEntryInternal* pApps = getDataPtr<LookupAppEntryInternal>(
        basePtr_, getOffsetAligned(sizeof(LookupMetaData), alignof(LookupAppEntryInternal)));

    try {
        // Accessing PID data from pApps requires locking
        std::lock_guard<PosixSharedRobustMutexWrapper> guard(basePtr_->GetLockRef());

        resetPIDInternal(pApps, pid);
    } catch (PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException&) {
        if (log) {
            log->LogError() << "Error in " << __FUNCTION__
                            << ": Caught PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException";
        }
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }

    return Res::FromValue();
}

ara::core::Result<void> LookupData::LoadSharedMem(bool doUnlinkOnCleanup) noexcept
{
    using Res = ara::core::Result<void>;

    // Cleanup the previous state
    Cleanup();

    doUnlinkOnCleanup_ = doUnlinkOnCleanup;

#if (SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY)
    int fd = shm_open(sharedMemName_, O_RDWR, S_IRUSR | S_IRGRP | S_IROTH | S_IWUSR | S_IWGRP | S_IWOTH);

    if (-1 == fd) {
        const int err = errno;

        switch (err) {
        case EACCES:
            // Permission to shm_unlink() the shared memory object was denied.
            return Res::FromError(ara::exec::FindProcessErrc::kAccessForbidden);
            break;
        case ENOENT:
            // An attempt was made to shm_open() a name that did not exist, and
            // O_CREAT was not specified.
            return Res::FromError(ara::exec::FindProcessErrc::kSharedMemoryDoesNotExist);
            break;
        default:
            // All other reasons
            constexpr int bufSize = 20;
            char stringNum[bufSize];
            static_cast<void>(snprintf(stringNum, bufSize, "%d", bufSize));
            return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
            break;
        }
    }

    // Check if the allocated length is plausible
    // It must at least contain the struct LookupMetaData#
    // even if no applications are registered.
    struct stat attr;

    if (-1 == fstat(fd, &attr)) {
        static_cast<void>(close(fd));
        Cleanup();
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }

    // Ensure that at least the sizeof(LookupMetaData) are
    // available. This is the minimal required size which has to be allocated
    // even if no application is registered.
    if (0 > attr.st_size || sizeof(LookupMetaData) > static_cast<std::size_t>(attr.st_size)) {
        static_cast<void>(close(fd));
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }

    void* ptr = mmap(NULL, attr.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    static_cast<void>(close(fd));

    if (MAP_FAILED == ptr) {
        Cleanup();
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }

    mmapSize_ = attr.st_size;
    basePtr_ = static_cast<LookupMetaData*>(ptr);
#else
    const key_t key = generateShmKey();
    if (-1 == key) {
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }

    shmid_ = shmget(key, 0, S_IRUSR | S_IRGRP | S_IROTH | S_IWUSR | S_IWGRP | S_IWOTH);
    if (-1 == shmid_) {

        const int err = errno;
        switch (err) {
        case EACCES:
            // The user does not have permission to access the shared memory
            return Res::FromError(ara::exec::FindProcessErrc::kAccessForbidden);
            break;
        case ENOENT:
            // An attempt was made to shm_open() a name that did not exist, and
            // O_CREAT was not specified.
            return Res::FromError(ara::exec::FindProcessErrc::kSharedMemoryDoesNotExist);
            break;
        default:
            // All other reasons
            constexpr int bufSize = 20;
            char stringNum[bufSize];
            static_cast<void>(snprintf(stringNum, bufSize, "%d", bufSize));
            return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
            break;
        }
    }

    void* ptr = shmat(shmid_, nullptr, 0);
    if (reinterpret_cast<void*>(-1) == ptr) {
        Cleanup();
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }
    detachSharedMem_ = true;
    basePtr_ = static_cast<LookupMetaData*>(ptr);
#endif

    return Res::FromValue();
}

ara::core::Result<void> LookupData::CreateSharedMem(const ara::core::Vector<LookupAppEntry>& apps,
    ara::log::Logger* const log,
    bool doUnlinkOnCleanup) noexcept
{
    using Res = ara::core::Result<void>;

    // Cleanup the previous state
    Cleanup();

#if (SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY)
    const int fd = shm_open(
        sharedMemName_, O_CREAT | O_EXCL | O_RDWR, S_IRUSR | S_IRGRP | S_IROTH | S_IWUSR | S_IWGRP | S_IWOTH);

    if (-1 == fd) {
        const int err = errno;
        switch (err) {
        case EACCES:
            // Permission was denied to shm_open() name in the specified
            // mode, or O_TRUNC was specified and the caller does not have
            // write permission on the object.
            return Res::FromError(ara::exec::FindProcessErrc::kAccessForbidden);
            break;
        case EEXIST:
            // Both O_CREAT and O_EXCL were specified to shm_open() and the
            // shared memory object specified by name already exists.
            return Res::FromError(ara::exec::FindProcessErrc::kSharedMemoryAlreadyExists);
            break;
        default:
            // All other reasons
            constexpr int bufSize = 20;
            char stringNum[bufSize];
            static_cast<void>(snprintf(stringNum, bufSize, "%d", bufSize));
            return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
            break;
        }
    }

    // update doUnlinkOnCleanup_ after shm_open succeds
    doUnlinkOnCleanup_ = doUnlinkOnCleanup;

    // Calculate the required memory size
    const size_t requiredSize = GetMinRequiredMemorySizeBytes(apps);

    if (-1 == ftruncate(fd, requiredSize)) {
        static_cast<void>(close(fd));
        Cleanup();

        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }

    void* ptr = mmap(NULL, requiredSize, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    static_cast<void>(close(fd));

    if (MAP_FAILED == ptr) {
        Cleanup();
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }

    mmapSize_ = requiredSize;
    basePtr_ = static_cast<LookupMetaData*>(ptr);
#else
    const key_t key = generateShmKey();
    if (-1 == key) {
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }
    // Calculate the required memory size
    const size_t requiredSize = GetMinRequiredMemorySizeBytes(apps);

    shmid_
        = shmget(key, requiredSize, S_IRUSR | S_IRGRP | S_IROTH | S_IWUSR | S_IWGRP | S_IWOTH | IPC_CREAT | IPC_EXCL);
    if (-1 == shmid_) {
        const int err = errno;
        switch (err) {
        case EACCES:
            // Permission was denied to shm_open() name in the specified
            // mode, or O_TRUNC was specified and the caller does not have
            // write permission on the object.
            return Res::FromError(ara::exec::FindProcessErrc::kAccessForbidden);
            break;
        case EEXIST:
            // Both O_CREAT and O_EXCL were specified to shm_open() and the
            // shared memory object specified by name already exists.
            return Res::FromError(ara::exec::FindProcessErrc::kSharedMemoryAlreadyExists);
            break;
        default:
            // All other reasons
            constexpr int bufSize = 20;
            char stringNum[bufSize];
            static_cast<void>(snprintf(stringNum, bufSize, "%d", bufSize));
            return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
            break;
        }
    }

    // update doUnlinkOnCleanup_ after shmget succeds
    doUnlinkOnCleanup_ = doUnlinkOnCleanup;

    void* ptr = shmat(shmid_, nullptr, 0);
    if (reinterpret_cast<void*>(-1) == ptr) {
        Cleanup();
        return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
    }
    detachSharedMem_ = true;
    basePtr_ = static_cast<LookupMetaData*>(ptr);
#endif

    // Setup the data for the applications
    {
        auto res = init(apps, log);
        if (!res.HasValue()) {
            Cleanup();
            return res;
        }
    }

    return ara::core::Result<void>::FromValue();
}

void LookupData::Cleanup() noexcept
{
#if (SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY)
    // unmap mapped memory if required
    if (mmapSize_.has_value()) {
        static_cast<void>(munmap(basePtr_, *mmapSize_));
    }
    mmapSize_.reset();
    basePtr_ = nullptr;

    // unlink shared memory if required
    if (doUnlinkOnCleanup_) {
        static_cast<void>(shm_unlink(sharedMemName_));
    }
    doUnlinkOnCleanup_ = false;
#else
    if (detachSharedMem_ && nullptr != basePtr_) {
        static_cast<void>(shmdt(basePtr_));
    }
    detachSharedMem_ = false;
    basePtr_ = nullptr;

    // unlink shared memory if required
    if (doUnlinkOnCleanup_) {
        shmctl(shmid_, IPC_RMID, NULL);
    }
    doUnlinkOnCleanup_ = false;
    shmid_ = -1;
#endif
}

bool LookupData::UnlinkSharedMemory(void) noexcept
{
#if (SRC_ARA_EXEC_API_FIND_PROCESS_LOOKUP_DATA_USE_POSIX_SHARED_MEMORY)
    return (0 == shm_unlink(sharedMemName_));
#else
    // Create temporary instance to get shmid_ and
    // mark shmid_ as IPC_RMID.
    LookupData temp;
    if (temp.LoadSharedMem(false).HasValue()) {
        const int shmid = temp.shmid_;
        temp.Cleanup();
        if (-1 != shmid) {
            return (-1 != shmctl(shmid, IPC_RMID, NULL));
        }
    }
    return false;
#endif
}

void LookupData::ResetUnlinkOnCleanup()
{
    doUnlinkOnCleanup_ = false;
}

bool LookupData::IsInitialized() const noexcept
{
    return (nullptr != basePtr_);
}

LookupData::~LookupData() noexcept
{
    Cleanup();
}

ara::core::Result<bool> LookupData::UpdatePID(const ara::core::StringView& processSpecifier,
    const pid_t new_pid,
    const bool bResetExisting,
    ara::log::Logger* const log)
{
    using Res = ara::core::Result<bool>;

    if (nullptr == basePtr_) {
        return Res::FromError(ara::exec::FindProcessErrc::kNotInitialized);
    }

    // See init for the internal data structure
    LookupAppEntryInternal* pApps = getDataPtr<LookupAppEntryInternal>(
        basePtr_, getOffsetAligned(sizeof(LookupMetaData), alignof(LookupAppEntryInternal)));

    for (size_t ui = 0; ui < basePtr_->GetNumAppEntries(); ++ui) {

        if (0 == processSpecifier.compare(pApps[ui].GetProcessSpecifier(basePtr_))) {

            // PosixSharedRobustMutexWrapper might thrown an exception
            try {
                // Accessing PID data from pApps requires locking
                std::lock_guard<PosixSharedRobustMutexWrapper> guard(basePtr_->GetLockRef());

                // Optionally: Set to processNotRunning if the current
                // value exists pids.
                if (bResetExisting) {
                    resetPIDInternal(pApps, new_pid);
                }

                pApps[ui].SetPID(new_pid);
                return Res::FromValue(true);
            } catch (PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException&) {
                if (log) {
                    log->LogError() << "Error in " << __FUNCTION__
                                    << ": Caught PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException";
                }
                return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
            }
        }
    }

    // if this point is reached the given processSpecifier was not found.
    // However the given PID may still exist.
    if (bResetExisting) {
        // PosixSharedRobustMutexWrapper might thrown an exception
        try {
            // Accessing PID data from pApps requires locking
            std::lock_guard<PosixSharedRobustMutexWrapper> guard(basePtr_->GetLockRef());

            resetPIDInternal(pApps, new_pid);
        } catch (PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException&) {
            if (log) {
                log->LogError() << "Error in " << __FUNCTION__
                                << ": Caught PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException";
            }
            return Res::FromError(ara::exec::FindProcessErrc::kInternalError);
        }
    }
    return Res::FromValue(false);
}

void LookupData::resetPIDInternal(LookupAppEntryInternal* pApps, const pid_t pid) noexcept
{
    // Assume no further locking required. Already locked by the caller.
    for (size_t ui = 0; ui < basePtr_->GetNumAppEntries(); ++ui) {
        if (pApps[ui].GetPID() == pid) {
            pApps[ui].SetPID(LookupAppEntry::kInvalidPid);
        }
    }
}

}  // namespace findprocess
}  // namespace internal
}  // namespace exec
}  // namespace ara
