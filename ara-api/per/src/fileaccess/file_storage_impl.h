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

#ifndef ARA_PER_FILEACCESS_FILE_STORAGE_IMPL_H_
#define ARA_PER_FILEACCESS_FILE_STORAGE_IMPL_H_

#include "ara/per/file_storage.h"
#include "ara/per/update.h"
#include "ara/per/fileaccess/per_managed_physical_file.h"
#include "ara/per/manifestaccess/manifest_helper.h"

#include "ara/core/map.h"

#include <mutex>

namespace ara
{
namespace per
{
enum class FileCreationStateImpl : uint32_t
{
    kDefaultCreationState = 0,
    kCreatedDuringInstallion
    = static_cast<std::underlying_type<FileCreationState>::type>(FileCreationState::kCreatedDuringInstallion),
    kCreatedDuringUpdate
    = static_cast<std::underlying_type<FileCreationState>::type>(FileCreationState::kCreatedDuringUpdate),
    kCreatedDuringReset
    = static_cast<std::underlying_type<FileCreationState>::type>(FileCreationState::kCreatedDuringReset),
    kCreatedDuringRecovery
    = static_cast<std::underlying_type<FileCreationState>::type>(FileCreationState::kCreatedDuringRecovery),
    kCreatedByApplication
    = static_cast<std::underlying_type<FileCreationState>::type>(FileCreationState::kCreatedByApplication)
};

enum class FileModificationStateImpl : uint32_t
{
    kDefaultModificationState = 0,
    kModifiedDuringUpdate
    = static_cast<std::underlying_type<FileCreationState>::type>(FileModificationState::kModifiedDuringUpdate),
    kModifiedDuringReset
    = static_cast<std::underlying_type<FileCreationState>::type>(FileModificationState::kModifiedDuringReset),
    kModifiedDuringRecovery
    = static_cast<std::underlying_type<FileCreationState>::type>(FileModificationState::kModifiedDuringRecovery),
    kModifiedByApplication
    = static_cast<std::underlying_type<FileCreationState>::type>(FileModificationState::kModifiedByApplication)
};

void UpdateFileInfo(ara::core::String const& filename,
    bool updateAccessTime,
    bool updateModificationTime,
    FileCreationStateImpl creationState,
    FileModificationStateImpl modificationState);
void RemoveAllFileInfos();
/// @brief Implementation of the FileStorage interface
///
/// The FileStorage creates objects to read or write memory blocks.
/// Which block is going to be read or written is specified by a key.
class FileStorageImpl final : public FileStorage
{
public:
    explicit FileStorageImpl();
    ~FileStorageImpl() noexcept override;

    ara::core::Result<void> Initialize(const ara::core::InstanceSpecifier& name) noexcept;

    ara::core::Result<void> Reset(const ara::core::InstanceSpecifier& name) noexcept;

    ara::core::Result<void> Recover(const ara::core::InstanceSpecifier& fs, bool recoveryOnly = false) noexcept;

    ara::core::Result<void> WriteFileWithInitContent(ara::core::String const& path,
        ara::core::Vector<FileInitData>::iterator it) noexcept;

    /// Returns a list of available files within this file storage.
    /// \return a Result, containing a list of availables files, or one of the errors
    /// defined for Persistency in PerErrc.
    ara::core::Result<ara::core::Vector<ara::core::String>> GetAllFileNames() const noexcept override;

    /// Recovers a file of this File Storage.
    ara::core::Result<void> RecoverFile(ara::core::StringView fileName) noexcept override;

    /// Resets a file with initial content in manifest.
    /// \param[in] key identifier of the file
    /// \return void
    ara::core::Result<void> ResetFile(ara::core::StringView key) noexcept override;

    /// Deletes a file with the given identifier from this accessor.
    /// \param[in] key identifier of the file
    /// \return void
    ara::core::Result<void> DeleteFile(ara::core::StringView key) noexcept override;

    /// Queries if a file is available in this file storage.
    /// \param[in] file identifier of the file
    /// \return a Result, containing true if the file exists or false if it does not
    /// or one of the errors defined for Persistency in PerErrc.
    ara::core::Result<bool> FileExists(ara::core::StringView file) const noexcept override;

    /// Returns additional information on a file of this File Storage
    ///
    /// \param[in] fileName Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// \returns A Result containing a FileInfo struct. In case of an error, it contains any of the errors defined
    /// below, or a vendor specific error.
    ara::core::Result<FileInfo> GetFileInfo(ara::core::StringView fileName) const noexcept override;

    /// Returns the space in bytes currently occupied by a file of this File Storage.
    /// \param[in] Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// \returns A Result, containing the occupied space in bytes, or one of the errors defined for Persistency in
    /// PerErrc.
    ara::core::Result<std::uint64_t> GetCurrentFileSize(ara::core::StringView fileName) const noexcept;

    ara::core::Result<UniqueHandle<ReadWriteAccessor>> OpenFileReadWrite(ara::core::StringView fileName,
        OpenMode mode,
        ara::core::Span<ara::core::Byte> buffer) noexcept override;

    ara::core::Result<UniqueHandle<ReadAccessor>> OpenFileReadOnly(ara::core::StringView fileName,
        OpenMode mode,
        ara::core::Span<ara::core::Byte> buffer) noexcept override;

    ara::core::Result<UniqueHandle<ReadWriteAccessor>> OpenFileWriteOnly(ara::core::StringView fileName,
        OpenMode mode,
        ara::core::Span<ara::core::Byte> buffer) noexcept override;

    ara::core::Vector<ara::core::String> GetAllFileNames(ara::core::String dir) const noexcept;

private:
    // protects files_
    mutable std::mutex guard_;

    ara::core::InstanceSpecifier specifier_;
    ara::core::String folder_;
    ara::core::Map<ara::core::String, ara::per::ManagedFile> files_;

    ara::core::Result<void> BuildManagedMapFromDirectory(ara::core::String dir) noexcept;
    void AddFileToStorage(const ara::core::String& dir, const ara::core::String& fileName) noexcept;
    ara::core::Result<std::int32_t> getRecoverySourceByBestEffort(const ara::core::InstanceSpecifier& fs,
        ara::core::StringView filename) noexcept;
    ara::core::Result<void> RecoverSingleFile(const ara::core::InstanceSpecifier& fs,
        ara::core::StringView fileName,
        ara::per::ManagedFile managedFile,
        bool recoveryOnly = false) noexcept;
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_FILEACCESS_FILE_STORAGE_IMPL_H_
