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

#include "key_value_storage_impl.h"
#include "file_storage_impl.h"
#include "update_persistency.h"
#include "compare_versions.h"

#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/core/result.h"
#include "ara/core/instance_specifier.h"
#include "ara/per/update.h"
#include "ara/per/key_value_storage.h"
#include "ara/per/file_storage.h"
#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/utility/shared_objects_registry.h"
#include "ara/per/test/file/file_helper.h"

#include <boost/filesystem.hpp>
#include <boost/algorithm/string.hpp>

namespace fs = boost::filesystem;
using ara::per::kvsparser::kvs_items_t;
using ara::per::kvstype::KvsType;
using ara::core::String;
using ara::core::Result;
using ara::core::Vector;
using ara::core::StringView;
using ara::per::utility::logger;

constexpr auto updateStrategyKeySuffix = "-updatestrategy";

namespace
{
Result<void> CopyDir(String const& sourcePath, String const& destPath)
{
    if (!fs::exists(sourcePath.c_str()) || !fs::is_directory(sourcePath.c_str())) {
        logger().LogError() << "Source directory does not exist or is not a directory\n";
        return Result<void>::FromValue();
    }
    if (fs::exists(destPath.c_str())) {
        logger().LogError() << "Destination directory already exists\n";
        return Result<void>::FromValue();
    }
    if (!fs::create_directory(destPath.c_str())) {
        logger().LogError() << "Cannot create destination directory\n";
        return Result<void>::FromValue();
    }

    for (const auto& dirEnt : fs::recursive_directory_iterator{sourcePath.c_str()}) {
        const auto& path = dirEnt.path();
        auto relativePathStr = path.string();
        boost::replace_first(relativePathStr, sourcePath.c_str(), "");
        fs::copy(path, destPath.c_str() + relativePathStr);
    }
    return Result<void>::FromValue();
}

bool isUpdateStrategyKey(StringView key)
{
    const auto kSuffixSize = std::strlen(updateStrategyKeySuffix);
    return key.size() < kSuffixSize ? false : key.substr(key.size() - kSuffixSize) == updateStrategyKeySuffix;
}
}  // namespace

