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
#include "key_value_storage_schema.h"
#include "update_persistency.h"
#include "compare_versions.h"

#include "ara/per/utility/shared_objects_registry.h"
#include "ara/per/utility/logging.h"
#include "ara/per/kvsparser/json_parser.h"
#include "ara/per/kvstype/internal_access.h"
#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/per_error_domain.h"
#include "file_redundancy.h"
#include "checksum_calculator.h"

#include "ara/core/map.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "ara/core/vector.h"
#include "ara/core/abort.h"

#include "ara/per/test/file/file_helper.h"

#include <boost/filesystem.hpp>

#include <iomanip>
#include <sstream>
#include <unordered_map>

using ara::per::kvsparser::kvs_items_t;
using ara::per::kvstype::KvsType;
using ara::per::UpdatePer;
using ara::core::Result;
using ara::core::Vector;
using ara::core::String;
using ara::core::StringView;
using ara::per::utility::logger;
constexpr auto kRedundantFileSuffix = ".copy";

constexpr auto updateStrategyKeySuffix = "-updatestrategy";

namespace fs = boost::filesystem;

namespace
{
struct KvsTypeHasher
{
    std::size_t operator()(const KvsType& t) const
    {
        ara::per::kvsparser::checksum_type_t checksum = ara::per::kvstype::InternalAccess::GetChecksum(t);
        return checksum == 0 ? ara::per::kvsparser::CalculateChecksum(t).ValueOr(0) : checksum;
    }
};

}  // namespace

