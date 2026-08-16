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

#include <algorithm>
#include <list>
#include <random>

#include "update_persistency.h"
#include "ara/per/test/per_base_test.h"
#include "ara/per/key_value_storage.h"
#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/test_helpers/manifest_data.h"

#include "ara/per/test/file/file_helper.h"

#include "ara/core/instance_specifier.h"

using ara::core::String;
using ara::core::Vector;

using ara::per::OpenKeyValueStorage;
using ara::per::RecoverKeyValueStorage;
using ara::per::FileHelper;
using ara::per::KeyValueStorage;
using ara::per::ManifestHelper;
using ara::core::String;
using ara::core::StringView;
using ara::core::Vector;

namespace
{

constexpr auto kDatabaseName = "database_file";
constexpr auto kDatabaseFileName = "database_file.json";
constexpr auto kDatabaseNamewithInitData = "database_file_withinit";
constexpr auto kDatabaseFileNamewithInitData = "database_file_withinit.json";
constexpr auto kDatabasesCount = 5u;
constexpr auto kMinimumValidDatabases = 3u;

constexpr auto kUint16Name = "uint16Value";
const std::uint16_t kUint16Value = static_cast<std::uint16_t>(1000);
constexpr auto kInt16Name = "int16Value";
const std::int16_t kInt16Value = static_cast<std::int16_t>(-2000);
constexpr auto kBoolName = "boolValue";
const bool kBoolValue = true;
constexpr auto kStringName = "stringValue";
const String kStringValue = "Ich verstehe nur Bahnhof!";
constexpr auto kRedundantFileSuffix = ".copy";

std::default_random_engine g_random;
bool g_bNeedRedundancy = true;

bool CorruptValuesFixedWay(ara::core::String path)
{
    ara::core::String corrupted_content
        = "[{\"key\":\"uint16Value\",\"value\":{\"string\":\"ffff\"}},{\"key\":\"int16Value\",\"value\":{\"string\":"
          "\"35a2\"}},{\"key\":\"boolValue\",\"value\":{\"string\":\"00\"}},{\"key\":\"stringValue\",\"value\":{"
          "\"string\":\"001266f686e61624022757e602568656473727566702863694f5\"}}]\n";
    FileHelper::WriteToFile(path, corrupted_content);
    return true;
}

bool CorruptValuesUniqueWay(ara::core::String path, std::int8_t unique_corruptor)
{
    ara::core::String corrupted_content = "corrupted content" + std::to_string(unique_corruptor);
    FileHelper::WriteToFile(path, corrupted_content);
    return true;
}

bool CorruptFileContent(ara::core::String path)
{
    if (FileHelper::PathExists(path)) {
        FileHelper::CorruptFile(path);
        return true;
    }
    return false;
}

std::size_t CountFilesToCorrupt(ara::core::InstanceSpecifier const& specifier, bool recoverable)
{
    std::size_t const total_databases = ManifestHelper::GetRedundantCopiesCount(specifier);
    std::size_t const minimum_required = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(specifier);

    return total_databases < minimum_required ? 0 : total_databases - minimum_required + (recoverable ? 0 : 1);
}

Vector<String> GetFilesToCorrupt(ara::per::ManifestData const& manifestData, bool recoverable)
{
    auto databases = FileHelper::GetRedundantPaths(
        ManifestHelper::GetRedundantCopiesCount(manifestData.specifier_), manifestData.uri_);
    ;

    std::shuffle(databases.begin(), databases.end(), g_random);
    databases.resize(std::min(databases.size(), CountFilesToCorrupt(manifestData.specifier_, recoverable)));

    return Vector<String>(databases.begin(), databases.end());
}

}  // namespace

