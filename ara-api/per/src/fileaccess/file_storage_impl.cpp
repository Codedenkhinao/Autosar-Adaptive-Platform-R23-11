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

#include "file_storage_impl.h"
#include "update_persistency.h"
#include "file_redundancy.h"
#include "checksum_calculator.h"
#include "compare_versions.h"
#include "file_stream.h"
#include "std_ios_base_adapter.h"
#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/utility/shared_objects_registry.h"
#include "ara/per/utility/logging.h"

#include "ara/per/test/file/file_helper.h"
#include "ara/core/abort.h"

#include <sys/stat.h>
#include <boost/filesystem.hpp>
#include <chrono>
#include <algorithm>
#include <numeric>  // for std::accumulate

#define SECTONANOSEC 1000000000
namespace fs = boost::filesystem;
using boost::system::error_code;
using ara::core::String;
using ara::core::StringView;
using ara::core::Result;
using ara::core::Vector;
using ara::per::utility::logger;
constexpr auto kRedundantFileSuffix = ".copy";

namespace
{
String GetFullFilePath(String const& folder, String const& file)
{
    String path = folder + String("/") + file;
    return fs::weakly_canonical(fs::path(path.c_str())).string();
}
uint64_t GetCurrentEpochInNanoseconds()
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch())
        .count();
}
}  // namespace