namespace ara
{
namespace per
{
utility::SharedObjectsRegistry<KeyValueStorageImpl, KeyValueStorage>& g_kvsRegistry();
utility::SharedObjectsRegistry<KeyValueStorageImpl, KeyValueStorage>& g_kvsRegistry()
{
    static utility::SharedObjectsRegistry<KeyValueStorageImpl, KeyValueStorage> kvsRegistry;
    return kvsRegistry;
}
utility::SharedObjectsRegistry<FileStorageImpl, FileStorage>& g_factoriesRegistry();

/// @uptrace{SWS_PER_00382, c75637123551af8cc51d76aae1d4364669fd4d1e}
/// @uptrace{SWS_PER_00386, 32595d729558e7328caa79912fe5f494e6a14a21}
/// @uptrace{SWS_PER_00387, aab4558d8b062d309db21b4fed0fc40cb593d714}
/// @uptrace{SWS_PER_00396, b1bfcf2b21a4f9aa396ca87e85ad38695fbda4e2}
/// @uptrace{SWS_PER_00446, 615c3ea368cfc52e7791a0dfd269a738df33f638}
/// @uptrace{SWS_PER_00470, f86dcbc1a39177f11ff67a0f8c63b1fd6ffc047a}
/// @uptrace{SWS_PER_00556, cd09cd021357dc6d452aa4872c8b460fcf56eac3}
Result<SharedHandle<KeyValueStorage>> OpenKeyValueStorage(const ara::core::InstanceSpecifier& port) noexcept
{
    if (g_kvsRegistry().kvs_instances_.empty() && g_factoriesRegistry().filestorage_instances_.empty()) {
        UpdatePer::InstallAllKeyValueStorages();
        UpdatePer::InstallAllFileStorages();
    }

    String execVersion = ManifestHelper::GetExecutableVersion();
    utility::logger().LogInfo() << "Opening KVS with executable version" << execVersion;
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
    if (!path) {
        logger().LogError() << "Requested specifier <" << port.ToString() << "> was not found";
        return Result<SharedHandle<KeyValueStorage>>::FromError(path.Error());
    }

    auto isIntegral = utils::CheckMOutOfNCopies(port, path.Value());
    if (!isIntegral) {
        logger().LogError() << "File validation failed for file: " << path.Value();
        return Result<SharedHandle<KeyValueStorage>>::FromError(PerErrc::kValidationFailed);
    }

    return g_kvsRegistry().Get(port);
}

/// @uptrace{SWS_PER_00544, bb0642dbc69504fb2f36bad62c7e865a24c2e13f}
/// @uptrace{SWS_PER_00545, 010f2acabb43744f9a53cb1e2eb0a9e0b066d3e5}
Result<void> RecoverKeyValueStorage(const ara::core::InstanceSpecifier& port) noexcept
{
    auto maxSize = ManifestHelper::GetMaximumAllowedSize(port);
    if (g_kvsRegistry().HasObject(port)) {
        logger().LogError() << "Requested specifier <" << port.ToString()
                            << "> is still busy and recovery will not be done";
        return Result<void>::FromError(PerErrc::kResourceBusy);
    }

    auto object = std::make_unique<KeyValueStorageImpl>();

    object->Recover(port);
    auto kvsSize = object->Size();
    if (kvsSize.Value() > maxSize) {
        return Result<void>::FromError(PerErrc::kOutOfStorageSpace);
    }
    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00544, bb0642dbc69504fb2f36bad62c7e865a24c2e13f}
/// @uptrace{SWS_PER_00545, 010f2acabb43744f9a53cb1e2eb0a9e0b066d3e5}
Result<void> ResetKeyValueStorage(const ara::core::InstanceSpecifier& port) noexcept
{
    auto maxSize = ManifestHelper::GetMaximumAllowedSize(port);
    if (g_kvsRegistry().HasObject(port)) {
        logger().LogError() << "Requested specifier <" << port.ToString()
                            << "> is still busy and reset will not be done";
        return Result<void>::FromError(PerErrc::kResourceBusy);
    }
    auto object = std::make_unique<KeyValueStorageImpl>();

    object->Reset(port);
    auto kvsSize = object->Size();
    if (kvsSize.Value() > maxSize) {
        return Result<void>::FromError(PerErrc::kOutOfStorageSpace);
    }
    return Result<void>::FromValue();
}

// TODOAP: this invalid specifier is a workaround because empty path is not valid and will lead to crush
KeyValueStorageImpl::KeyValueStorageImpl()
    : specifier_("invalid")
{ }

KeyValueStorageImpl::~KeyValueStorageImpl()
{
    g_kvsRegistry().OnObjectDestroyed(specifier_);
}

/// @uptrace{SWS_PER_00544, bb0642dbc69504fb2f36bad62c7e865a24c2e13f}
Result<void> KeyValueStorageImpl::Initialize(const ara::core::InstanceSpecifier& specifier) noexcept
{
    specifier_ = specifier;
    auto maxSize = ManifestHelper::GetMaximumAllowedSize(specifier_);
    auto path = ManifestHelper::GetPortPath(specifier_);
    if (!path) {
        logger().LogError() << "Requested specifier <" << specifier_.ToString() << "> was not found";
        return Result<void>::FromError(path.Error());
    }

    database_ = ManagedFile(specifier_, path.Value());

    // if database is empty, then no need to make json validation & read kvs items as there are no of them
    if (database_.IsEmpty()) {
        return {};
    }

    // Validate against schema
    auto validateRes = ara::per::ValidateAgainstDefaultSchema(database_);

    if (!validateRes) {
        return Result<void>::FromError(validateRes.Error());
    }

    auto readRes = ara::per::kvsparser::parseKvsJson(database_);
    if (!readRes) {
        return Result<void>::FromError(readRes.Error());
    }

    kvs_items_t kvsItems = std::move(readRes).Value();

    ara::core::Map<String, kvs_items_t::iterator> kvsItemsMap;
    for (auto it = kvsItems.begin(); it != kvsItems.end(); ++it) {
        kvsItemsMap[it->GetKey()] = it;
    }

    kvsItemsInAddOrder_.swap(kvsItems);
    kvsItemsMap_.swap(kvsItemsMap);

    auto kvsSize = Size();
    if (kvsSize.Value() > maxSize) {
        return Result<void>::FromError(PerErrc::kOutOfStorageSpace);
    }

    return {};
}

Result<kvs_items_t> KeyValueStorageImpl::ReadKeyValuePairs(const ara::core::InstanceSpecifier& specifier) noexcept
{

    ara::core::String keyValuepairs = ManifestHelper::GetKeyValuePairs(specifier);

    if (keyValuepairs.empty()) {
        logger().LogError() << "No initial data available for requested specifier <" << specifier.ToString() << ">";
        return Result<kvs_items_t>::FromError(ara::per::PerErrc::kInitValueNotAvailable);
    }

    return ara::per::kvsparser::parseKvsJsonFromString(keyValuepairs);
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00538, 1c1af7916e689918ffd80b62f11de415f08e407e}
Result<void> KeyValueStorageImpl::Recover(const ara::core::InstanceSpecifier& specifier) noexcept
{
    auto path = ManifestHelper::GetPortPath(specifier);

    if (!path) {
        logger().LogError() << "Requested specifier <" << specifier.ToString() << "> was not found";
        return Result<void>::FromError(ara::per::PerErrc::kStorageNotFound);
    }
    database_ = ManagedFile(specifier, path.Value());

    // Check if redundancy is enabled
    auto useRedundantCopies = ManifestHelper::UseRedundantCopiesForPort(specifier);
    if (!useRedundantCopies) {
        return Result<void>::FromValue();
    }

    /*Check if CheckMoutofN fail or success*/
    auto isIntegral = utils::CheckMOutOfNCopies(specifier, database_.GetPath().c_str());
    if (isIntegral) {
        logger().LogDebug() << "Key-Value Storage does not require Recovery" << database_.GetPath();
        return Result<void>::FromValue();
    }

    /*Do best effort to get recovery source*/
    auto bestEffortResult = getRecoverySourceByBestEffort(specifier);

    // recoverySource will only have a value, if the best effort check was able to determine a redundant copy which is
    // most likely to be valid
    if (bestEffortResult.HasValue()) {
        std::int32_t recoverySource = bestEffortResult.Value();
        auto recoverySourceFileName = String(path.Value()) + std::to_string(recoverySource) + kRedundantFileSuffix;

        // Recover original file
        fs::copy_file(recoverySourceFileName.c_str(), path.Value().c_str(), fs::copy_option::overwrite_if_exists);

        // Recover redundant copies
        auto redundantfiles = utils::getRedundantFilesName(specifier, path.Value().c_str());
        for (auto name : redundantfiles.Value()) {
            if (recoverySourceFileName == name) {
                continue;
            }
            fs::copy_file(recoverySourceFileName.c_str(), String(name).c_str(), fs::copy_option::overwrite_if_exists);
        }
    } else {
        // In case there is no redundancy determined to be most likely valid, the file will be reset
        Vector<FileInitData> fileContent = ManifestHelper::GetFileInitialData(specifier);
        auto resetDone = false;
        for (auto it = fileContent.begin(); it != fileContent.end(); ++it) {
            if (it->fileName == path.Value()) {
                fs::remove(path.Value().c_str());
                std::fstream file;
                file.open(path.Value().c_str(), std::fstream::out | std::fstream::trunc);
                file.write(it->initContent.data(), it->initContent.size());
                if (file.fail()) {
                    return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
                }
                file.close();
                if (ManifestHelper::UseRedundantCopiesForPort(specifier)) {
                    utils::CreateNCopies(specifier, it->fileName);
                }
                resetDone = true;
            }
        }
        // If there is no initial data available the file will just be deleted
        if (!resetDone) {
            auto deleteRes = database_.Delete();
            if (!deleteRes) {
                return deleteRes;
            }

            auto redundantfiles = utils::getRedundantFilesName(specifier, path.Value().c_str());
            for (auto name : redundantfiles.Value()) {
                fs::remove(name.c_str());
            }
        }
    }
    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00538, 1c1af7916e689918ffd80b62f11de415f08e407e}
ara::core::Result<std::int32_t> KeyValueStorageImpl::getRecoverySourceByBestEffort(
    const ara::core::InstanceSpecifier& specifier) noexcept
{
    // This function offers a best effort check on which redundant copy is most likely valid when the redundancy checks
    // fail. The index of the redundant copy will be returned. When the best effort check is not able to determine the
    // most likely valid copy, an error will be returned.

    // Get path to concatenate file names
    auto pathResult = ManifestHelper::GetPortPath(specifier);
    if (!pathResult) {
        return Result<std::int32_t>::FromError(PerErrc::kStorageNotFound);
    }
    const String path = pathResult.Value();

    // recoverySource will be the index of the redundant copy's file name and is therefore initialized with -1 as an
    // invalid index
    std::int32_t recoverySource = -1;

    if (ManifestHelper::UseCRCForPort(specifier)) {
        String crcFilename = utils::getCRCFileName(path);
        // Load the crc for the original file
        auto loadedCrcRes = utils::LoadCRCForFile(crcFilename);
        if (!loadedCrcRes) {
            return ara::core::Result<std::int32_t>(loadedCrcRes.Error());
        }
        // Get N value of redundancy
        std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(specifier);
        // Iterate over redundant files, calculate the crc and compare it to the loaded crc.
        for (std::size_t i = 0; i < nValue; i++) {
            String redundantFile = String(path) + std::to_string(i) + kRedundantFileSuffix;
            // Calculate the crc for the redundant file
            auto calculatedCrcRes = utils::CalculateCRCForFile(redundantFile);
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
    ara::core::Vector<std::int32_t> equalCopiesVec = utils::CountEqualRedundantFiles(specifier, path.c_str());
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
Result<void> KeyValueStorageImpl::Reset(const ara::core::InstanceSpecifier& specifier) noexcept
{
    specifier_ = specifier;
    auto path = ManifestHelper::GetPortPath(specifier);

    if (!path) {
        logger().LogError() << "Requested specifier <" << specifier.ToString() << "> was not found";
        return Result<void>::FromError(path.Error());
    }

    database_ = ManagedFile(specifier, path.Value());

    auto readRes = ReadKeyValuePairs(specifier);
    if (!readRes) {
        return Result<void>::FromError(readRes.Error());
    }

    kvs_items_t kvsItems = std::move(readRes).Value();

    auto removeRes = RemoveAllKeys();
    if (!removeRes) {
        return Result<void>::FromError(removeRes.Error());
    }

    boost::system::error_code error;
    fs::resize_file(path.Value().c_str(), uintmax_t(0), error);
    if (error) {
        return Result<void>::FromError(ara::per::PerErrc::kPhysicalStorageFailure);
    }

    for (auto it = kvsItems.begin(); it != kvsItems.end(); ++it) {
        SetValueWithType(*it);
    }

    dbChanged_ = true;
    return SyncToStorage();
}

Result<Vector<String>> KeyValueStorageImpl::GetAllKeys() const noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    Vector<String> keys;
    keys.reserve(kvsItemsInAddOrder_.size());

    for (auto& item : kvsItemsInAddOrder_) {
        keys.push_back(item.GetKey());
    }

    return Result<Vector<String>>::FromValue(keys);
}

Result<bool> KeyValueStorageImpl::KeyExists(StringView key) const noexcept
{
    std::lock_guard<std::mutex> lock(guard_);
    return Result<bool>::FromValue(kvsItemsMap_.count(String(key)) > 0);
}

/// @uptrace{SWS_PER_00572, c1bc9f038e77c32d5fcbba4ea9fffc256fa23233}
Result<void> KeyValueStorageImpl::ResetKey(StringView key) noexcept
{
    auto readRes = ReadKeyValuePairs(specifier_);
    if (!readRes) {
        return Result<void>::FromError(readRes.Error());
    }

    kvs_items_t kvsItems = std::move(readRes).Value();

    for (auto it = kvsItems.begin(); it != kvsItems.end(); ++it) {
        if ((it->GetKey() == String(key).c_str()) && (it->GetStatus() != KvsType::Status::kNotFound)) {
            SetValueWithType(*it);
        } else if ((it->GetKey() == String(key).c_str()) && (it->GetStatus() == KvsType::Status::kNotFound)) {
            logger().LogError() << "No initial data available for requested specifier <" << specifier_.ToString()
                                << ">";
            return Result<void>::FromError(ara::per::PerErrc::kInitValueNotAvailable);
        }
    }
    dbChanged_ = true;
    return SyncToStorage();
}

Result<void> KeyValueStorageImpl::RemoveKey(StringView key) noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    if (IsReadOnly()) {
        logger().LogError() << "Requested specifier <" << specifier_.ToString()
                            << "> is read-only, removal will not be done";
        return Result<void>::FromError(PerErrc::kIllegalWriteAccess);
    }

    // First find the right object with the key
    auto it = kvsItemsMap_.find(String(key));
    if (it == kvsItemsMap_.end()) {
        // nothing found, nothing deleted
        return Result<void>::FromError(PerErrc::kKeyNotFound);
    }

    // If we found it, remove it from the ordered list.
    dbChanged_ = true;
    kvsItemsInAddOrder_.erase(it->second);
    kvsItemsMap_.erase(it);

    return Result<void>::FromValue();
}

Result<void> KeyValueStorageImpl::RecoverKey(StringView key) noexcept
{
    auto path = ManifestHelper::GetPortPath(specifier_);

    bool key_found = false;
    if (database_.IsEmpty()) {
        return {};
    }

    /* Check if redundancy is enabled */
    auto useRedundantCopies = ManifestHelper::UseRedundantCopiesForPort(specifier_);
    if (!useRedundantCopies) {
        return Result<void>::FromValue();
    }

    /* Validate against schema */
    auto validateRes = ara::per::ValidateAgainstDefaultSchema(database_);

    if (!validateRes) {
        return Result<void>::FromError(validateRes.Error());
    }

    auto readRes = ara::per::kvsparser::parseKvsJson(database_);
    if (!readRes) {
        return Result<void>::FromError(readRes.Error());
    }

    /* Check if key exists */
    for (auto it = kvsItemsInAddOrder_.begin(); it != kvsItemsInAddOrder_.end(); ++it) {
        if ((it->GetKey() == String(key).c_str())) {
            key_found = true;
            break;
        }
    }

    if (!key_found) {
        logger().LogError() << "The requested key <" << key << "> for the requested specifier <"
                            << specifier_.ToString() << "> was not found";
        return Result<void>::FromError(PerErrc::kKeyNotFound);
    }

    /*Do best effort to get recovery source*/
    auto bestEffortResult = getRecoverySourceByBestEffort(specifier_);

    // recoverySource will only have a value, if the best effort check was able to determine a redundant copy which is
    // most likely to be valid
    if (bestEffortResult.HasValue()) {
        std::int32_t recoverySource = bestEffortResult.Value();
        auto recoverySourceFileName = String(path.Value()) + std::to_string(recoverySource) + kRedundantFileSuffix;

        auto managed_recoverySourceFileName = ManagedFile(specifier_, recoverySourceFileName);
        /* Read all kvs items in recovery source file */
        auto recoverysource_readRes = ara::per::kvsparser::parseKvsJson(managed_recoverySourceFileName);
        if (!recoverysource_readRes) {
            return Result<void>::FromError(readRes.Error());
        }
        kvs_items_t recover_kvsItems = std::move(recoverysource_readRes).Value();

        /* Remove the key from kvsItemsMap and kvsItemsInAddOrder_ */
        for (auto it = kvsItemsInAddOrder_.begin(); it != kvsItemsInAddOrder_.end(); ++it) {
            if ((it->GetKey() == String(key).c_str())) {
                kvsItemsMap_.erase(it->GetKey());
                it = kvsItemsInAddOrder_.erase(it);
                break;
            }
        }

        /* Write the key-value pair from recovery source to kvsItemsInAddOrder_ */
        for (auto it = recover_kvsItems.begin(); it != recover_kvsItems.end(); ++it) {
            if ((it->GetKey() == String(key).c_str())) {
                kvsItemsInAddOrder_.insert(kvsItemsInAddOrder_.end(), *it);
                kvsItemsMap_[String(key).c_str()] = it;
                break;
            }
        }
        dbChanged_ = true;
    } else {
        // In case there is no redundancy determined to be most likely valid, the key will be reset
        auto resetDone = ResetKey(key);
        // If there is no initial data available the key will just be deleted
        if (!resetDone) {
            /* Remove the key from kvsItemsMap and kvsItemsInAddOrder_ */
            for (auto it = kvsItemsInAddOrder_.begin(); it != kvsItemsInAddOrder_.end(); ++it) {
                if ((it->GetKey() == String(key).c_str())) {
                    kvsItemsMap_.erase(it->GetKey());
                    it = kvsItemsInAddOrder_.erase(it);
                    dbChanged_ = true;
                    break;
                }
            }
        }
    }
    return SyncToStorage();
}

Result<void> KeyValueStorageImpl::RemoveAllKeys() noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    if (IsReadOnly()) {
        logger().LogError() << "Requested specifier <" << specifier_.ToString()
                            << "> is read-only, removal will not be done";
        return Result<void>::FromError(PerErrc::kIllegalWriteAccess);
    }

    dbChanged_ = true;
    kvsItemsMap_.clear();
    kvsItemsInAddOrder_.clear();

    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00544, bb0642dbc69504fb2f36bad62c7e865a24c2e13f}
Result<void> KeyValueStorageImpl::SyncToStorage() noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    auto path = ManifestHelper::GetPortPath(specifier_);
    auto maxSize = ManifestHelper::GetMaximumAllowedSize(specifier_);
    auto minSize = ManifestHelper::GetMinimumSustainedSize(specifier_);
    bool syncRequired = dbChanged_;
    // Remove all key with NotSet value before synchronization
    for (auto it = kvsItemsInAddOrder_.begin(); it != kvsItemsInAddOrder_.end();) {
        if (it->GetStatus() != KvsType::Status::kNotFound) {
            ++it;
            continue;
        }

        syncRequired = true;
        kvsItemsMap_.erase(it->GetKey());
        it = kvsItemsInAddOrder_.erase(it);
    }

