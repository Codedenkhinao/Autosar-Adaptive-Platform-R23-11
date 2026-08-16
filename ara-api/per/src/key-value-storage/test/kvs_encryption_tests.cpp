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
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/test_helpers/manifest_data.h"

#include "ara/per/test/file/file_helper.h"

#include "ara/core/instance_specifier.h"

#include "ara/per/test/per_base_test.h"

using ara::core::String;

using ara::per::FileHelper;
using ara::per::KeyValueStorage;
using ara::per::ManifestHelper;
using ara::core::String;
using ara::core::StringView;

namespace
{

constexpr auto kEncryptedName = "encrypted_db";
constexpr auto kEncryptedPath = "encrypted_db.json";
constexpr auto kEncrypedCypherParams = "cypher_params";
constexpr auto kNonEncryptedName = "non_encrypted_db";
constexpr auto kNonEncryptedPath = "non_encrypted_db.json";
constexpr auto kNonEncrypedCypherParams = "";

}  // namespace

namespace ara
{
namespace per
{
struct KVSEncryptionTests : test::PerBaseTest
{
    void SetUp() override
    {
        FileHelper::CreateFile(kEncryptedPath);
        ASSERT_TRUE(FileHelper::PathExists(kEncryptedPath));

        FileHelper::CreateFile(kNonEncryptedPath);
        ASSERT_TRUE(FileHelper::PathExists(kNonEncryptedPath));

        manifestData_ = {
            ara::per::ManifestData(ara::core::InstanceSpecifier("ara/port/encrypted"),
                false,
                kEncryptedName,
                kEncryptedPath,
                128,
                8192,
                1,
                "",
                testFileInitData,
                false,
                false,
                0,
                0,
                "",
                "",
                "",
                kEncrypedCypherParams),
            ara::per::ManifestData(ara::core::InstanceSpecifier("ara/port/non_encrypted"),
                false,
                kNonEncryptedName,
                kNonEncryptedPath,
                128,
                8192,
                1,
                "",
                testFileInitData,
                false,
                false,
                0,
                0,
                "",
                "",
                "",
                ""),
        };

        manifest_.AccessInstance().AddData(manifestData_);
    }

    void TearDown() override
    {
        FileHelper::DeleteFile(kEncryptedPath);
        ASSERT_FALSE(FileHelper::PathExists(kEncryptedPath));

        FileHelper::DeleteFile(kNonEncryptedPath);
        ASSERT_FALSE(FileHelper::PathExists(kNonEncryptedPath));
    }

protected:
    DefaultTestManifest manifest_;
    ara::core::Vector<ManifestData> manifestData_;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
};

TEST_F(KVSEncryptionTests, KVSDatabaseIsEncrypted)
{
    constexpr auto kStringValueName = "string-value";
    const String kStringValue = "This is string value";

    constexpr auto kIntegerValueName = "integer-value";
    const std::int32_t kIntegerValue = 12345;

    {
        auto result = ara::per::OpenKeyValueStorage(manifestData_[0].specifier_);
        ASSERT_TRUE(result);

        auto encrypted = std::move(result).Value();
        encrypted->SetValue(kStringValueName, kStringValue);
        encrypted->SetValue(kIntegerValueName, kIntegerValue);
        encrypted->SyncToStorage();
    }

    {
        auto result = ara::per::OpenKeyValueStorage(manifestData_[1].specifier_);
        ASSERT_TRUE(result);

        auto nonEncrypted = std::move(result).Value();
        nonEncrypted->SetValue(kStringValueName, kStringValue);
        nonEncrypted->SetValue(kIntegerValueName, kIntegerValue);
        nonEncrypted->SyncToStorage();
    }

    String encryptedContent = FileHelper::ReadFromFile(manifestData_[0].uri_);
    String nonEncryptedContent = FileHelper::ReadFromFile(manifestData_[1].uri_);
    EXPECT_NE(encryptedContent, nonEncryptedContent);

    manifest_.AccessInstance().ChangeEncryptionData(manifestData_[0].specifier_, "");
    auto result = ara::per::OpenKeyValueStorage(manifestData_[0].specifier_);

    // With current encryption imitation algorithm database loading is expected to fail
    // So, if it failed test is considered passed
    if (!result) {
        return;
    }

    // But in case of unexpected successfull database loading
    // we check that all values are either missing or currupted
    auto unauthorised = std::move(result).Value();
    auto readStringValue = unauthorised->GetValue<String>(kStringValueName);
    EXPECT_FALSE(readStringValue.HasValue());

    auto readIntegerValue = unauthorised->GetValue<std::int32_t>(kIntegerValueName);
    EXPECT_FALSE(readIntegerValue.HasValue());
}

TEST_F(KVSEncryptionTests, KVSDatabaseEncryptionDecryption)
{
    constexpr auto kStringValueName = "string-value";
    const String kStringValue = "This is string value";

    constexpr auto kIntegerValueName = "integer-value";
    const std::int32_t kIntegerValue = 12345;

    {
        auto result = ara::per::OpenKeyValueStorage(manifestData_[0].specifier_);
        ASSERT_TRUE(result);

        auto db = std::move(result).Value();
        db->SetValue(kStringValueName, kStringValue);
        db->SetValue(kIntegerValueName, kIntegerValue);
        db->SyncToStorage();
    };

    {
        auto result = ara::per::OpenKeyValueStorage(manifestData_[0].specifier_);
        ASSERT_TRUE(result);

        auto db = std::move(result).Value();

        auto readStringValue = db->GetValue<String>(kStringValueName);
        EXPECT_TRUE(readStringValue.HasValue());
        EXPECT_EQ(readStringValue.Value(), kStringValue);

        auto readIntegerValue = db->GetValue<std::int32_t>(kIntegerValueName);
        EXPECT_TRUE(readIntegerValue.HasValue());
        EXPECT_EQ(readIntegerValue.Value(), readIntegerValue);
    };
}

}  // namespace per
}  // namespace ara