namespace ara
{
namespace per
{
utility::SharedObjectsRegistry<FileStorageImpl, FileStorage>& g_factoriesRegistry();
utility::SharedObjectsRegistry<FileStorageImpl, FileStorage>& g_factoriesRegistry()
{
    static utility::SharedObjectsRegistry<FileStorageImpl, FileStorage> factoriesRegistry;
    return factoriesRegistry;
}
utility::SharedObjectsRegistry<KeyValueStorageImpl, KeyValueStorage>& g_kvsRegistry();
ara::core::Map<ara::core::String, ara::per::FileInfo> g_fileinfos;

/// @uptrace{SWS_PER_00221, 6602963295713470671c01f9e4e199840c6f4d5b}
/// @uptrace{SWS_PER_00382, c75637123551af8cc51d76aae1d4364669fd4d1e}
/// @uptrace{SWS_PER_00386, 32595d729558e7328caa79912fe5f494e6a14a21}
/// @uptrace{SWS_PER_00387, aab4558d8b062d309db21b4fed0fc40cb593d714}
/// @uptrace{SWS_PER_00396, b1bfcf2b21a4f9aa396ca87e85ad38695fbda4e2}
/// @uptrace{SWS_PER_00446, 615c3ea368cfc52e7791a0dfd269a738df33f638}
/// @uptrace{SWS_PER_00471, 2037f0aac4a1971db64a4ce64b5a47737e69b5f3}
/// @uptrace{SWS_PER_00556, cd09cd021357dc6d452aa4872c8b460fcf56eac3}
Result<SharedHandle<FileStorage>> OpenFileStorage(const ara::core::InstanceSpecifier& port) noexcept
{
    if (g_kvsRegistry().kvs_instances_.empty() && g_factoriesRegistry().filestorage_instances_.empty()) {
        UpdatePer::InstallAllKeyValueStorages();
        UpdatePer::InstallAllFileStorages();
    }

    String execVersion = ManifestHelper::GetExecutableVersion();
    String softVersion = ManifestHelper::GetSoftwareClusterVersion();
    String storedExecVersion = UpdatePer::ReadFromFile("perexecversion");
    String storedSoftVersion = UpdatePer::ReadFromFile("persoftwareclusterversion");

    if ((utils::CompareVersions(softVersion, storedSoftVersion).Value()) > 0) {
        UpdatePer::CreateBackup();
        UpdatePer::UpdateAllKeyValueStorages();
        UpdatePer::UpdateAllFileStorages();
        if ((utils::CompareVersions(execVersion, storedExecVersion).Value()) > 0) {
            if (dataUpdatecallback())
                UpdatePer::InvokeDataUpdateCallback(execVersion);
        }
    }
    if ((utils::CompareVersions(softVersion, storedSoftVersion).Value()) == 0) {
        UpdatePer::RemoveBackup();
    }
    if ((utils::CompareVersions(softVersion, storedSoftVersion).Value()) < 0) {
        String backupSoftVersion = UpdatePer::ReadFromFile("persoftwareclusterversion-backup");
        if ((utils::CompareVersions(softVersion, backupSoftVersion).Value()) == 0) {
            UpdatePer::RestoreBackup();
        } else {
            ResetPersistency();
            UpdatePer::InstallAllKeyValueStorages();
            UpdatePer::InstallAllFileStorages();
        }
    }
    auto path = ManifestHelper::GetPortPath(port);
    String folder_ = fs::weakly_canonical(fs::path(path.Value().c_str())).string();
    auto object = std::make_unique<FileStorageImpl>();
    auto listOfFiles = object->GetAllFileNames(folder_);
    for (String file : listOfFiles) {
        if (!utils::isPadFileName(file) && !utils::isRedundantFileName(file)) {
            auto isIntegral = utils::CheckMOutOfNCopies(port, GetFullFilePath(folder_, file).c_str());
            if (!isIntegral) {
                logger().LogError() << "File validation failed for file: " << GetFullFilePath(folder_, String(file));
                return Result<SharedHandle<FileStorage>>::FromError(PerErrc::kValidationFailed);
            }
        }
    }
    // When this code is reached, CheckMOutOfNCopies for every file succeeded, so the recovery of redundant data should
    // be done
    object->Recover(port, true);
    return g_factoriesRegistry().Get(port);
}

/// @uptrace{SWS_PER_00546, 073aab732a4508ce93b38114ffbcf96477d5d9eb}
Result<void> ResetAllFiles(const ara::core::InstanceSpecifier& port) noexcept
{
    if (g_factoriesRegistry().HasObject(port)) {
        logger().LogError() << "Specifier <" << port.ToString() << "> is still busy";
        return Result<void>::FromError(PerErrc::kResourceBusy);
    }
    auto object = std::make_unique<FileStorageImpl>();
    return object->Reset(port);
}

/// @uptrace{SWS_PER_00546, 073aab732a4508ce93b38114ffbcf96477d5d9eb}
Result<void> RecoverAllFiles(const ara::core::InstanceSpecifier& fs) noexcept
{
    if (g_factoriesRegistry().HasObject(fs)) {
        logger().LogError() << "Specifier <" << fs.ToString() << "> is still busy";
        return Result<void>::FromError(PerErrc::kResourceBusy);
    }
    auto object = std::make_unique<FileStorageImpl>();
    return object->Recover(fs);
}

/// @uptrace{SWS_PER_00492, f894cccdbf933188fa902574e80ce609b49e8b71}
Result<std::uint64_t> GetCurrentFileStorageSize(const ara::core::InstanceSpecifier& port) noexcept
{
    std::size_t size = 0;
    auto proxy = std::make_unique<FileStorageImpl>();
    proxy->Initialize(port);

    auto keysResult = proxy->GetAllFileNames();
    if (keysResult.HasValue()) {
        auto keys = std::move(keysResult).Value();
        for (auto const& fileName : keys) {
            auto sizeResult = proxy->GetCurrentFileSize(fileName);
            if (!sizeResult.HasValue()) {
                return sizeResult;
            }
            size += std::move(sizeResult).Value();
        }
    } else {
        return Result<std::uint64_t>::FromValue(0);
    }
    return Result<std::uint64_t>::FromValue(size);
}

void UpdateFileInfo(String const& filename,
    bool updateAccessTime,
    bool updateModificationTime,
    FileCreationStateImpl creationState,
    FileModificationStateImpl modificationState)
{
    uint64_t currentTime = GetCurrentEpochInNanoseconds();
    auto info = g_fileinfos.find(filename);
    if (info == g_fileinfos.end()) {
        FileInfo fileinfo;
        fileinfo.creationTime = currentTime;
        if (updateAccessTime)
            fileinfo.accessTime = currentTime;
        if (updateModificationTime)
            fileinfo.modificationTime = currentTime;
        if (creationState != FileCreationStateImpl::kDefaultCreationState)
            fileinfo.fileCreationState = static_cast<FileCreationState>(
                static_cast<std::underlying_type<FileCreationStateImpl>::type>(creationState));
        if (modificationState != FileModificationStateImpl::kDefaultModificationState)
            fileinfo.fileModificationState = static_cast<FileModificationState>(
                static_cast<std::underlying_type<FileModificationStateImpl>::type>(modificationState));
        g_fileinfos.emplace(filename, fileinfo);
    } else {
        if (updateAccessTime)
            info->second.accessTime = currentTime;
        if (updateModificationTime)
            info->second.modificationTime = currentTime;
        if (creationState != FileCreationStateImpl::kDefaultCreationState)
            info->second.fileCreationState = static_cast<FileCreationState>(
                static_cast<std::underlying_type<FileCreationStateImpl>::type>(creationState));
        ;
        if (modificationState != FileModificationStateImpl::kDefaultModificationState)
            info->second.fileModificationState = static_cast<FileModificationState>(
                static_cast<std::underlying_type<FileModificationStateImpl>::type>(modificationState));
    }
}

void RemoveAllFileInfos()
{
    g_fileinfos.clear();
}

constexpr OpenMode operator|(OpenMode left, OpenMode right) noexcept
{
    return ara::per::OpenMode(static_cast<std::uint32_t>(left) | static_cast<std::uint32_t>(right));
}

OpenMode& operator|=(OpenMode& left, OpenMode& right) noexcept
{
    left = ara::per::OpenMode(static_cast<std::uint32_t>(left) | static_cast<std::uint32_t>(right));
    return left;
}

// TODOAP: this invalid specifier is a workaround because empty path is not valid and will lead to crush
FileStorageImpl::FileStorageImpl()
    : specifier_("invalid")
{ }

FileStorageImpl::~FileStorageImpl()
{
    g_factoriesRegistry().OnObjectDestroyed(specifier_);
}

/// @uptrace{SWS_PER_00538, 1c1af7916e689918ffd80b62f11de415f08e407e}
Result<void> FileStorageImpl::Initialize(const ara::core::InstanceSpecifier& specifier) noexcept
{
    specifier_ = specifier;

    auto path = ManifestHelper::GetPortPath(specifier_);

    if (!path) {
        logger().LogError() << "Requested folder specifier <" << specifier_.ToString() << "> resolved as <"
                            << path.Value()
                            << "> was not found "
                               "and will not be created.";
        return Result<void>::FromError(path.Error());
    }

    error_code error;
    auto info = fs::status(path.Value().c_str(), error);
    if (!fs::exists(info) || !fs::is_directory(info)) {
        logger().LogError() << "Requested folder specifier <" + String(specifier_.ToString()) + "> resolved as <" + path.Value() + "> was not found "
                "and will not be created.\n";
        return Result<void>::FromError(PerErrc::kStorageNotFound);
    }

    folder_ = fs::weakly_canonical(fs::path(path.Value().c_str())).string();

    return BuildManagedMapFromDirectory(folder_);
}

Result<void> FileStorageImpl::Reset(const ara::core::InstanceSpecifier& specifier) noexcept
{
    auto path = ManifestHelper::GetPortPath(specifier);

    if (!path) {
        logger().LogError() << "Requested folder specifier <" << specifier.ToString() << "> resolved as <"
                            << path.Value() << "> was not found";
        return Result<void>::FromError(path.Error());
    }
    Vector<FileInitData> fileContent = ManifestHelper::GetFileInitialData(specifier);

    auto fileList = GetAllFileNames(path.Value());
    for (String file : fileList) {
        g_fileinfos.erase(file);
    }

    fs::remove_all(String(path.Value()).c_str());
    fs::create_directory(String(path.Value()).c_str());
    ManagedFile managed(specifier, path.Value());

    for (auto it = fileContent.begin(); it != fileContent.end(); ++it) {
        auto result = managed.CheckMaximumQuotaStorage(it->initContent.size());
        if (!result) {
            return result;
        }
        auto result_physicalstorage = managed.CheckFreePhysicalStorage(it->initContent.size());
        if (!result_physicalstorage) {
            return result_physicalstorage;
        }
        auto write_result = WriteFileWithInitContent(path.Value(), it);
        if (write_result) {
            UpdateFileInfo(it->fileName,
                false,
                true,
                FileCreationStateImpl::kCreatedDuringReset,
                FileModificationStateImpl::kModifiedDuringReset);
        }
    }
    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00538, 1c1af7916e689918ffd80b62f11de415f08e407e}
/// @uptrace{SWS_PER_00538, 1c1af7916e689918ffd80b62f11de415f08e407e}
ara::core::Result<void> FileStorageImpl::Recover(const ara::core::InstanceSpecifier& fs, bool recoveryOnly) noexcept
{
    auto pathResult = ManifestHelper::GetPortPath(fs);
    if (!pathResult) {
        return Result<void>::FromError(PerErrc::kStorageNotFound);
    }
    const String path = pathResult.Value();

    if (path.empty()) {
        logger().LogError() << "Requested folder specifier <" << fs.ToString() << "> resolved as <" << path
                            << "> was not found";
        return Result<void>::FromError(PerErrc::kStorageNotFound);
    }

    // Check if redundancy is enabled
    const bool useRedundantCopies = ManifestHelper::UseRedundantCopiesForPort(fs);
    if (!useRedundantCopies) {
        return Result<void>::FromValue();
    }

    // scan the real physical directory to build ManagedFiles files_ vector
    folder_ = fs::weakly_canonical(fs::path(path.c_str())).string();
    auto fileList = GetAllFileNames(folder_);

    for (String file : fileList) {
        files_.emplace(file, ManagedFile(fs, GetFullFilePath(folder_, file)));
    }
    ara::core::Map<ara::core::String, ara::per::ManagedFile> files_copy = files_;
    for (auto file : files_copy) {
        RecoverSingleFile(fs, file.first, file.second, recoveryOnly);
    }
    return Result<void>::FromValue();
}

Result<Vector<String>> FileStorageImpl::GetAllFileNames() const noexcept
{
    // Iterate files_ map for names
    // TODOAP: check what error may this function produce, file a bug to spec anyway (if noone, remove result;
    // otherwise, add the desc)
    std::lock_guard<std::mutex> lock(guard_);

    Vector<String> result;

    for (const auto& iter : files_) {
        if (!utils::isRedundantFileName(iter.first)) {
            result.push_back(iter.first);
        }
    }

    return result;
}

/// @uptrace{SWS_PER_00546, 073aab732a4508ce93b38114ffbcf96477d5d9eb}
/// @uptrace{SWS_PER_00548, 4cd30645f9c865ad7f903f99da4c3318d4867397}
Result<void> FileStorageImpl::RecoverFile(StringView fileName) noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    // Check if the resource is available, return an error otherwise
    auto iter = files_.find(String(fileName));
    if (iter == files_.end()) {
        logger().LogError() << "File to recover <" << fileName << "> not found for specifier <" << specifier_.ToString()
                            << ">";
        return Result<void>::FromError(PerErrc::kFileNotFound);
    }