    // Database has not changed. No need to save.
    if (!syncRequired) {
        return Result<void>::FromValue();
    }
    auto writeRes = ara::per::kvsparser::writeKvsJson(kvsItemsInAddOrder_, database_);

    /// @uptrace{SWS_PER_00321, 6df9b502bf910b0eba74047128e389e5450644c8}
    auto kvsSize = Size();
    if (kvsSize.Value() > maxSize) {
        return Result<void>::FromError(ara::per::PerErrc::kOutOfStorageSpace);
    }

    /// @uptrace{SWS_PER_00320, b99be3c9efe24ff6163bce052dd1b078d4cc9d03}
    if (kvsSize.Value() < minSize) {
        fs::resize_file(path.Value().c_str(), minSize);
    }

    // If we failed to store data we do not reset db_changed_ flag.
    if (writeRes) {
        dbChanged_ = false;
        /*If we successfully store data we will check if kvs database is configured to use redundancy and create
         * redundant files if neccessary*/
        if (ManifestHelper::UseRedundantCopiesForPort(specifier_)) {
            utils::CreateNCopies(specifier_, database_.GetPath());
        }
    }
    return writeRes;
}

Result<void> KeyValueStorageImpl::SyncToStorageInitData() noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    bool syncRequired = dbChanged_;

