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

#include "ara/per/key_value_storage.h"
#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/test_helpers/manifest_data.h"
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/per_error_domain.h"

#include "ara/per/test/file/file_helper.h"

#include "ara/core/instance_specifier.h"
#include "ara/core/vector.h"
#include "ara/core/string.h"

#include "ara/per/test/per_base_test.h"
#include "gmock/gmock.h"
#include <boost/filesystem.hpp>

using ::testing::Eq;

namespace fs = boost::filesystem;

constexpr auto kDatabaseName = "database";
constexpr auto kDatabaseFilePath = "database.json";
constexpr auto kReadOnlyDatabaseName = "readOnly";
constexpr auto kReadOnlyDatabaseFile = "readOnly.json";

namespace
{

const double kDoubleValue = 12345.;
const ara::core::String kDoubleKeyName = "doubleValue";
constexpr auto kStringKeyName = "stringValue";
// const ara::core::String kStringKeyName = "stringValue";
const ara::core::String kStringKeyValue = "ThisIsMyStringValue";
constexpr auto keyboolName = "key-bool";
constexpr auto keyuint32Name = "key-uint32";

}  // namespace

namespace ara
{
namespace per
{

struct KVSGeneralTests : test::PerBaseTest
{
    void SetUp() override
    {
        testData = {
            ManifestData(ara::core::InstanceSpecifier("ara/port/simple"),
                false,
                "database",
                "test_folder/test_base",
                100,
                400,
                0,
                "[{\"key\":\"key-bool\",\"value\":{\"bool\":true}},{\"key\":\"key-uint32\",\"value\":{\"uint32\":12345}"
                "}]",
                testFileInitData,
                false,
                false,
                0,
                0,
                "",
                "",
                "",
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/readonly"),
                true,
                "database2",
                "test_folder/test_base2",
                128,
                8192,
                0,
                "[{\"key\":\"key-bool\",\"value\":{\"bool\":true}},{\"key\":\"key-uint32\",\"value\":{\"uint32\":12345}"
                "}]",
                testFileInitData,
                false,
                false,
                0,
                0,
                "",
                "",
                "",
                "")};

        manifest_.AccessInstance().AddData(testData);

        FileHelper::CreateFolder("test_folder/");
    }