    // Check if file is already open
    auto managedFile = iter->second;
    if (managedFile.IsActive()) {
        return Result<void>::FromError(PerErrc::kResourceBusy);
    }

    // Check if redundancy is enabled
    const bool useRedundantCopies = ManifestHelper::UseRedundantCopiesForPort(specifier_);
    if (!useRedundantCopies) {
        return Result<void>::FromValue();
    }
    return RecoverSingleFile(specifier_, fileName, managedFile);
}

/// @uptrace{SWS_PER_00546, 073aab732a4508ce93b38114ffbcf96477d5d9eb}
/// @uptrace{SWS_PER_00573, 000d2dc923e88f3f9e241291db14d91c4ff8cf23}
Result<void> FileStorageImpl::ResetFile(StringView fileName) noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    auto resetDone = false;

    auto iter = files_.find(String(fileName));
    if (iter != files_.end()) {
        auto managedFile = iter->second;

        if (managedFile.IsActive()) {
            return Result<void>::FromError(PerErrc::kResourceBusy);
        }
    }

    auto path = ManifestHelper::GetPortPath(specifier_);

    Vector<FileInitData> fileContent = ManifestHelper::GetFileInitialData(specifier_);

    if (fileContent.empty()) {
        logger().LogError() << "No initial content for specifier <" << specifier_.ToString() << ">";
        return Result<void>::FromError(ara::per::PerErrc::kInitValueNotAvailable);
    }