    // Remove all key with NotSet value before synchronization
    for (auto it = kvsItemsInAddOrder_.begin(); it != kvsItemsInAddOrder_.end();) {
        if (it->GetStatus() != KvsType::Status::kNotFound) {
            ++it;
            continue;
        }

        syncRequired = true;
        kvsItemsMap_.erase(it->GetKey());
        it = kvsItemsInAddOrder_.erase(it);
    }

    // Database has not changed. No need to save.
    if (!syncRequired) {
        return Result<void>::FromValue();
    }

    auto writeRes = ara::per::kvsparser::writeKvsJsonInitData(kvsItemsInAddOrder_, database_);

    // If we failed to store data we do not reset db_changed_ flag.
    if (writeRes) {
        dbChanged_ = false;
        /*If we successfully store data we will check if kvs database is configured to use redundancy and create
         * redundant files if neccessary*/
        if (ManifestHelper::UseRedundantCopiesForPort(specifier_)) {
            utils::CreateNCopies(specifier_, database_.GetPath());
        }
    }

    return writeRes;
}

Result<void> KeyValueStorageImpl::DiscardPendingChanges() noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    // Nothing changed - nothing to discard
    if (!dbChanged_) {
        return Result<void>::FromValue();
    }

    auto result = Initialize(specifier_);
    if (result) {
        dbChanged_ = false;
    }

    return result;
}