    void TearDown() override
    {
        FileHelper::DeleteFolder("test_folder/");
    }

protected:
    ara::core::Vector<ManifestData> testData;
    DefaultTestManifest manifest_;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
};

TEST_F(KVSGeneralTests, InitDataIsWrittenDuringInstall)
{
    {
        /* Test if init data of read-only file is written during install/update */
        ManifestData& data_readonly = testData[1];
        EXPECT_FALSE(FileHelper::PathExists(data_readonly.uri_));
        auto kvs_readonly = ara::per::OpenKeyValueStorage(data_readonly.specifier_);
        ASSERT_TRUE(kvs_readonly);
        EXPECT_TRUE(FileHelper::PathExists(data_readonly.uri_));
        auto stream_readonly = std::move(kvs_readonly.Value());
        auto valuebool = stream_readonly->GetValue<bool>(keyboolName);
        ASSERT_TRUE(valuebool);
        EXPECT_EQ(valuebool.Value(), true);
        auto valueuint32 = stream_readonly->GetValue<uint32_t>(keyuint32Name);
        ASSERT_TRUE(valueuint32);
        EXPECT_EQ(valueuint32.Value(), 12345);
    }

    {
        ManifestData& data_readonly = testData[1];
        EXPECT_TRUE(FileHelper::PathExists(data_readonly.uri_));
        auto kvs_readonly = ara::per::OpenKeyValueStorage(data_readonly.specifier_);
        ASSERT_TRUE(kvs_readonly);
        auto stream_readonly = std::move(kvs_readonly.Value());
        auto value = stream_readonly->SetValue<bool>(keyboolName, false);
        ASSERT_FALSE(value);
        EXPECT_EQ(value.Error(), PerErrc::kIllegalWriteAccess);
    }
}

TEST_F(KVSGeneralTests, OpenExistingDatabaseSucceeds)
{
    EXPECT_FALSE(FileHelper::PathExists("test_folder/test_base2"));
    EXPECT_FALSE(FileHelper::PathExists("test_folder/test_base"));
    ManifestData& data = testData[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);

    EXPECT_TRUE(kvs);
}

TEST_F(KVSGeneralTests, OpenNonExistingDatabaseFails)
{
    ara::core::InstanceSpecifier notExisting("not_existing");

    auto kvs = ara::per::OpenKeyValueStorage(notExisting);
    EXPECT_FALSE(kvs);
    EXPECT_THAT(kvs.Error(), Eq(ara::per::PerErrc::kStorageNotFound));
}

TEST_F(KVSGeneralTests, SyncToStorageSucceedsForNormalFile)
{
    ManifestData& data = testData[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(kvs);

    auto db = std::move(kvs).Value();
    ASSERT_TRUE(db->SetValue(kDoubleKeyName, kDoubleValue));
    ASSERT_TRUE(db->SyncToStorage());

    ara::core::String expectedContent
        = "[{\"key\":\"" + kDoubleKeyName + "\",\"value\":{\"string\":\"00000000801cc840\"}}]";
    ara::core::String content = FileHelper::ReadFromFile(data.uri_.c_str());
    ASSERT_THAT(content, Eq(expectedContent));
}

TEST_F(KVSGeneralTests, SetValueForReadOnlyDatabaseFails)
{
    ManifestData& data = testData[1];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(kvs);

    auto db = std::move(kvs).Value();

    auto result = db->SetValue(kDoubleKeyName, kDoubleValue);
    ASSERT_FALSE(result);
    EXPECT_THAT(result.Error(), Eq(ara::per::PerErrc::kIllegalWriteAccess));
}

TEST_F(KVSGeneralTests, RemoveKeyForReadOnlyDatabaseFails)
{
    ManifestData& data = testData[1];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(kvs);

    auto db = std::move(kvs).Value();

    auto result = db->RemoveKey(kDoubleKeyName);
    ASSERT_FALSE(result);
    EXPECT_THAT(result.Error(), Eq(ara::per::PerErrc::kIllegalWriteAccess));
}

TEST_F(KVSGeneralTests, RemoveAllKeysForReadOnlyDatabaseFails)
{
    ManifestData& data = testData[1];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(kvs);

    auto db = std::move(kvs).Value();

    auto result = db->RemoveAllKeys();
    ASSERT_FALSE(result);
    EXPECT_THAT(result.Error(), Eq(ara::per::PerErrc::kIllegalWriteAccess));
}

TEST_F(KVSGeneralTests, DatabasesWithSameNamesAreShared)
{
    ManifestData& data = testData[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto first = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(first);

    auto second = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(second);

    auto first_kvs = std::move(first).Value();
    auto second_kvs = std::move(second).Value();

    auto keyExistsResult = first_kvs->KeyExists(kStringKeyName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_FALSE(keyExistsResult.Value());

    keyExistsResult = second_kvs->KeyExists(kStringKeyName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_FALSE(keyExistsResult.Value());

    EXPECT_TRUE(first_kvs->SetValue(kStringKeyName, kStringKeyValue));

    keyExistsResult = first_kvs->KeyExists(kStringKeyName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_TRUE(keyExistsResult.Value());

    keyExistsResult = second_kvs->KeyExists(kStringKeyName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_TRUE(keyExistsResult.Value());

    auto first_value = first_kvs->GetValue<ara::core::String>(kStringKeyName);
    EXPECT_TRUE(first_value);

    auto second_value = second_kvs->GetValue<ara::core::String>(kStringKeyName);
    EXPECT_TRUE(second_value);

    EXPECT_EQ(first_value.Value(), second_value.Value());
}

TEST_F(KVSGeneralTests, DiscardChangesSucceedsForNonRedundantDatabase)
{
    ManifestData& data = testData[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);
    EXPECT_TRUE(kvs);

    auto db = std::move(kvs).Value();

    // Ensure key is removed
    auto keyExistsResult = db->KeyExists(kStringKeyName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_FALSE(keyExistsResult.Value());

    EXPECT_TRUE(db->SetValue(kStringKeyName, kStringKeyValue));

    keyExistsResult = db->KeyExists(kStringKeyName);
    ASSERT_TRUE(keyExistsResult);
    EXPECT_TRUE(keyExistsResult.Value());

    ASSERT_TRUE(db->DiscardPendingChanges());
    keyExistsResult = db->KeyExists(kDoubleKeyName);
    ASSERT_TRUE(keyExistsResult);
    ASSERT_FALSE(keyExistsResult.Value());
}

TEST_F(KVSGeneralTests, GetCurrentKeyValueStorageSize)
{
    ManifestData& data = testData[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(kvs);

    auto db = std::move(kvs).Value();
    ASSERT_TRUE(db->SetValue(kDoubleKeyName, kDoubleValue));
    ASSERT_TRUE(db->SyncToStorage());

    auto size = fs::file_size(data.uri_.c_str());

    auto resultSize_ = ara::per::GetCurrentKeyValueStorageSize(data.specifier_);
    ASSERT_TRUE(resultSize_.HasValue());
    auto resultSize = std::move(resultSize_).Value();

    EXPECT_EQ(resultSize, size);
}

TEST_F(KVSGeneralTests, GetCurrentKeyValueStorageSizeWithBackup)
{
    ManifestData& data = testData[0];
    ScopedFile database(data.uri_);
    ara::core::String backupFileName = data.uri_ + "-backup";
    FileHelper::CreateFile(backupFileName);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));
    ASSERT_TRUE(FileHelper::PathExists(backupFileName));

    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(kvs);

    auto db = std::move(kvs).Value();
    ASSERT_TRUE(db->SetValue(kDoubleKeyName, kDoubleValue));
    ASSERT_TRUE(db->SyncToStorage());
    FileHelper::WriteToFile(backupFileName, FileHelper::ReadFromFile(data.uri_));

    auto size = fs::file_size(data.uri_.c_str());
    size += fs::file_size(backupFileName.c_str());

    auto resultSize_ = ara::per::GetCurrentKeyValueStorageSize(data.specifier_);
    ASSERT_TRUE(resultSize_.HasValue());
    auto resultSize = std::move(resultSize_).Value();

    EXPECT_EQ(resultSize, size);
}

TEST_F(KVSGeneralTests, ResetKeyValueStorage)
{
    ManifestData& data = testData[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto reset = ara::per::ResetKeyValueStorage(data.specifier_);
    ASSERT_TRUE(reset);

    ara::core::String expectedContent
        = "[{\"key\":\"key-bool\",\"value\":{\"string\":\"01\"}},{\"key\":\"key-uint32\",\"value\":{\"string\":"
          "\"39300000\"}}]";
    ara::core::String content = FileHelper::ReadFromFile(data.uri_.c_str());
    ASSERT_THAT(content, Eq(expectedContent));
}

TEST_F(KVSGeneralTests, ResetKey)
{
    ManifestData& data = testData[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(kvs);

    auto db = std::move(kvs).Value();
    ASSERT_TRUE(db->SetValue("key-bool", bool(false)));
    ASSERT_TRUE(db->SyncToStorage());

    auto first_value = db->GetValue<bool>("key-bool");
    EXPECT_TRUE(first_value);

    auto reset = db->ResetKey("key-bool");
    ASSERT_TRUE(reset);

    auto second_value = db->GetValue<bool>("key-bool");
    EXPECT_TRUE(second_value);

    EXPECT_NE(first_value.Value(), second_value.Value());
}

TEST_F(KVSGeneralTests, MaximumAllowedSize)
{
    ManifestData& data = testData[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(kvs);

    auto db = std::move(kvs).Value();
    ASSERT_TRUE(db->SetValue("key-uint32", static_cast<std::uint32_t>(54321)));
    ASSERT_TRUE(db->SetValue("key-uint32_1", static_cast<std::uint32_t>(54321)));
    ASSERT_TRUE(db->SetValue("key-uint32_2", static_cast<std::uint32_t>(54321)));
    ASSERT_TRUE(db->SetValue("key-uint32_3", static_cast<std::uint32_t>(54321)));

    auto result = db->SyncToStorage();
    ASSERT_FALSE(result);
    EXPECT_THAT(result.Error(), Eq(ara::per::PerErrc::kOutOfStorageSpace));
}

TEST_F(KVSGeneralTests, MinimumSustainedSize)
{
    ManifestData& data = testData[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(kvs);

    auto db = std::move(kvs).Value();
    ASSERT_TRUE(db->SetValue(kDoubleKeyName, kDoubleValue));
    ASSERT_TRUE(db->SyncToStorage());

    auto result = db->RemoveKey(kDoubleKeyName);
    ASSERT_TRUE(result);
    ASSERT_TRUE(db->SyncToStorage());

    auto size = fs::file_size(data.uri_.c_str());

    EXPECT_EQ(size, 100);
}
}  // namespace per
}  // namespace ara