    ManagedFile managed(specifier_, path.Value());
    fs::remove(GetFullFilePath(path.Value(), String(fileName)).c_str());
    g_fileinfos.erase(String(fileName));
    for (auto it = fileContent.begin(); it != fileContent.end(); ++it) {
        auto result = managed.CheckMaximumQuotaStorage(it->initContent.size());
        if (!result) {
            return result;
        }
        auto result_physicalstorage = managed.CheckFreePhysicalStorage(it->initContent.size());
        if (!result_physicalstorage) {
            return result_physicalstorage;
        }
        if (it->fileName == fileName) {
            auto write_result = WriteFileWithInitContent(path.Value(), it);
            if (write_result) {
                UpdateFileInfo(it->fileName,
                    false,
                    true,
                    FileCreationStateImpl::kCreatedDuringReset,
                    FileModificationStateImpl::kModifiedDuringReset);
            }
            resetDone = true;
        }
    }

    if (!resetDone) {
        logger().LogError() << "No initial content for specifier <" << specifier_.ToString() << "> with file <"
                            << fileName << ">";
        return Result<void>::FromError(ara::per::PerErrc::kInitValueNotAvailable);
    }

    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00546, 073aab732a4508ce93b38114ffbcf96477d5d9eb}
Result<void> FileStorageImpl::DeleteFile(StringView fileName) noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    auto iter = files_.find(String(fileName));
    if (iter == files_.end()) {
        logger().LogError() << "File to delete <" << fileName << "> not found for specifier <" << specifier_.ToString()
                            << ">";
        return Result<void>::FromError(PerErrc::kFileNotFound);
    }

    auto managedFile = iter->second;

    if (managedFile.IsActive()) {
        logger().LogError() << "File <" << fileName << "> is still busy";
        return Result<void>::FromError(PerErrc::kResourceBusy);
    }

    auto deleteRes = managedFile.Delete();
    if (!deleteRes) {
        return deleteRes;
    }

    files_.erase(iter);
    g_fileinfos.erase(String(fileName));

    auto redundantfiles = utils::getRedundantFilesName(specifier_, GetFullFilePath(folder_, String(fileName)).c_str());
    for (auto name : redundantfiles.Value()) {
        fs::remove(name.c_str());
    }

    return Result<void>::FromValue();
}

Result<bool> FileStorageImpl::FileExists(StringView fileName) const noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    auto iter = files_.find(String(fileName));
    if (iter == files_.end()) {
        return false;
    }

    if (utils::isRedundantFileName(GetFullFilePath(folder_, String(fileName)).c_str())) {
        return false;
    }

    return true;
}

/// @uptrace{SWS_PER_00550, b2eea703435d16a1cf097ddf0344d16afe162f78}
/// @uptrace{SWS_PER_00570, 5d72b1e6e971ec8c8fe8832a4368cf07963bb519}
Result<FileInfo> FileStorageImpl::GetFileInfo(StringView fileName) const noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    auto iter = files_.find(String(fileName));
    if (iter == files_.end()) {
        logger().LogError() << "File <" << fileName << "> not found";
        return Result<FileInfo>::FromError(PerErrc::kFileNotFound);
    }

    auto fileinfo_iter = g_fileinfos.find(String(fileName));
    if (fileinfo_iter == g_fileinfos.end()) {
        logger().LogError() << "File <" << fileName << "> not found";
        return Result<FileInfo>::FromError(PerErrc::kFileNotFound);
    }

    return Result<FileInfo>::FromValue(fileinfo_iter->second);
}