bool KeyValueStorageImpl::IsReadOnly() const noexcept
{
    return database_.IsReadOnly();
}

Result<void> KeyValueStorageImpl::SetValueWithType(const KvsType& kvsObj) noexcept
{
    switch (kvsObj.GetType()) {
    case KvsType::Type::kFloat:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), float(kvsObj.GetFloat().Value()));
        break;
    case KvsType::Type::kDouble:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), double(kvsObj.GetDouble().Value()));
        break;
    case KvsType::Type::kSInt8:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), std::int8_t(kvsObj.GetSInt().Value()));
        break;
    case KvsType::Type::kSInt16:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), std::int16_t(kvsObj.GetSInt().Value()));
        break;
    case KvsType::Type::kSInt32:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), std::int32_t(kvsObj.GetSInt().Value()));
        break;
    case KvsType::Type::kSInt64:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), std::int64_t(kvsObj.GetSInt64().Value()));
        break;
    case KvsType::Type::kUInt8:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), std::uint8_t(kvsObj.GetUInt().Value()));
        break;
    case KvsType::Type::kUInt16:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), std::uint16_t(kvsObj.GetUInt().Value()));
        break;
    case KvsType::Type::kUInt32:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), std::uint32_t(kvsObj.GetUInt().Value()));
        break;
    case KvsType::Type::kUInt64:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), std::uint64_t(kvsObj.GetUInt64().Value()));
        break;
    case KvsType::Type::kString:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), String(kvsObj.GetString().Value()));
        break;
    case KvsType::Type::kBoolean:
        ara::per::KeyValueStorage::SetValue(kvsObj.GetKey(), bool(kvsObj.GetBool().Value()));
        break;
    case KvsType::Type::kBinary:
    case KvsType::Type::kObject:
    case KvsType::Type::kNotSet:
    default:
        std::abort();
    }

    return Result<void>::FromValue();
}