namespace ara
{
namespace per
{

utility::SharedObjectsRegistry<KeyValueStorageImpl, KeyValueStorage>& g_kvsRegistry();
utility::SharedObjectsRegistry<FileStorageImpl, FileStorage>& g_factoriesRegistry();
std::function<void(const ara::core::InstanceSpecifier&, ara::core::String)>& dataUpdatecallback()
{
    static std::function<void(const ara::core::InstanceSpecifier&, ara::core::String)> callback;
    return callback;
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00545, 010f2acabb43744f9a53cb1e2eb0a9e0b066d3e5}
Result<void> ResetPersistency() noexcept
{
    boost::system::error_code error;
    auto stored_kvs_instances = g_kvsRegistry().kvs_instances_;
    for (auto it = stored_kvs_instances.begin(); it != stored_kvs_instances.end(); ++it) {
        if (g_kvsRegistry().HasObject(it->first)) {
            logger().LogError() << "Requested specifier <" << (it->first).ToString() << "> is still busy";
            return Result<void>::FromError(PerErrc::kResourceBusy);
        }
        fs::remove((it->second).c_str(), error);
        if (error) {
            return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
        }
    }
    g_kvsRegistry().kvs_instances_.clear();

    auto stored_filestorage_instances = g_factoriesRegistry().filestorage_instances_;
    for (auto it = stored_filestorage_instances.begin(); it != stored_filestorage_instances.end(); ++it) {
        if (g_factoriesRegistry().HasObject(it->first)) {
            logger().LogError() << "Requested specifier <" << (it->first).ToString() << "> is still busy";
            return Result<void>::FromError(PerErrc::kResourceBusy);
        }
        fs::remove_all((it->second).c_str(), error);
        if (error) {
            return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
        }
    }
    g_factoriesRegistry().filestorage_instances_.clear();
    RemoveAllFileInfos();
    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00382, c75637123551af8cc51d76aae1d4364669fd4d1e}
/// @uptrace{SWS_PER_00386, 32595d729558e7328caa79912fe5f494e6a14a21}
/// @uptrace{SWS_PER_00387, aab4558d8b062d309db21b4fed0fc40cb593d714}
/// @uptrace{SWS_PER_00396, f4b1d2c3e17289393d360f3b148af6118149113c}
/// @uptrace{SWS_PER_00469, 6590b6e0fcf95a43d0bd0aa3f4248aaf374106d5}
Result<void> UpdatePersistency() noexcept
{
    String execVersion = ManifestHelper::GetExecutableVersion();
    String softVersion = ManifestHelper::GetSoftwareClusterVersion();
    String storedExecVersion = UpdatePer::ReadFromFile("perexecversion");
    String storedSoftVersion = UpdatePer::ReadFromFile("persoftwareclusterversion");

    if (g_kvsRegistry().kvs_instances_.empty() && g_factoriesRegistry().filestorage_instances_.empty()) {
        UpdatePer::InstallAllKeyValueStorages();
        UpdatePer::InstallAllFileStorages();
    }

    if ((utils::CompareVersions(softVersion, storedSoftVersion).Value()) > 0) {
        UpdatePer::CreateBackup();
        UpdatePer::UpdateAllKeyValueStorages();
        UpdatePer::UpdateAllFileStorages();
        if ((utils::CompareVersions(execVersion, storedExecVersion).Value()) > 0) {
            if (dataUpdatecallback())
                UpdatePer::InvokeDataUpdateCallback(execVersion);
        }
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

    return Result<void>::FromValue();
}

String UpdatePer::ReadFromFile(String const& filename)
{
    std::ifstream file(filename.c_str());
    std::string contents((std::istream_iterator<char>(file)), std::istream_iterator<char>());
    return String(contents.begin(), contents.end());
}

bool UpdatePer::PathExists(String const& path)
{
    boost::system::error_code error;
    return fs::exists(path.c_str(), error);
}

Result<void> UpdatePer::InvokeDataUpdateCallback(String const& execVersion)
{
    auto stored_instances = g_kvsRegistry().kvs_instances_;
    for (auto it = stored_instances.begin(); it != stored_instances.end(); ++it) {
        dataUpdatecallback()(it->first, execVersion);
    }

    auto stored_filestorage_instances = g_factoriesRegistry().filestorage_instances_;
    for (auto it = stored_filestorage_instances.begin(); it != stored_filestorage_instances.end(); ++it) {
        dataUpdatecallback()(it->first, execVersion);
    }
    return Result<void>::FromValue();
}

Result<void> UpdatePer::CreateBackup()
{
    if (fs::exists("persoftwareclusterversion")) {
        fs::copy_file(
            "persoftwareclusterversion", "persoftwareclusterversion-backup", fs::copy_option::overwrite_if_exists);
    }
    if (fs::exists("persexecversion")) {
        fs::copy_file("perexecversion", "perexecversion-backup", fs::copy_option::overwrite_if_exists);
    }

    auto stored_instances = g_kvsRegistry().kvs_instances_;
    for (auto it = stored_instances.begin(); it != stored_instances.end(); ++it) {
        auto backupPath = String(it->second + "-backup");
        fs::copy_file((it->second).c_str(), backupPath.c_str(), fs::copy_option::overwrite_if_exists);
    }

    auto stored_filestorage_instances = g_factoriesRegistry().filestorage_instances_;
    for (auto it = stored_filestorage_instances.begin(); it != stored_filestorage_instances.end(); ++it) {
        auto backupPath = String("backup-" + it->second);
        CopyDir(it->second, backupPath);
    }
    return Result<void>::FromValue();
}

Result<void> UpdatePer::RestoreBackup()
{
    if (fs::exists("persoftwareclusterversion-backup")) {
        fs::copy_file(
            "persoftwareclusterversion-backup", "persoftwareclusterversion", fs::copy_option::overwrite_if_exists);
    }
    if (fs::exists("persexecversion-backup")) {
        fs::copy_file("perexecversion-backup", "perexecversion", fs::copy_option::overwrite_if_exists);
    }

    auto stored_instances = g_kvsRegistry().kvs_instances_;
    for (auto it = stored_instances.begin(); it != stored_instances.end(); ++it) {
        auto backupPath = String(it->second + "-backup");
        fs::copy_file(backupPath.c_str(), (it->second).c_str(), fs::copy_option::overwrite_if_exists);
    }

    auto stored_filestorage_instances = g_factoriesRegistry().filestorage_instances_;
    for (auto it = stored_filestorage_instances.begin(); it != stored_filestorage_instances.end(); ++it) {
        auto backupPath = String("backup-" + it->second);
        CopyDir(backupPath, it->second);
    }
    return Result<void>::FromValue();
}

Result<void> UpdatePer::RemoveBackup()
{
    if (fs::exists("persoftwareclusterversion-backup")) {
        fs::remove("persoftwareclusterversion-backup");
    }
    if (fs::exists("perexecversion-backup")) {
        fs::remove("perexecversion-backup");
    }

    auto stored_instances = g_kvsRegistry().kvs_instances_;
    for (auto it = stored_instances.begin(); it != stored_instances.end(); ++it) {
        auto backupPath = String(it->second + "-backup");
        fs::remove(backupPath.c_str());
    }

    auto stored_filestorage_instances = g_factoriesRegistry().filestorage_instances_;
    for (auto it = stored_filestorage_instances.begin(); it != stored_filestorage_instances.end(); ++it) {
        auto backupPath = String("backup-" + it->second);
        fs::remove_all(backupPath.c_str());
    }
    return Result<void>::FromValue();
}

std::uint64_t UpdatePer::BackupSize(const ara::core::InstanceSpecifier& specifier)
{
    std::uint64_t result = 0;

    auto stored_instances = g_kvsRegistry().kvs_instances_;
    for (auto it = stored_instances.begin(); it != stored_instances.end(); ++it) {
        if (specifier == it->first) {
            auto backupPath = String(it->second + "-backup");
            if (fs::exists(backupPath.c_str())) {
                result += fs::file_size(backupPath.c_str());
            }
        }
    }

    auto stored_filestorage_instances = g_factoriesRegistry().filestorage_instances_;
    for (auto it = stored_filestorage_instances.begin(); it != stored_filestorage_instances.end(); ++it) {
        if (specifier == it->first) {
            auto backupPath = String("backup-" + it->second);
            if (fs::exists(backupPath.c_str())) {
                result += fs::file_size(backupPath.c_str());
            }
        }
    }

    return result;
}

void RegisterApplicationDataUpdateCallback(
    std::function<void(const ara::core::InstanceSpecifier& storage, ara::core::String version)>
        appDataUpdateCallback) noexcept
{
    dataUpdatecallback() = appDataUpdateCallback;
}

/// @uptrace{SWS_PER_00378, 24aeaa1a5a181e30128a04bb5559395fdbfd4cfc}
Result<void> UpdatePer::StoreExecutableSoftwareVersion()
{
    ara::core::String execVersion = ManifestHelper::GetExecutableVersion();
    ara::core::String softwareClusterVersion = ManifestHelper::GetSoftwareClusterVersion();

    fs::path execVersionFile("perexecversion");
    fs::ofstream execVersionStream(execVersionFile);
    execVersionStream << String(execVersion).c_str();
    execVersionStream.close();

    fs::path softwareVersionFile("persoftwareclusterversion");
    fs::ofstream softwareVersionStream(softwareVersionFile);
    softwareVersionStream << String(softwareClusterVersion).c_str();
    softwareVersionStream.close();
    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00380, d732e7c64cd2ef6afa9ede61034eb54dac782907}
Result<std::uint32_t> UpdatePer::KeyUpdateStrategy(const ara::core::InstanceSpecifier& specifier, StringView key)
{
    auto updateStrategyKey = String(key) + updateStrategyKeySuffix;

    auto readRes = KeyValueStorageImpl::ReadKeyValuePairs(specifier);
    if (!readRes) {
        return Result<std::uint32_t>::FromError(readRes.Error());
    }

    kvs_items_t kvsItems = std::move(readRes).Value();

    for (auto it = kvsItems.begin(); it != kvsItems.end(); ++it) {
        if ((it->GetKey() == String(updateStrategyKey).c_str()) && (it->GetStatus() != KvsType::Status::kNotFound)) {
            return ara::core::Result<std::uint32_t>::FromValue(it->GetUInt().Value());
        }
    }

    return ara::core::Result<std::uint32_t>::FromValue(ManifestHelper::GetUpdateStrategy(specifier));
}

/// @uptrace{SWS_PER_00380, d732e7c64cd2ef6afa9ede61034eb54dac782907}
Result<std::uint32_t> UpdatePer::FileUpdateStrategy(const ara::core::InstanceSpecifier& specifier, StringView fileName)
{
    Vector<FileInitData> fileContent = ManifestHelper::GetFileInitialData(specifier);

    if (fileContent.empty()) {
        logger().LogError() << "No initial content for specifier <" << specifier.ToString() << ">";
        return Result<std::uint32_t>::FromError(ara::per::PerErrc::kInitValueNotAvailable);
    }

    for (auto it = fileContent.begin(); it != fileContent.end(); ++it) {
        if (it->fileName == fileName && it->updateStrategy >= 0) {
            return ara::core::Result<std::uint32_t>::FromValue(it->updateStrategy);
        }
    }

    return ara::core::Result<std::uint32_t>::FromValue(ManifestHelper::GetUpdateStrategy(specifier));
}

Result<void> UpdatePer::InstallAllKeyValueStorages()
{
    Vector<ara::core::InstanceSpecifier> kvsInterfaceInstanceSpecifiers
        = ManifestHelper::GetKvsInterfaceInstanceSpecifiers();
    for (auto& kvsInterfaceSpecifier : kvsInterfaceInstanceSpecifiers) {
        InstallKeyValueStorage(kvsInterfaceSpecifier);
    }
    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00252, 17c953c6aa97b20608298357de7431f85c19c54d}
/// @uptrace{SWS_PER_00253, 5a9c828e3118fbec1faeb03df6c7927aba234a21}
/// @uptrace{SWS_PER_00254, c295222a2b9174d73400a48600c436377fa4687f}
/// @uptrace{SWS_PER_00383, e834b8f3dcbd25ee6b15ed838f9713421042f317}
/// @uptrace{SWS_PER_00384, 9a68305d572a2c0919eaec70c82d73eb1e0b437a}
/// @uptrace{SWS_PER_00544, bb0642dbc69504fb2f36bad62c7e865a24c2e13f}
Result<void> UpdatePer::InstallKeyValueStorage(const ara::core::InstanceSpecifier& port)
{
    auto readRes = GetConsolidatedKvsPairs(port);
    if (!readRes) {
        return Result<void>::FromError(readRes.Error());
    }

    kvs_items_t kvsItems = std::move(readRes).Value();

    auto maxSize = ManifestHelper::GetMaximumAllowedSize(port);
    auto object = std::make_unique<KeyValueStorageImpl>();
    object->Initialize(port);

    for (auto it = kvsItems.begin(); it != kvsItems.end(); ++it) {
        bool is_value_set = false;
        for (auto it1 = kvsItems.begin(); it1 != kvsItems.end(); ++it1) {
            if (it1->GetKey() == (it->GetKey() + updateStrategyKeySuffix)) {
                if ((it1->GetUInt().Value()
                        == static_cast<std::uint32_t>(PersistencyElementLevelUpdateStrategyEnum::kKeepExisting))
                    || (it1->GetUInt().Value()
                        == static_cast<std::uint32_t>(PersistencyElementLevelUpdateStrategyEnum::kOverwrite))) {
                    object->SetInitValueWithType(*it);
                    is_value_set = true;
                    break;
                }
            }
        }

        if ((!is_value_set) && !isUpdateStrategyKey(it->GetKey())
            && (ManifestHelper::GetUpdateStrategy(port)
                == static_cast<std::uint32_t>(PersistencyCollectionLevelUpdateStrategyEnum::kKeepExisting))) {
            object->SetInitValueWithType(*it);
        }
    }

    object->SyncToStorageInitData();

    auto kvsSize = object->Size();
    if (kvsSize.Value() > maxSize) {
        return Result<void>::FromError(ara::per::PerErrc::kOutOfStorageSpace);
    }

    UpdateGlobalKvsInstances(port);

    return object->SyncToStorageInitData();
}

Result<void> UpdatePer::UpdateAllKeyValueStorages()
{
    Vector<ara::core::InstanceSpecifier> kvsInterfaceInstanceSpecifiers
        = ManifestHelper::GetKvsInterfaceInstanceSpecifiers();
    for (auto& kvsInterfaceSpecifier : kvsInterfaceInstanceSpecifiers) {
        auto path = ManifestHelper::GetPortPath(kvsInterfaceSpecifier);
        if (!UpdatePer::PathExists(path.Value())) {
            InstallKeyValueStorage(kvsInterfaceSpecifier);
        } else {
            UpdateKeyValueStorage(kvsInterfaceSpecifier);
        }
    }
    auto stored_instances = g_kvsRegistry().kvs_instances_;
    kvsInterfaceInstanceSpecifiers = ManifestHelper::GetKvsInterfaceInstanceSpecifiers();
    for (auto it = stored_instances.begin(); it != stored_instances.end(); ++it) {
        bool kvs_found = false;
        for (auto it1 = kvsInterfaceInstanceSpecifiers.begin(); it1 != kvsInterfaceInstanceSpecifiers.end(); ++it1) {
            if (it->first == *it1) {
                kvs_found = true;
                break;
            }
        }
        if (!kvs_found) {
            fs::remove((it->second).c_str());
            it = g_kvsRegistry().kvs_instances_.erase(it);
        }
    }
    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00275, d56ee8af1bf3667e350006480def344e676d23aa}
/// @uptrace{SWS_PER_00277, c36723b7bac719a3f98bbb98e30c2fb9bea7ffec}
/// @uptrace{SWS_PER_00388, 7d8152080846972dfaeab1457910789fc9ea28c7}
/// @uptrace{SWS_PER_00389, afd57a81db6474e1fcb8e7e37ad109f4974e6543}
/// @uptrace{SWS_PER_00390, 878ec979fcaa788bf45e39c7f0f7a10d852bb5f0}
/// @uptrace{SWS_PER_00391, 62ae867b71be5618d632c2d36c97e3a6901a94b2}
/// @uptrace{SWS_PER_00544, bb0642dbc69504fb2f36bad62c7e865a24c2e13f}
Result<void> UpdatePer::UpdateKeyValueStorage(const ara::core::InstanceSpecifier& port)
{
    ara::per::ManagedFile database;
    auto maxSize = ManifestHelper::GetMaximumAllowedSize(port);
    auto path = ManifestHelper::GetPortPath(port);
    database = ManagedFile(port, path.Value());

    auto readRes = ara::per::kvsparser::parseKvsJson(database);
    if (!readRes) {
        return Result<void>::FromError(readRes.Error());
    }
    kvs_items_t kvsItems = std::move(readRes).Value();

    readRes = GetConsolidatedKvsPairs(port);
    if (!readRes) {
        return Result<void>::FromError(readRes.Error());
    }

    kvs_items_t kvsItemsManifest = std::move(readRes).Value();

    auto object = std::make_unique<KeyValueStorageImpl>();
    object->Initialize(port);

    for (auto it = kvsItemsManifest.begin(); it != kvsItemsManifest.end(); ++it) {
        bool key_found = false;
        for (auto it1 = kvsItems.begin(); it1 != kvsItems.end(); ++it1) {
            if (it->GetKey() == it1->GetKey()) {
                key_found = true;
                break;
            }
        }
        if (!key_found && !isUpdateStrategyKey(it->GetKey())) {
            object->SetInitValueWithType(*it);
        }
    }

    for (auto it = kvsItems.begin(); it != kvsItems.end(); ++it) {
        bool key_found = false;
        for (auto it1 = kvsItemsManifest.begin(); it1 != kvsItemsManifest.end(); ++it1) {
            if (it->GetKey() == it1->GetKey()) {
                for (auto it2 = kvsItemsManifest.begin(); it2 != kvsItemsManifest.end(); ++it2) {
                    if (it2->GetKey() == (it1->GetKey() + updateStrategyKeySuffix)) {
                        if (it2->GetUInt().Value()
                            == static_cast<std::uint32_t>(PersistencyElementLevelUpdateStrategyEnum::kOverwrite)) {
                            object->SetInitValueWithType(*it1);
                            key_found = true;
                            break;
                        }
                        if ((it2->GetUInt().Value()
                                == static_cast<std::uint32_t>(PersistencyElementLevelUpdateStrategyEnum::kDelete))
                            || (ManifestHelper::GetUpdateStrategy(port)
                                == static_cast<std::uint32_t>(PersistencyCollectionLevelUpdateStrategyEnum::kDelete))) {
                            it = kvsItems.erase(it);
                            key_found = true;
                            break;
                        }
                    }
                }
                if (key_found) {
                    break;
                }
            }
        }
        if ((!key_found)
            && (ManifestHelper::GetUpdateStrategy(port)
                == static_cast<std::uint32_t>(PersistencyCollectionLevelUpdateStrategyEnum::kDelete))) {
            it = kvsItems.erase(it);
        }
    }

    object->SyncToStorageInitData();

    auto kvsSize = object->Size();
    if (kvsSize.Value() > maxSize) {
        return Result<void>::FromError(ara::per::PerErrc::kOutOfStorageSpace);
    }
    return Result<void>::FromValue();
}

Result<void> UpdatePer::InstallAllFileStorages()
{
    Vector<ara::core::InstanceSpecifier> fileStorageInterfaceInstanceSpecifiers
        = ManifestHelper::GetFileStorageInterfaceInstanceSpecifiers();
    for (auto& fileInterfaceSpecifier : fileStorageInterfaceInstanceSpecifiers) {
        InstallFileStorage(fileInterfaceSpecifier);
    }
    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00265, bd9a72be382c4938dc4580d7a8a56d235a804b81}
/// @uptrace{SWS_PER_00266, 511478491a1c6fd7b93f2516b85fed6caf37531a}
/// @uptrace{SWS_PER_00267, e420b21fb72de921d81690982963f34e7cedfaea}
/// @uptrace{SWS_PER_00385, 20c3909bb05d62313ade857aaef4fdc49d81b02f}
Result<void> UpdatePer::InstallFileStorage(const ara::core::InstanceSpecifier& port)
{
    auto readRes = GetConsolidatedFileInitData(port);
    if (!readRes) {
        return Result<void>::FromError(readRes.Error());
    }

    Vector<FileInitData> fileContent = std::move(readRes).Value();

    auto path = ManifestHelper::GetPortPath(port);

    if (!path) {
        logger().LogError() << "Requested specifier <" << port.ToString()
                            << "> resolved as <" + path.Value() + "> was not found";
        return Result<void>::FromError(path.Error());
    }
    ManagedFile managed(port, path.Value());
    auto object = std::make_unique<FileStorageImpl>();
    object->Initialize(port);

    for (auto it = fileContent.begin(); it != fileContent.end(); ++it) {
        auto result = managed.CheckMaximumQuotaStorage(it->initContent.size());
        if (!result) {
            return result;
        }
        auto result_physicalstorage = managed.CheckFreePhysicalStorage(it->initContent.size());
        if (!result_physicalstorage) {
            return result_physicalstorage;
        }
        bool is_file_created = false;
        if (it->updateStrategy >= 0) {
            if ((it->updateStrategy
                    == static_cast<std::uint32_t>(PersistencyElementLevelUpdateStrategyEnum::kKeepExisting))
                || (it->updateStrategy
                    == static_cast<std::uint32_t>(PersistencyElementLevelUpdateStrategyEnum::kOverwrite))) {
                auto write_result = object->WriteFileWithInitContent(path.Value(), it);
                if (write_result) {
                    UpdateFileInfo(it->fileName,
                        false,
                        true,
                        FileCreationStateImpl::kCreatedDuringInstallion,
                        FileModificationStateImpl::kModifiedDuringUpdate);
                }
            }
            is_file_created = true;
        }
        if ((!is_file_created)
            && (ManifestHelper::GetUpdateStrategy(port)
                == static_cast<std::uint32_t>(PersistencyCollectionLevelUpdateStrategyEnum::kKeepExisting))) {
            auto write_result = object->WriteFileWithInitContent(path.Value(), it);
            if (write_result) {
                UpdateFileInfo(it->fileName,
                    false,
                    true,
                    FileCreationStateImpl::kCreatedDuringInstallion,
                    FileModificationStateImpl::kModifiedDuringUpdate);
            }
        }
    }
    UpdateGlobalFileStorageInstances(port);
    return Result<void>::FromValue();
}

Result<void> UpdatePer::UpdateAllFileStorages()
{
    Vector<ara::core::InstanceSpecifier> fileStorageInterfaceInstanceSpecifiers
        = ManifestHelper::GetFileStorageInterfaceInstanceSpecifiers();
    for (auto& fileInterfaceSpecifier : fileStorageInterfaceInstanceSpecifiers) {
        auto path = ManifestHelper::GetPortPath(fileInterfaceSpecifier);
        if (!UpdatePer::PathExists(path.Value())) {
            InstallFileStorage(fileInterfaceSpecifier);
        } else {
            UpdateFileStorage(fileInterfaceSpecifier);
        }
    }

    auto stored_instances = g_factoriesRegistry().filestorage_instances_;
    fileStorageInterfaceInstanceSpecifiers = ManifestHelper::GetFileStorageInterfaceInstanceSpecifiers();
    for (auto it = stored_instances.begin(); it != stored_instances.end(); ++it) {
        bool file_found = false;
        for (auto it1 = fileStorageInterfaceInstanceSpecifiers.begin();
             it1 != fileStorageInterfaceInstanceSpecifiers.end();
             ++it1) {
            if (it->first == *it1) {
                file_found = true;
                break;
            }
        }
        if (!file_found) {
            fs::remove_all((it->second).c_str());
            it = g_factoriesRegistry().filestorage_instances_.erase(it);
        }
    }
    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00281, d4cb95394c98710cc5adb965536e4aeb7dede753}
/// @uptrace{SWS_PER_00283, 8e3f26876337d0e6d30e600c2279ae3c9805f46a}
/// @uptrace{SWS_PER_00392, dcc3d4fc5f07917806e6275c51e2cab91661de28}
/// @uptrace{SWS_PER_00393, eabf25d15139ab50483dc6932c6abdfc2cd0aaf9}
/// @uptrace{SWS_PER_00394, 984db7414780b88c41ba0f5ced9ef12079d36c26}
/// @uptrace{SWS_PER_00395, 04adb4ef2d64eb8365136152f5e6961a37fdcbe4}
Result<void> UpdatePer::UpdateFileStorage(const ara::core::InstanceSpecifier& port)
{
    Vector<ara::core::String> storedFileList;
    auto path = ManifestHelper::GetPortPath(port);
    for (auto& p : fs::directory_iterator(path.Value().c_str())) {
        storedFileList.push_back(p.path().stem().string());
        //        storedFileList.push_back(p);
    }

    auto readRes = GetConsolidatedFileInitData(port);
    if (!readRes) {
        return Result<void>::FromError(readRes.Error());
    }

    Vector<FileInitData> fileContent = std::move(readRes).Value();
    ManagedFile managed(port, path.Value());
    auto object = std::make_unique<FileStorageImpl>();
    object->Initialize(port);

    for (auto it = fileContent.begin(); it != fileContent.end(); ++it) {
        auto result = managed.CheckMaximumQuotaStorage(it->initContent.size());
        if (!result) {
            return result;
        }
        auto result_physicalstorage = managed.CheckFreePhysicalStorage(it->initContent.size());
        if (!result_physicalstorage) {
            return result_physicalstorage;
        }

        bool file_found = false;
        for (auto it1 = storedFileList.begin(); it1 != storedFileList.end(); ++it1) {
            if (it->fileName == *it1) {
                file_found = true;
                break;
            }
        }
        if (!file_found) {
            auto write_result = object->WriteFileWithInitContent(path.Value(), it);
            if (write_result) {
                UpdateFileInfo(it->fileName,
                    false,
                    true,
                    FileCreationStateImpl::kCreatedDuringUpdate,
                    FileModificationStateImpl::kModifiedDuringUpdate);
            }
        }
    }
    for (auto it = storedFileList.begin(); it != storedFileList.end(); ++it) {
        bool file_found = false;
        for (auto it1 = fileContent.begin(); it1 != fileContent.end(); ++it1) {
            auto result = managed.CheckMaximumQuotaStorage(it1->initContent.size());
            if (!result) {
                return result;
            }
            auto result_physicalstorage = managed.CheckFreePhysicalStorage(it1->initContent.size());
            if (!result_physicalstorage) {
                return result_physicalstorage;
            }
            if (*it == it1->fileName) {
                if (it1->updateStrategy
                    == static_cast<std::uint32_t>(PersistencyElementLevelUpdateStrategyEnum::kOverwrite)) {
                    auto write_result = object->WriteFileWithInitContent(path.Value(), it1);
                    if (write_result) {
                        UpdateFileInfo(it1->fileName,
                            false,
                            true,
                            FileCreationStateImpl::kCreatedDuringUpdate,
                            FileModificationStateImpl::kModifiedDuringUpdate);
                    }
                    file_found = true;
                    break;
                }
                if ((it1->updateStrategy
                        == static_cast<std::uint32_t>(PersistencyElementLevelUpdateStrategyEnum::kDelete))
                    || (ManifestHelper::GetUpdateStrategy(port)
                        == static_cast<std::uint32_t>(PersistencyCollectionLevelUpdateStrategyEnum::kDelete))) {
                    fs::remove((path.Value() + *it).c_str());
                    file_found = true;
                    break;
                }
            }
        }
        if ((!file_found)
            && (ManifestHelper::GetUpdateStrategy(port)
                == static_cast<std::uint32_t>(PersistencyCollectionLevelUpdateStrategyEnum::kDelete))) {
            fs::remove((path.Value() + *it).c_str());
        }
    }
    return Result<void>::FromValue();
}

Result<kvs_items_t> UpdatePer::GetConsolidatedKvsPairs(const ara::core::InstanceSpecifier& port)
{
    ara::core::String keyValuepairs;
    Vector<ara::core::InstanceSpecifier> kvsInterfaceInstanceSpecifiers
        = ManifestHelper::GetKvsInterfaceInstanceSpecifiers();
    Vector<ara::core::InstanceSpecifier> kvsInstanceSpecifiers = ManifestHelper::GetKvsInstanceSpecifiers();
    for (auto& kvsInterfaceSpecifier : kvsInterfaceInstanceSpecifiers) {
        if (port == kvsInterfaceSpecifier) {
            for (auto& kvsSpecifier : kvsInstanceSpecifiers) {
                if (kvsSpecifier == kvsInterfaceSpecifier) {
                    keyValuepairs = ManifestHelper::GetKeyValuePairs(kvsSpecifier);
                    break;
                }
            }
            keyValuepairs += ManifestHelper::GetPerDataRequiredComSpec();
            keyValuepairs += ManifestHelper::GetInterfaceKeyValuePairs(kvsInterfaceSpecifier);
            break;
        }
    }

    if (keyValuepairs.empty()) {
        logger().LogError() << "No initial content for specifier <" << port.ToString() << ">";
        return Result<kvs_items_t>::FromError(ara::per::PerErrc::kInitValueNotAvailable);
    }

    auto readRes = ara::per::kvsparser::parseKvsJsonFromString(keyValuepairs);
    kvs_items_t kvsItems = std::move(readRes).Value();
    for (auto it = kvsItems.begin(); it != kvsItems.end(); ++it) {
        auto it1 = it;
        for (it1 = ++it1; it1 != kvsItems.end(); ++it1) {
            if (it->GetKey() == it1->GetKey()) {
                it1 = kvsItems.erase(it1);
            }
        }
    }
    return Result<kvs_items_t>::FromValue(kvsItems);
}

Result<Vector<FileInitData>> UpdatePer::GetConsolidatedFileInitData(const ara::core::InstanceSpecifier& port)
{
    Vector<FileInitData> fileContent;
    Vector<FileInitData> fileInterfaceContent;
    Vector<ara::core::InstanceSpecifier> fileStorageInterfaceInstanceSpecifiers
        = ManifestHelper::GetFileStorageInterfaceInstanceSpecifiers();
    Vector<ara::core::InstanceSpecifier> fileStorageInstanceSpecifiers
        = ManifestHelper::GetFileStorageInstanceSpecifiers();
    for (auto& fileInterfaceSpecifier : fileStorageInterfaceInstanceSpecifiers) {
        if (port == fileInterfaceSpecifier) {
            for (auto& fileSpecifier : fileStorageInstanceSpecifiers) {
                if (fileSpecifier == fileInterfaceSpecifier) {
                    fileContent = ManifestHelper::GetFileInitialData(fileSpecifier);
                    break;
                }
            }
            fileInterfaceContent = ManifestHelper::GetInterfaceFileInitialData(fileInterfaceSpecifier);
            fileContent.insert(fileContent.end(), fileInterfaceContent.begin(), fileInterfaceContent.end());
            break;
        }
    }
    if (fileContent.empty()) {
        logger().LogError() << "No initial content for specifier <" << port.ToString() << ">";
        return Result<Vector<FileInitData>>::FromError(ara::per::PerErrc::kInitValueNotAvailable);
    }

    for (auto it = fileContent.begin(); it != fileContent.end(); ++it) {
        auto it1 = it;
        for (it1 = ++it1; it1 != fileContent.end(); ++it1) {
            if (it->fileName == it1->fileName) {
                if (it->initContent == "") {
                    it->initContent = it1->initContent;
                }
                it1 = fileContent.erase(it1);
                break;
            }
        }
    }
    return Result<Vector<FileInitData>>::FromValue(fileContent);
}

Result<void> UpdatePer::UpdateGlobalKvsInstances(const ara::core::InstanceSpecifier& port)
{
    auto instance = g_kvsRegistry().kvs_instances_.find(port);

    if (instance != g_kvsRegistry().kvs_instances_.end()) {
        return Result<void>::FromValue();
    }
    auto path = ManifestHelper::GetPortPath(port);
    g_kvsRegistry().kvs_instances_[port] = path.Value();
    return Result<void>::FromValue();
}

Result<void> UpdatePer::UpdateGlobalFileStorageInstances(const ara::core::InstanceSpecifier& port)
{
    auto instance = g_factoriesRegistry().filestorage_instances_.find(port);

    if (instance != g_factoriesRegistry().filestorage_instances_.end()) {
        return Result<void>::FromValue();
    }
    auto path = ManifestHelper::GetPortPath(port);
    g_factoriesRegistry().filestorage_instances_[port] = path.Value();
    return Result<void>::FromValue();
}
}  // namespace per
}  // namespace ara