namespace ara
{
namespace per
{
struct KVSRedundancyTests : test::PerBaseTest
{
    void SetUp() override
    {
        FileHelper::CreateFile(kDatabaseFileName);
        FileHelper::CreateFile(kDatabaseNamewithInitData);

        manifestData_ = {ara::per::ManifestData(ara::core::InstanceSpecifier("ara/port/simple"),
                             false,
                             kDatabaseName,
                             kDatabaseFileName,
                             128,
                             8192,
                             1,
                             "",
                             testFileInitData,
                             true,
                             false,
                             3,
                             2,
                             "",
                             "",
                             "",
                             ""),
            ara::per::ManifestData(ara::core::InstanceSpecifier("ara/port/simplewithinitdata"),
                false,
                kDatabaseNamewithInitData,
                kDatabaseFileNamewithInitData,
                128,
                8192,
                1,
                "[{\"key\":\"boolValue\",\"value\":{\"bool\":true}},{\"key\":\"boolValue-updatestrategy\",\"value\":{"
                "\"uint32\":1}}]",
                testFileNoInitData,
                true,
                false,
                5,
                3,
                "",
                "",
                "",
                "")};

        manifest_.AccessInstance().AddData(manifestData_);

        for (auto const& name : FileHelper::GetRedundantPaths(
                 ManifestHelper::GetRedundantCopiesCount(manifestData_[0].specifier_), manifestData_[0].uri_)) {
            FileHelper::CreateFile(name);
            ASSERT_TRUE(FileHelper::PathExists(name));
        }

        for (auto const& name : FileHelper::GetRedundantPaths(
                 ManifestHelper::GetRedundantCopiesCount(manifestData_[1].specifier_), manifestData_[1].uri_)) {
            FileHelper::CreateFile(name);
            ASSERT_TRUE(FileHelper::PathExists(name));
        }
    }

    void TearDown() override
    {
        for (auto const& name : FileHelper::GetRedundantPaths(
                 ManifestHelper::GetRedundantCopiesCount(manifestData_[0].specifier_), manifestData_[0].uri_)) {
            FileHelper::DeleteFile(name);
            ASSERT_FALSE(FileHelper::PathExists(name));
        }
        FileHelper::DeleteFile(kDatabaseFileName);

        for (auto const& name : FileHelper::GetRedundantPaths(
                 ManifestHelper::GetRedundantCopiesCount(manifestData_[1].specifier_), manifestData_[1].uri_)) {
            FileHelper::DeleteFile(name);
            ASSERT_FALSE(FileHelper::PathExists(name));
        }
        FileHelper::DeleteFile(kDatabaseFileNamewithInitData);
    }

    bool CreateDatabase()
    {
        auto result = OpenKeyValueStorage(manifestData_[0].specifier_);
        if (!result) {
            return false;
        }

        auto db = std::move(result).Value();
        if (!db->SetValue(kUint16Name, kUint16Value) || !db->SetValue(kInt16Name, kInt16Value)
            || !db->SetValue(kBoolName, kBoolValue) || !db->SetValue(kStringName, kStringValue)) {
            return false;
        }
        return db->SyncToStorage().HasValue();
    }

    bool CreateDatabaseWithInitData()
    {
        auto result = OpenKeyValueStorage(manifestData_[1].specifier_);
        if (!result) {
            return false;
        }

        auto db = std::move(result).Value();
        if (!db->SetValue(kUint16Name, kUint16Value) || !db->SetValue(kInt16Name, kInt16Value)
            || !db->SetValue(kBoolName, kBoolValue) || !db->SetValue(kStringName, kStringValue)) {
            return false;
        }
        return db->SyncToStorage().HasValue();
    }