Result<void> KeyValueStorageImpl::SetInitValueWithType(const KvsType& kvsObj) noexcept
{
    switch (kvsObj.GetType()) {
    case KvsType::Type::kFloat:
        SetInitValue(kvsObj.GetKey(), float(kvsObj.GetFloat().Value()));
        break;
    case KvsType::Type::kDouble:
        SetInitValue(kvsObj.GetKey(), double(kvsObj.GetDouble().Value()));
        break;
    case KvsType::Type::kSInt8:
        SetInitValue(kvsObj.GetKey(), std::int8_t(kvsObj.GetSInt().Value()));
        break;
    case KvsType::Type::kSInt16:
        SetInitValue(kvsObj.GetKey(), std::int16_t(kvsObj.GetSInt().Value()));
        break;
    case KvsType::Type::kSInt32:
        SetInitValue(kvsObj.GetKey(), std::int32_t(kvsObj.GetSInt().Value()));
        break;
    case KvsType::Type::kSInt64:
        SetInitValue(kvsObj.GetKey(), std::int64_t(kvsObj.GetSInt64().Value()));
        break;
    case KvsType::Type::kUInt8:
        SetInitValue(kvsObj.GetKey(), std::uint8_t(kvsObj.GetUInt().Value()));
        break;
    case KvsType::Type::kUInt16:
        SetInitValue(kvsObj.GetKey(), std::uint16_t(kvsObj.GetUInt().Value()));
        break;
    case KvsType::Type::kUInt32:
        SetInitValue(kvsObj.GetKey(), std::uint32_t(kvsObj.GetUInt().Value()));
        break;
    case KvsType::Type::kUInt64:
        SetInitValue(kvsObj.GetKey(), std::uint64_t(kvsObj.GetUInt64().Value()));
        break;
    case KvsType::Type::kString:
        SetInitValue(kvsObj.GetKey(), String(kvsObj.GetString().Value()));
        break;
    case KvsType::Type::kBoolean:
        SetInitValue(kvsObj.GetKey(), bool(kvsObj.GetBool().Value()));
        break;
    case KvsType::Type::kBinary:
    case KvsType::Type::kObject:
    case KvsType::Type::kNotSet:
    default:
        std::abort();
    }

    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00539, 467ae6f67d07f955f46323e81168d29ca9885e00}