/// @uptrace{SWS_PER_00493, 4e53c703e3342b10da714c7e3779dc0add0b91a0}
/// @uptrace{SWS_PER_00549, ff26d79a5be877fe4a448240b8ca539917d7eabe}
Result<std::uint64_t> FileStorageImpl::GetCurrentFileSize(StringView fileName) const noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    auto iter = files_.find(String(fileName));
    if (iter == files_.end()) {
        logger().LogError() << "File <" << fileName << "> not found";
        return Result<std::uint64_t>::FromError(PerErrc::kFileNotFound);
    }
    String fullfilepath = folder_ + "/" + iter->first;

    return fs::file_size(fullfilepath.c_str());
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
Result<void> FileStorageImpl::WriteFileWithInitContent(String const& path, Vector<FileInitData>::iterator it) noexcept
{
    std::fstream file;

    file.open(String(path + "/" + it->fileName).c_str(), std::fstream::out | std::fstream::trunc);
    file.write(it->initContent.data(), it->initContent.size());
    if (file.fail()) {
        return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
    }
    file.close();
    if (ManifestHelper::UseRedundantCopiesForPort(specifier_)) {
        utils::CreateNCopies(specifier_, String(path + "/" + it->fileName));
    }
    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00537, 426af8ff747b9611c6f8842fd816483210abc883}
/// @uptrace{SWS_PER_00546, 073aab732a4508ce93b38114ffbcf96477d5d9eb}
/// @uptrace{SWS_PER_00553, 962b50927f8ccca433b08ba314264eccf7b352cf}
ara::core::Result<UniqueHandle<ReadWriteAccessor>> FileStorageImpl::OpenFileReadWrite(ara::core::StringView fileName,
    OpenMode mode,
    ara::core::Span<ara::core::Byte> buffer) noexcept
{
    using my_result_t = Result<UniqueHandle<ReadWriteAccessor>>;

    std::lock_guard<std::mutex> lock(guard_);
    const String name(fileName);

    if ((mode & ((OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd) | OpenMode::kTruncate))
        == ((OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd) | OpenMode::kTruncate)) {
        logger().LogError() << "kAtTheEnd cannot be combined with kAtTheBeginning or kTruncate";
        return my_result_t::FromError(PerErrc::kInvalidOpenMode);
    }

    if ((mode & (OpenMode::kTruncate | OpenMode::kAtTheEnd)) == (OpenMode::kTruncate | OpenMode::kAtTheEnd)) {
        logger().LogError() << "kTruncate cannot be combined with kAtTheEnd";
        return my_result_t::FromError(PerErrc::kInvalidOpenMode);
    }

    if ((mode & (OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd))
        == (OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd)) {
        logger().LogError() << "kAtTheBeginning cannot be combined with kAtTheEnd";
        return my_result_t::FromError(PerErrc::kInvalidOpenMode);
    }

    if (ManifestHelper::IsPortReadOnly(specifier_)) {
        logger().LogError() << "Requested location <" << fileName
                            << "> is configured as read-only: "
                               "cannot create accessor with write permissions.";
        return my_result_t::FromError(PerErrc::kIllegalWriteAccess);
    }

    auto iter = files_.find(name);
    if (iter == files_.end()) {
        AddFileToStorage(folder_, name);
        iter = files_.find(name);
        if (iter == files_.end()) {
            ara::core::Abort("File not found");
        } else {
            UpdateFileInfo(name,
                true,
                true,
                FileCreationStateImpl::kCreatedByApplication,
                FileModificationStateImpl::kModifiedByApplication);
        }
    } else {
        auto managedFile = iter->second;

        if (managedFile.IsActive()) {
            return my_result_t::FromError(PerErrc::kResourceBusy);
        }

        auto isIntegral = utils::CheckMOutOfNCopies(specifier_, GetFullFilePath(folder_, String(fileName)).c_str());
        if (!isIntegral) {
            logger().LogError() << "File validation failed for file: " << GetFullFilePath(folder_, String(fileName));
            return my_result_t::FromError(PerErrc::kValidationFailed);
        }
    }

    const std::ios_base::openmode omode
        = std::ios_base::out | std::ios_base::in | helper::ios_base_adapter::ToOpenmode(mode);
    auto result = iter->second.GetOutputStream(omode, buffer);
    if (result) {
        UpdateFileInfo(name,
            true,
            true,
            FileCreationStateImpl::kDefaultCreationState,
            FileModificationStateImpl::kModifiedByApplication);
        return my_result_t::FromValue(std::move(result).Value());
    }
    return my_result_t::FromError(result.Error());
}