    template <typename T>
    bool CorruptFiles(T corruptor, bool recoverable)
    {
        for (auto const& path : GetFilesToCorrupt(manifestData_[0], recoverable)) {
            // treat files as a separate files, not as a database itself
            g_bNeedRedundancy = false;
            if (!corruptor(path.c_str())) {
                return false;
            }
        }

        g_bNeedRedundancy = true;

        return true;
    }

protected:
    DefaultTestManifest manifest_;
    ara::core::Vector<ManifestData> manifestData_;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
    ara::core::Vector<FileInitData> testFileNoInitData = {{"", ""}};
};

TEST_F(KVSRedundancyTests, SimpleReadWrite)
{
    UpdatePer::InstallAllKeyValueStorages();
    {
        ASSERT_TRUE(CreateDatabase());

        auto result = OpenKeyValueStorage(manifestData_[0].specifier_);
        ASSERT_TRUE(result);
        auto db = std::move(result).Value();

        auto uint16Value = db->GetValue<std::uint16_t>(kUint16Name);
        EXPECT_TRUE(uint16Value.HasValue());
        EXPECT_EQ(uint16Value.Value(), kUint16Value);

        auto int16Value = db->GetValue<std::int16_t>(kInt16Name);
        EXPECT_TRUE(int16Value.HasValue());
        EXPECT_EQ(int16Value.Value(), kInt16Value);

        auto boolValue = db->GetValue<bool>(kBoolName);
        EXPECT_TRUE(boolValue.HasValue());
        EXPECT_EQ(kBoolValue, boolValue.Value());

        auto stringValue = db->GetValue<String>(kStringName);
        EXPECT_TRUE(stringValue.HasValue());
        EXPECT_EQ(kStringValue, stringValue.Value());

        auto result_init = OpenKeyValueStorage(manifestData_[1].specifier_);
        ASSERT_TRUE(result_init);
        auto db_init = std::move(result_init).Value();

        auto boolValue_init = db_init->GetValue<bool>(kBoolName);
        ASSERT_TRUE(boolValue_init);
        EXPECT_EQ(kBoolValue, boolValue_init.Value());
        db_init->SyncToStorage();
    }
}

TEST_F(KVSRedundancyTests, SyncToStorageWritesAllDatabases)
{
    auto const databases = FileHelper::GetRedundantPaths(
        ManifestHelper::GetRedundantCopiesCount(manifestData_[0].specifier_), manifestData_[0].uri_);

    // Check all database files are empty at startup
    for (auto const& name : databases) {
        EXPECT_TRUE(FileHelper::PathExists(name));
        EXPECT_TRUE(FileHelper::ReadFromFile(name).empty());
    }

    ASSERT_TRUE(CreateDatabase());

    // Check all database files have content
    for (auto const& name : databases) {
        EXPECT_TRUE(FileHelper::PathExists(name));
        EXPECT_FALSE(FileHelper::ReadFromFile(name).empty());
    }
}

TEST_F(KVSRedundancyTests, SyncToStorageSucceedsIfStoredMoreFilesThanMinimumRequired)
{
    ASSERT_TRUE(CreateDatabase());

    auto kvs = OpenKeyValueStorage(manifestData_[0].specifier_);
    ASSERT_TRUE(kvs);
    auto db = std::move(kvs).Value();

    const auto locks_count = CountFilesToCorrupt(manifestData_[0].specifier_, true);
    ASSERT_GT(locks_count, 0u);

    Vector<ara::per::ScopedFileLock> locks;
    auto const databases = FileHelper::GetRedundantPaths(
        ManifestHelper::GetRedundantCopiesCount(manifestData_[0].specifier_), manifestData_[0].uri_);
    for (auto i = 0u; i < locks_count; ++i) {
        locks.emplace_back(databases[i]);
    }

    ASSERT_TRUE(db->SyncToStorage());
}

TEST_F(KVSRedundancyTests, RecoverableDataCorruptionWithFixedValues)
{
    ASSERT_TRUE(CreateDatabase());

    // corrupt some data files but keep enough valid files for recovery
    ASSERT_TRUE(CorruptFiles(CorruptValuesFixedWay, true));

    auto result = OpenKeyValueStorage(manifestData_[0].specifier_);
    ASSERT_TRUE(result);
    auto db = std::move(result).Value();

    auto uint16Value = db->GetValue<std::uint16_t>(kUint16Name);
    EXPECT_TRUE(uint16Value.HasValue());
    EXPECT_EQ(uint16Value.Value(), kUint16Value);

    auto int16Value = db->GetValue<std::int16_t>(kInt16Name);
    EXPECT_TRUE(int16Value.HasValue());
    EXPECT_EQ(int16Value.Value(), kInt16Value);

    auto boolValue = db->GetValue<bool>(kBoolName);
    EXPECT_TRUE(boolValue.HasValue());
    EXPECT_EQ(boolValue.Value(), kBoolValue);

    auto stringValue = db->GetValue<String>(kStringName);
    EXPECT_TRUE(stringValue.HasValue());
    EXPECT_EQ(stringValue.Value(), kStringValue);
}

TEST_F(KVSRedundancyTests, RecoverableFileCorruption)
{
    ASSERT_TRUE(CreateDatabase());

    // corrupt some data files but keep enough valid files for recovery
    ASSERT_TRUE(CorruptFiles(CorruptFileContent, true));

    auto result = OpenKeyValueStorage(manifestData_[0].specifier_);
    ASSERT_TRUE(result);
    auto db = std::move(result).Value();

    auto uint16Value = db->GetValue<std::uint16_t>(kUint16Name);
    EXPECT_TRUE(uint16Value.HasValue());
    EXPECT_EQ(uint16Value.Value(), kUint16Value);

    auto int16Value = db->GetValue<std::int16_t>(kInt16Name);
    EXPECT_TRUE(int16Value.HasValue());
    EXPECT_EQ(int16Value.Value(), kInt16Value);

    auto boolValue = db->GetValue<bool>(kBoolName);
    EXPECT_TRUE(boolValue.HasValue());
    EXPECT_EQ(int16Value.Value(), kInt16Value);

    auto stringValue = db->GetValue<String>(kStringName);
    EXPECT_TRUE(stringValue.HasValue());
    EXPECT_EQ(stringValue.Value(), kStringValue);
}

TEST_F(KVSRedundancyTests, UnrecoverableFileCorruption)
{
    ASSERT_TRUE(CreateDatabase());

    std::uint8_t unique_corruptor = 0;
    // corrupt some data files and keep not enough valid files for recovery
    for (auto const& path : GetFilesToCorrupt(manifestData_[0], false)) {
        CorruptValuesUniqueWay(path.c_str(), unique_corruptor);
        unique_corruptor++;
    }

    auto result = OpenKeyValueStorage(manifestData_[0].specifier_);
    ASSERT_FALSE(result);
}

TEST_F(KVSRedundancyTests, DiscardChangesWorksForRedundantDatabases)
{
    ASSERT_TRUE(CreateDatabase());

    auto result = OpenKeyValueStorage(manifestData_[0].specifier_);
    ASSERT_TRUE(result);

    auto db = std::move(result).Value();

    // Do some changes
    auto keyExistsResult = db->KeyExists(kBoolName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_TRUE(keyExistsResult.Value());
    EXPECT_TRUE(db->RemoveKey(kBoolName));
    keyExistsResult = db->KeyExists(kBoolName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_FALSE(keyExistsResult.Value());

    keyExistsResult = db->KeyExists(kStringName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_TRUE(keyExistsResult.Value());
    EXPECT_TRUE(db->RemoveKey(kStringName));
    keyExistsResult = db->KeyExists(kStringName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_FALSE(keyExistsResult.Value());

    // Perform a rollback
    ASSERT_TRUE(db->DiscardPendingChanges());

    // Check values after rollback
    keyExistsResult = db->KeyExists(kBoolName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_TRUE(keyExistsResult.Value());
    keyExistsResult = db->KeyExists(kStringName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_TRUE(keyExistsResult.Value());
}

TEST_F(KVSRedundancyTests, RecoverKeyWithRedundantData)
{
    ASSERT_TRUE(CreateDatabaseWithInitData());
    auto manifest = manifestData_[1];
    {
        auto result = OpenKeyValueStorage(manifest.specifier_);
        ASSERT_TRUE(result);

        auto db = std::move(result).Value();

        auto keyExistsResult = db->KeyExists(kBoolName);
        ASSERT_TRUE(keyExistsResult);
        EXPECT_TRUE(keyExistsResult.Value());

        keyExistsResult = db->KeyExists(kStringName);
        ASSERT_TRUE(keyExistsResult);
        EXPECT_TRUE(keyExistsResult.Value());
    }
    auto storageResult = OpenKeyValueStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
    auto storage = std::move(storageResult).Value();

    // Manually corrupt N - M + 1 redundant files and original file
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifestData_[0].specifier_);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifestData_[0].specifier_);
    for (std::size_t i = 0; i < (nValue - mValue + 1); i++) {
        auto redundantfilename = String(manifest.uri_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(redundantfilename));
        FileHelper::CorruptFile(redundantfilename);
    }

    /*Corrupting original file*/
    FileHelper::CorruptFile(kDatabaseFileNamewithInitData);

    storage->RecoverKey(kUint16Name);
    storage->RecoverKey(kBoolName);
    storage->RecoverKey(kInt16Name);
    storage->RecoverKey(kStringName);

    auto keyExistsResult = storage->KeyExists(kBoolName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_TRUE(keyExistsResult.Value());

    keyExistsResult = storage->KeyExists(kStringName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_TRUE(keyExistsResult.Value());

    keyExistsResult = storage->KeyExists(kInt16Name);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_TRUE(keyExistsResult.Value());

    keyExistsResult = storage->KeyExists(kUint16Name);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_TRUE(keyExistsResult.Value());
}

TEST_F(KVSRedundancyTests, RecoverKeyWithoutInitData)
{
    String test_key_keyname = "TestKey";
    const String test_key_keyname_Value("This is a test sentence");
    /* Without Init Data means there is no init data specified in the Manifest of the KVS */
    auto manifest = manifestData_[0];
    /* Open KVS and write some data into it */
    ASSERT_TRUE(CreateDatabase());
    {
        auto storageResult = OpenKeyValueStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto setvalue_res = storage->SetValue(test_key_keyname, test_key_keyname_Value);
        ASSERT_TRUE(setvalue_res);
        ASSERT_TRUE(storage->SyncToStorage());
    }
    auto storageResult = OpenKeyValueStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
    auto storage = std::move(storageResult).Value();

    // Manually corrupt N - M + 1 redundant files
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifestData_[0].specifier_);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifestData_[0].specifier_);
    for (std::size_t i = 0; i < (nValue - mValue + 1); i++) {
        auto redundantfilename = String(manifest.uri_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(redundantfilename));
        FileHelper::CorruptFile(redundantfilename);
    }

    ASSERT_TRUE(storage->RecoverKey(test_key_keyname));
    auto read_res = storage->GetValue<String>(test_key_keyname);
    ASSERT_FALSE(read_res);
    ASSERT_EQ(read_res.Error(), PerErrc::kKeyNotFound);
}

TEST_F(KVSRedundancyTests, RecoverKeyWithInitData)
{
    String test_key_keyname = "TestKey";
    const String test_key_keyname_Value("This is a test sentence");
    /* With Init Data means there is init data specified in the Manifest of the KVS */
    auto manifest = manifestData_[1];
    /* Open KVS and write some data into it */
    ASSERT_TRUE(CreateDatabaseWithInitData());
    {
        auto storageResult = OpenKeyValueStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto setvalue_res = storage->SetValue(test_key_keyname, test_key_keyname_Value);
        ASSERT_TRUE(setvalue_res);
        ASSERT_TRUE(storage->SyncToStorage());
    }
    {
        auto storageResult = OpenKeyValueStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();

        // Manually corrupt all redundant files
        std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
        for (std::size_t i = 0; i < nValue; i++) {
            auto redundantfilename = String(manifest.uri_) + std::to_string(i) + kRedundantFileSuffix;
            ASSERT_TRUE(FileHelper::PathExists(redundantfilename));
            FileHelper::CorruptFile(redundantfilename);
        }

        ASSERT_TRUE(storage->RecoverKey(kBoolName));
        ASSERT_TRUE(storage->RecoverKey(test_key_keyname));
    }
    auto storageResult = OpenKeyValueStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);
    auto storage = std::move(storageResult).Value();
    /* Recover kBoolName because kBoolName is init value */
    auto read_res = storage->GetValue<bool>(kBoolName);
    ASSERT_TRUE(read_res.HasValue());
    EXPECT_EQ(read_res.Value(), true);
    auto read_res_string = storage->GetValue<String>(test_key_keyname);
    ASSERT_TRUE(read_res_string.HasValue());
    EXPECT_EQ(read_res_string.Value(), test_key_keyname_Value);
}

TEST_F(KVSRedundancyTests, RecoverKeyValueStorageWithRedundantData)
{
    String customStringContent = "Doch ich kann alles verstehen";
    constexpr auto customUint16Name = "customUint16Value";
    const std::uint16_t customUint16Value = static_cast<std::uint16_t>(1997);
    auto manifest = manifestData_[1];
    ASSERT_TRUE(CreateDatabaseWithInitData());
    {
        auto storageResult = OpenKeyValueStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto custom_accessor_res = storage->SetValue(customUint16Name, customUint16Value);
        ASSERT_TRUE(custom_accessor_res);
        ASSERT_TRUE(storage->SyncToStorage());

        auto accessor_res = storage->SetValue(kStringName, customStringContent);
        ASSERT_TRUE(accessor_res);
        ASSERT_TRUE(storage->SyncToStorage());
    }
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
    // Manually corrupt N - M + 1 redundant files and original file
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifest.specifier_);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    for (std::size_t i = 0; i < (nValue - mValue + 1); i++) {
        auto redundantfilename = String(manifest.uri_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(redundantfilename));
        FileHelper::CorruptFile(redundantfilename);
    }
    FileHelper::CorruptFile(manifest.uri_);

    {
        auto storageResult = OpenKeyValueStorage(manifest.specifier_);
        ASSERT_FALSE(storageResult);
    }
    auto result = RecoverKeyValueStorage(manifest.specifier_);
    ASSERT_TRUE(result);

    auto storageResult = OpenKeyValueStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);

    auto storage = std::move(storageResult).Value();
    auto custom_accessor_res = storage->GetValue<std::uint16_t>(customUint16Name);
    EXPECT_TRUE(custom_accessor_res.HasValue());
    EXPECT_EQ(customUint16Value, custom_accessor_res.Value());

    auto accessor_res = storage->GetValue<String>(kStringName);
    EXPECT_TRUE(accessor_res.HasValue());
    EXPECT_EQ(customStringContent, accessor_res.Value());
}

}  // namespace per
}  // namespace ara