Result<Vector<std::uint8_t>> KeyValueStorageImpl::ReadByteStream(StringView key) const noexcept
{
    using my_result_t = Result<Vector<std::uint8_t>>;

    auto isIntegral = utils::CheckMOutOfNCopies(specifier_, database_.GetPath().c_str());
    if (!isIntegral) {
        logger().LogDebug() << "File validation failed for file: " << database_.GetPath();
        return my_result_t::FromError(isIntegral.Error());
    }

    std::lock_guard<std::mutex> lock(guard_);
    auto position = kvsItemsMap_.find(String(key));
    if (position == kvsItemsMap_.end()) {
        logger().LogError() << "The requested key <" << key << "> for the requested specifier <"
                            << specifier_.ToString() << "> was not found";
        return my_result_t::FromError(PerErrc::kKeyNotFound);
    }

    auto data = (position->second)->GetString();
    if (!data) {
        return my_result_t::FromError(data.Error());
    }

    // Each byte is stored as hex string,
    // values less than 16 are stored with leading 0.
    // So data length should always be even.
    if (data.Value().size() % 2 != 0) {
        logger().LogError() << "Integrity of the requested key <" << key << "> for the requested specifier <"
                            << specifier_.ToString() << "> is corrupted";
        return my_result_t::FromError(PerErrc::kIntegrityCorrupted);
    }

    // Resize the result vector
    Vector<std::uint8_t> result(data.Value().size() / 2, 0);
    for (std::size_t i = 0; i < data.Value().length(); i = i + 2) {
        std::uint16_t var = 0;
        std::stringstream ss;
        ss << std::hex << data.Value().substr(i, 2);
        ss >> var;
        result[i / 2] = static_cast<std::uint8_t>(var);
    }

    return my_result_t::FromValue(std::move(result));
}