/// @uptrace{SWS_PER_00538, 1c1af7916e689918ffd80b62f11de415f08e407e}
/// @uptrace{SWS_PER_00546, 073aab732a4508ce93b38114ffbcf96477d5d9eb}
/// @uptrace{SWS_PER_00552, bfbbec9355a7ef07c61da16be2dacb8d9368b975}
Result<UniqueHandle<ReadAccessor>> FileStorageImpl::OpenFileReadOnly(StringView fileName,
    OpenMode const mode,
    ara::core::Span<ara::core::Byte> buffer) noexcept
{
    using my_result_t = Result<UniqueHandle<ReadAccessor>>;

    std::lock_guard<std::mutex> lock(guard_);
    const String name(fileName);

    if ((mode & ((OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd) | OpenMode::kTruncate))
        == ((OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd) | OpenMode::kTruncate)) {
        logger().LogError() << "kAtTheEnd cannot be combined with kAtTheBeginning or kTruncate";
        return my_result_t::FromError(PerErrc::kInvalidOpenMode);
    }

    if ((mode & (OpenMode::kTruncate | OpenMode::kAtTheEnd)) == (OpenMode::kTruncate | OpenMode::kAtTheEnd)) {
        logger().LogError() << "kTruncate cannot be combined with kAtTheEnd";
        return my_result_t::FromError(PerErrc::kInvalidOpenMode);
    }

    if ((mode & (OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd))
        == (OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd)) {
        logger().LogError() << "kAtTheBeginning cannot be combined with kAtTheEnd";
        return my_result_t::FromError(PerErrc::kInvalidOpenMode);
    }

    auto iter = files_.find(name);
    if (iter == files_.end()) {
        logger().LogError() << "Requested location <" << name << "> is not found";
        return my_result_t::FromError(PerErrc::kStorageNotFound);
    } else {
        auto managedFile = iter->second;

        if (managedFile.IsActive()) {
            return my_result_t::FromError(PerErrc::kResourceBusy);
        }

        auto isIntegral = utils::CheckMOutOfNCopies(specifier_, GetFullFilePath(folder_, String(fileName)).c_str());
        if (!isIntegral) {
            logger().LogError() << "File validation failed for file: " << GetFullFilePath(folder_, String(fileName));
            return my_result_t::FromError(PerErrc::kValidationFailed);
        }
    }

    const std::ios_base::openmode omode = std::ios_base::in | helper::ios_base_adapter::ToOpenmode(mode);
    auto result = iter->second.GetInputStream(omode, buffer);
    if (result) {
        UpdateFileInfo(name,
            true,
            false,
            FileCreationStateImpl::kDefaultCreationState,
            FileModificationStateImpl::kDefaultModificationState);
        return my_result_t::FromValue(std::move(result).Value());
    }
    return my_result_t::FromError(result.Error());
}

/// @uptrace{SWS_PER_00537, 426af8ff747b9611c6f8842fd816483210abc883}
/// @uptrace{SWS_PER_00546, 073aab732a4508ce93b38114ffbcf96477d5d9eb}
Result<UniqueHandle<ReadWriteAccessor>> FileStorageImpl::OpenFileWriteOnly(StringView fileName,
    OpenMode const mode,
    ara::core::Span<ara::core::Byte> buffer) noexcept
{
    using my_result_t = Result<UniqueHandle<ReadWriteAccessor>>;

    std::lock_guard<std::mutex> lock(guard_);
    const String name(fileName);

    if ((mode & ((OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd) | OpenMode::kTruncate))
        == ((OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd) | OpenMode::kTruncate)) {
        logger().LogError() << "kAtTheEnd cannot be combined with kAtTheBeginning or kTruncate";
        return my_result_t::FromError(PerErrc::kInvalidOpenMode);
    }

    if ((mode & (OpenMode::kTruncate | OpenMode::kAtTheEnd)) == (OpenMode::kTruncate | OpenMode::kAtTheEnd)) {
        logger().LogError() << "kTruncate cannot be combined with kAtTheEnd";
        return my_result_t::FromError(PerErrc::kInvalidOpenMode);
    }

    if ((mode & (OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd))
        == (OpenMode::kAtTheBeginning | OpenMode::kAtTheEnd)) {
        logger().LogError() << "kAtTheBeginning cannot be combined with kAtTheEnd";
        return my_result_t::FromError(PerErrc::kInvalidOpenMode);
    }

    if (ManifestHelper::IsPortReadOnly(specifier_)) {
        logger().LogError() << "Requested location <" << fileName
                            << "> is configured as read-only: "
                               "cannot create accessor with write permissions.";
        return my_result_t::FromError(PerErrc::kIllegalWriteAccess);
    }

    auto iter = files_.find(name);
    if (iter == files_.end()) {
        AddFileToStorage(folder_, name);
        iter = files_.find(name);
        if (iter == files_.end()) {
            ara::core::Abort("File not found");
        } else {
            UpdateFileInfo(name,
                false,
                true,
                FileCreationStateImpl::kCreatedByApplication,
                FileModificationStateImpl::kModifiedByApplication);
        }
    } else {
        auto managedFile = iter->second;
        if (managedFile.IsActive()) {
            return my_result_t::FromError(PerErrc::kResourceBusy);
        }

        auto isIntegral = utils::CheckMOutOfNCopies(specifier_, GetFullFilePath(folder_, String(fileName)).c_str());
        if (!isIntegral) {
            logger().LogError() << "File validation failed for file: " << GetFullFilePath(folder_, String(fileName));
            return my_result_t::FromError(PerErrc::kValidationFailed);
        }
    }

    std::ios_base::openmode omode = std::ios_base::out | helper::ios_base_adapter::ToOpenmode(mode);
    auto result = iter->second.GetOutputStream(omode, buffer);
    if (result) {
        UpdateFileInfo(name,
            false,
            true,
            FileCreationStateImpl::kDefaultCreationState,
            FileModificationStateImpl::kModifiedByApplication);
        return my_result_t::FromValue(std::move(result).Value());
    }
    return my_result_t::FromError(result.Error());
}

