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

/// @file
/// @brief Test cases for the key-value-storage schema validation

#include "key-value-storage/key_value_storage_schema.h"
#include "ara/per/kvstype/kvs_type.h"
#include "ara/per/key_value_storage.h"
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/per_error_domain.h"

#include "ara/per/test/file/file_helper.h"

#include "ara/per/test/per_base_test.h"

using ara::per::FileHelper;
using ara::per::ScopedFile;
using ara::per::KeyValueStorage;
using ara::per::kvstype::KvsType;
using ara::per::kvstype::CreateKvsType;
using ara::per::PerErrc;

using ara::per::OpenKeyValueStorage;
using ara::per::ValidateAgainstDefaultSchema;

namespace
{
const auto kDatabaseSpecifier = ara::core::InstanceSpecifier("ara/port/simple");
constexpr auto kDatabaseFilePath = "database.json";
}  // namespace

namespace ara
{
namespace per
{

struct KvsSchemaValidationTest : test::PerBaseTest
{
    void SetUp() override
    {
        testData_ = ManifestData(kDatabaseSpecifier,
            false,
            "database",
            kDatabaseFilePath,
            128,
            8192,
            0,
            "",
            testFileInitData,
            false,
            false,
            0,
            0,
            "",
            "",
            "",
            "");

        manifest_.AccessInstance().AddData(testData_);
        managed_ = ManagedFile(kDatabaseSpecifier, kDatabaseFilePath);
    }

protected:
    KvsType CreateDatabaseContents()
    {
        KvsType sub_object1;
        sub_object1.SetKey("subObj1");
        sub_object1.AddArrayItem(CreateKvsType("id", "Xa"));
        sub_object1.AddArrayItem(CreateKvsType("triggeredFrequency", 40));

        KvsType sub_object2;
        sub_object2.SetKey("subObj2");
        sub_object2.AddArrayItem(CreateKvsType("id", "Xb"));
        sub_object2.AddArrayItem(CreateKvsType("triggeredBy", "Xa"));

        KvsType main_object;
        main_object.AddArrayItem(sub_object1);
        main_object.AddArrayItem(sub_object2);

        return main_object;
    }

    DefaultTestManifest manifest_;
    ManifestData testData_;
    ManagedFile managed_;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
};

static bool ErrorIs(ara::core::ErrorCode const& error, ara::per::PerErrc code)
{
    return error.Value() == static_cast<ara::per::PerErrorDomain::CodeType>(code);
}

TEST_F(KvsSchemaValidationTest, ValidateAgainstDefaultSchemaSucceeds)
{
    ScopedFile _(kDatabaseFilePath);

    auto result = OpenKeyValueStorage(kDatabaseSpecifier);
    ASSERT_TRUE(result);
    auto db = std::move(result).Value();

    auto serialized = CreateDatabaseContents().SerializeKvsData();
    ASSERT_TRUE(serialized);

    db->SetValue("activities", serialized.Value());
    db->SyncToStorage();

    EXPECT_TRUE(ValidateAgainstDefaultSchema(managed_));
}

TEST_F(KvsSchemaValidationTest, ValidateAgainstDefaultSchemaFailsForIncompleteDB)
{
    ScopedFile _(kDatabaseFilePath);

    auto serialized = CreateDatabaseContents().SerializeKvsData();
    ASSERT_TRUE(serialized);

    FileHelper::WriteToFile(kDatabaseFilePath, serialized.Value());

    auto validated = ValidateAgainstDefaultSchema(managed_);
    ASSERT_FALSE(validated);
    EXPECT_TRUE(ErrorIs(validated.Error(), PerErrc::kValidationFailed));
}

TEST_F(KvsSchemaValidationTest, ValidateAgainstDefaultSchemaFailsForMalforedDB)
{
    ScopedFile _(kDatabaseFilePath);
    FileHelper::WriteToFile(kDatabaseFilePath, "<This is not a json file>");

    auto validated = ValidateAgainstDefaultSchema(managed_);
    ASSERT_FALSE(validated);
    EXPECT_TRUE(ErrorIs(validated.Error(), PerErrc::kIntegrityCorrupted));
}

TEST_F(KvsSchemaValidationTest, ValidateAgainstDefaultSchemaFailsForCorruptedDB)
{
    ScopedFile _(kDatabaseFilePath);

    auto result = OpenKeyValueStorage(kDatabaseSpecifier);
    ASSERT_TRUE(result);
    auto db = std::move(result).Value();

    auto serialized = CreateDatabaseContents().SerializeKvsData();
    ASSERT_TRUE(serialized);

    db->SetValue("activities", serialized.Value());
    db->SyncToStorage();

    FileHelper::CorruptFile(kDatabaseFilePath);

    auto validated = ValidateAgainstDefaultSchema(managed_);
    ASSERT_FALSE(validated);
    EXPECT_TRUE(ErrorIs(validated.Error(), PerErrc::kIntegrityCorrupted)
        || ErrorIs(validated.Error(), PerErrc::kValidationFailed));
}

}  // namespace per
}  // namespace ara