Result<void> KeyValueStorageImpl::StoreByteStream(StringView key, const Vector<std::uint8_t>& value) noexcept
{
    std::lock_guard<std::mutex> lock(guard_);

    if (value.empty()) {
        ara::core::Abort("Empty byte stream");
    }

    dbChanged_ = true;

    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (auto byte : value) {
        ss << std::setw(2) << static_cast<std::uint16_t>(byte);
    }

    auto newValue = ara::per::kvstype::CreateKvsType(key, String(ss.str().c_str()));
    // First find the right object with the key
    auto it = kvsItemsMap_.find(newValue.GetKey());

    // If we found it, update existing value
    if (it != kvsItemsMap_.end()) {
        *(it->second) = newValue;
    } else {
        // Not found, add a new value to the DB.
        kvsItemsMap_[newValue.GetKey()] = kvsItemsInAddOrder_.insert(kvsItemsInAddOrder_.end(), std::move(newValue));
    }

    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00491, 3d146c44e29b9835566a1b59b690cd0399509499}
Result<std::uint64_t> GetCurrentKeyValueStorageSize(const ara::core::InstanceSpecifier& port) noexcept
{
    auto kvs = std::make_unique<KeyValueStorageImpl>();
    auto initRes = kvs->Initialize(port);

    if (!initRes) {
        return Result<std::uint64_t>::FromError(initRes.Error());
    }

    return kvs->Size();
}

}  // namespace per
}  // namespace ara