Result<void> FileStorageImpl::BuildManagedMapFromDirectory(String dir) noexcept
{
    // scan the real physical directory to build ManagedFiles files_ vector
    auto fileList = GetAllFileNames(dir);

    for (String file : fileList) {
        AddFileToStorage(dir, file);
    }

    return {};
}

void FileStorageImpl::AddFileToStorage(const String& dir, const String& fileName) noexcept
{
    files_.emplace(fileName, ManagedFile(specifier_, GetFullFilePath(dir, fileName)));
}

Vector<String> FileStorageImpl::GetAllFileNames(String dir) const noexcept
{
    std::lock_guard<std::mutex> lock(guard_);
    error_code error;
    Vector<String> listOfFiles;

    for (auto i = fs::directory_iterator(dir.c_str(), error); i != fs::directory_iterator(); ++i) {
        if (fs::is_regular_file(*i, error)) {
            String name(i->path().filename().string());

            // TODOAP: should skip redandancy copies as well
            if (!utils::isCRCFileName(name) && !utils::isRedundantFileName(name)) {
                listOfFiles.push_back(name);
            }
        }
    }

    return listOfFiles;
}

/// @uptrace{SWS_PER_00538, 1c1af7916e689918ffd80b62f11de415f08e407e}
ara::core::Result<std::int32_t> FileStorageImpl::getRecoverySourceByBestEffort(const ara::core::InstanceSpecifier& fs,
    ara::core::StringView filename) noexcept
{
    // This function offers a best effort check on which redundant copy is most likely valid when the redundancy checks
    // fail. The index of the redundant copy will be returned. When the best effort check is not able to determine the
    // most likely valid copy, an error will be returned.

    // Get path to concatenate file names
    auto pathResult = ManifestHelper::GetPortPath(fs);
    if (!pathResult) {
        return Result<std::int32_t>::FromError(PerErrc::kStorageNotFound);
    }
    const String path = pathResult.Value();

    // recoverySource will be the index of the redundant copy's file name and is therefore initialized with -1 as an
    // invalid index
    std::int32_t recoverySource = -1;

    if (ManifestHelper::UseCRCForPort(fs)) {
        String crcFilename = utils::getCRCFileName(GetFullFilePath(path, String(filename)));
        // Load the crc for the original file
        auto loadedCrcRes = utils::LoadCRCForFile(crcFilename);
        if (!loadedCrcRes) {
            return ara::core::Result<std::int32_t>(loadedCrcRes.Error());
        }
        // Get N value of redundancy
        std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(fs);
        // Iterate over redundant files, calculate the crc and compare it to the loaded crc.
        for (std::size_t i = 0; i < nValue; i++) {
            String redundantFile = String(filename) + std::to_string(i) + kRedundantFileSuffix;
            // Calculate the crc for the redundant file
            auto calculatedCrcRes = utils::CalculateCRCForFile(GetFullFilePath(path, redundantFile));
            if (!calculatedCrcRes) {
                return ara::core::Result<std::int32_t>(calculatedCrcRes.Error());
            }
            // In case both values are the same, the file is seen as most likely to be valid and the recoverySource will
            // be set to the current index
            if (calculatedCrcRes.Value() == loadedCrcRes.Value()) {
                recoverySource = i;
                break;
            }
        }
        if (recoverySource > (-1)) {
            return Result<std::int32_t>::FromValue(recoverySource);
        }
    }
    // If no recovery source could be determined by crc, count the equal files to each redundant file
    ara::core::Vector<std::int32_t> equalCopiesVec
        = utils::CountEqualRedundantFiles(fs, GetFullFilePath(path, String(filename)).c_str());
    // equalCopiesMax is the maximum of equal copies in equalCopiesVec. It is initialized with 1, because this is the
    // minimum value inside of equalCopiesVec, since the redundant file itself is considered an equal copy
    std::int32_t equalCopiesMax = 1;

    // Check which redundant copy has the most equal copies
    for (std::size_t i = 0; i < equalCopiesVec.size(); i++) {
        if (equalCopiesVec.at(i) > equalCopiesMax) {
            recoverySource = i;
            equalCopiesMax = equalCopiesVec.at(i);
        }
    }
    return (recoverySource > (-1)) ? Result<std::int32_t>::FromValue(recoverySource)
                                   : Result<std::int32_t>::FromError(PerErrc::kValidationFailed);
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00538, 1c1af7916e689918ffd80b62f11de415f08e407e}
ara::core::Result<void> FileStorageImpl::RecoverSingleFile(const ara::core::InstanceSpecifier& fs,
    ara::core::StringView fileName,
    ara::per::ManagedFile managedFile,
    bool recoveryOnly) noexcept
{
    // Get path to concatenate file names
    auto pathResult = ManifestHelper::GetPortPath(fs);
    if (!pathResult) {
        return Result<void>::FromError(PerErrc::kStorageNotFound);
    }
    const String path = pathResult.Value();

    auto bestEffortResult = getRecoverySourceByBestEffort(fs, fileName);

    // recoverySource will only have a value, if the best effort check was able to determine a redundant copy which is
    // most likely to be valid
    if (bestEffortResult.HasValue()) {
        std::int32_t recoverySource = bestEffortResult.Value();
        auto recoverySourceFileName = String(fileName) + std::to_string(recoverySource) + kRedundantFileSuffix;

        // Recover original file
        fs::copy_file(GetFullFilePath(path, String(recoverySourceFileName)).c_str(),
            GetFullFilePath(path, String(fileName)).c_str(),
            fs::copy_option::overwrite_if_exists);

        // Update recovered file's FileInfo,
        UpdateFileInfo(String(fileName),
            false,
            true,
            FileCreationStateImpl::kCreatedDuringRecovery,
            FileModificationStateImpl::kModifiedDuringRecovery);

        // Recover redundant copies
        auto redundantfiles = utils::getRedundantFilesName(fs, GetFullFilePath(folder_, String(fileName)).c_str());
        String recoverySourcePath = GetFullFilePath(path, String(recoverySourceFileName));
        for (auto name : redundantfiles.Value()) {
            if (recoverySourcePath == name) {
                continue;
            }
            fs::copy_file(recoverySourcePath.c_str(), String(name).c_str(), fs::copy_option::overwrite_if_exists);
        }

    } else {
        if (recoveryOnly) {
            /* This code should not be reached, because a call to RecoverSingleFile with the argument recoveryOnly =
            true is only done after the M out of N check has been passed in the function OpenFileStorage. Therefore,
            getRecoverySourceByBestEffort() that's previously called here in this function should always return a
            recovery source which is seen as most likely valid.

            If getRecoverySourceByBestEffort() does not return a recovery source which is seen as most likely valid, the
            affected file should not be reset or deleted, because it is still a valid file since it passed the M out of
            N check in the first place.

            However, there should still be a warning about this behaviour, because otherwise the recovery would silently
            fail.
             */
            logger().LogWarn() << "File recovery failed for file: " << fileName;
        } else {
            // In case there is no redundancy determined to be most likely valid, the file will be reset
            Vector<FileInitData> fileContent = ManifestHelper::GetFileInitialData(fs);
            auto resetDone = false;
            for (auto it = fileContent.begin(); it != fileContent.end(); ++it) {
                if (it->fileName == fileName) {
                    fs::remove(GetFullFilePath(path, String(fileName)).c_str());
                    std::fstream file;
                    file.open(String(path + "/" + it->fileName).c_str(), std::fstream::out | std::fstream::trunc);
                    file.write(it->initContent.data(), it->initContent.size());
                    if (file.fail()) {
                        return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
                    }
                    file.close();
                    UpdateFileInfo(it->fileName.c_str(),
                        false,
                        true,
                        FileCreationStateImpl::kCreatedDuringRecovery,
                        FileModificationStateImpl::kModifiedDuringRecovery);
                    if (ManifestHelper::UseRedundantCopiesForPort(fs)) {
                        utils::CreateNCopies(fs, String(path + "/" + it->fileName));
                    }
                    resetDone = true;
                }
            }
            // If there is no initial data available the file will just be deleted
            if (!resetDone) {
                auto deleteRes = managedFile.Delete();
                if (!deleteRes) {
                    return deleteRes;
                }
                files_.erase(String(fileName));
                g_fileinfos.erase(String(fileName));

                auto redundantfiles
                    = utils::getRedundantFilesName(fs, GetFullFilePath(folder_, String(fileName)).c_str());
                for (auto name : redundantfiles.Value()) {
                    fs::remove(name.c_str());
                    g_fileinfos.erase(name.c_str());
                }
            }
        }
    }
    return Result<void>::FromValue();
}

}  // namespace per
}  // namespace ara
