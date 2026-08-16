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

#include "ara/per/file_storage.h"
#include "ara/per/test_helpers/manifest_data.h"
#include "ara/per/test_helpers/test_manifests.h"

#include "ara/per/test/file/file_helper.h"
#include "ara/per/test/per_base_test.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <fstream>
#include <string>

using ara::core::Result;
using ara::core::String;
using ara::core::StringView;
using ::testing::Eq;

namespace
{
constexpr auto kFolderName = "folder";
ara::core::String kFolderName_Absolute = ara::per::FileHelper::MakePathAbsolute(kFolderName);
constexpr auto kFileName = "file";
constexpr auto kNonExistingPortName = "non_existing_port";
constexpr auto kReadOnlyPortPath = "readonly";
constexpr auto kReadOnlyFolderName = "readonly_folder";

}  // namespace

namespace ara
{
namespace per
{

/// @brief Generic test cases for the file proxy implementation
class FileStorageGenericTest : public test::PerBaseTest
{

protected:
    void SetUp() override
    {
        manifestRecords_ = {ManifestData(ara::core::InstanceSpecifier("ara/port/generic_simple0"),
                                false,
                                kFileName,
                                kFolderName,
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
            ManifestData(ara::core::InstanceSpecifier("ara/port/generic_simple1"),
                false,
                kFileName,
                kFolderName_Absolute,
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
            ManifestData(ara::core::InstanceSpecifier("ara/port/generic_readonly"),
                true,
                kReadOnlyPortPath,
                kReadOnlyFolderName,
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
                "")};

        manifest_.AccessInstance().AddData(manifestRecords_);
    }

    DefaultTestManifest manifest_;
    ara::core::Vector<ManifestData> manifestRecords_;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
};

TEST_F(FileStorageGenericTest, CreateFactorySucceedsWithExistingFolderRelativePath)
{
    ScopedFolder folder(manifestRecords_[0].uri_);
    EXPECT_TRUE(FileHelper::PathExists(manifestRecords_[0].uri_));

    auto storage = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(storage);
}

TEST_F(FileStorageGenericTest, CreateFactorySucceedsWithExistingFolderAbsolutePath)
{
    ScopedFolder folder(manifestRecords_[1].uri_);
    EXPECT_TRUE(FileHelper::PathExists(manifestRecords_[1].uri_));

    auto storage = OpenFileStorage(manifestRecords_[1].specifier_);
    ASSERT_TRUE(storage);
}

TEST_F(FileStorageGenericTest, CreateFactoryFailsWithNonExistingFolderRelativePath)
{
    EXPECT_FALSE(FileHelper::PathExists(kFolderName));

    auto storage = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_FALSE(storage);
    EXPECT_THAT(storage.Error(), Eq(PerErrc::kStorageNotFound));
}

TEST_F(FileStorageGenericTest, CreateFactoryFailsWithNonExistingFolderAbsolutePath)
{
    EXPECT_FALSE(FileHelper::PathExists(manifestRecords_[1].uri_));

    auto storage = OpenFileStorage(manifestRecords_[1].specifier_);
    ASSERT_FALSE(storage);
    EXPECT_THAT(storage.Error(), Eq(PerErrc::kStorageNotFound));
}

TEST_F(FileStorageGenericTest, OpenFileReadOnlySucceedsWithFolderAndExistingFile)
{
    const auto kFileInFolderPath = ara::core::String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto storage = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(storage);

    auto accessor = std::move(storage).Value()->OpenFileReadOnly(kFileName);
    ASSERT_TRUE(accessor);
}

TEST_F(FileStorageGenericTest, OpenFileReadOnlyFailsWithNonExistingFile)
{
    const auto kFileInFolderPath = ara::core::String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));
    EXPECT_FALSE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();
    auto fileExistsResult = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_FALSE(fileExistsResult.Value());

    auto accessor = storage->OpenFileReadOnly(kFileName);
    ASSERT_FALSE(accessor);
    EXPECT_THAT(accessor.Error(), Eq(PerErrc::kStorageNotFound));
}

TEST_F(FileStorageGenericTest, OpenFileReadWriteSucceedsWithFolderAndExistingFile)
{
    String const kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto storage = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(storage);

    auto accessor = std::move(storage).Value()->OpenFileReadWrite(kFileName);
    ASSERT_TRUE(accessor);
}

TEST_F(FileStorageGenericTest, OpenFileReadWriteSucceedsWithNonExistingFileInFolder)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));
    EXPECT_FALSE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();
    auto fileExistsResult = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_FALSE(fileExistsResult.Value());

    auto accessor = storage->OpenFileReadWrite(kFileName);
    ASSERT_TRUE(accessor);
}

TEST_F(FileStorageGenericTest, OpenFileWriteOnlySucceedsWithFolderAndExistingFile)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto storage = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(storage);

    auto accessor = std::move(storage).Value()->OpenFileWriteOnly(kFileName);
    ASSERT_TRUE(accessor);
}

TEST_F(FileStorageGenericTest, OpenFileWriteOnlySucceedsWithNonExistingFileInFolder)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));
    EXPECT_FALSE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();
    auto fileExistsResult = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_FALSE(fileExistsResult.Value());

    auto accessor = storage->OpenFileWriteOnly(kFileName);
    ASSERT_TRUE(accessor);
}

TEST_F(FileStorageGenericTest, OpenFileReadOnlyFailsIfNameWasAlreadyUsed)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();

    auto first_accessor = storage->OpenFileReadOnly(kFileName);
    ASSERT_TRUE(first_accessor);

    auto second_accessor = storage->OpenFileReadOnly(kFileName);
    ASSERT_FALSE(second_accessor);
    EXPECT_THAT(second_accessor.Error(), Eq(PerErrc::kResourceBusy));
}

TEST_F(FileStorageGenericTest, OpenFileReadWriteFailsIfNameWasAlreadyUsed)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();

    auto first_accessor = storage->OpenFileReadWrite(kFileName);
    ASSERT_TRUE(first_accessor);

    auto second_accessor = storage->OpenFileReadWrite(kFileName);
    ASSERT_FALSE(second_accessor);
    EXPECT_THAT(second_accessor.Error(), Eq(PerErrc::kResourceBusy));
}

TEST_F(FileStorageGenericTest, OpenFileWriteOnlyFailsIfNameWasAlreadyUsed)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();

    auto first_accessor = storage->OpenFileWriteOnly(kFileName);
    ASSERT_TRUE(first_accessor);

    auto second_accessor = storage->OpenFileWriteOnly(kFileName);
    ASSERT_FALSE(second_accessor);
    EXPECT_THAT(second_accessor.Error(), Eq(PerErrc::kResourceBusy));
}

TEST_F(FileStorageGenericTest, OpenFileWriteOnlyFailsIfReadAccessorCreatedWithSameName)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();

    auto first_accessor = storage->OpenFileReadOnly(kFileName);
    ASSERT_TRUE(first_accessor);

    auto second_accessor = storage->OpenFileWriteOnly(kFileName);
    ASSERT_FALSE(second_accessor);
    EXPECT_THAT(second_accessor.Error(), Eq(PerErrc::kResourceBusy));
}

TEST_F(FileStorageGenericTest, OpenFileWriteOnlyFailsIfReadWriteAccessorCreatedWithSameName)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();

    auto first_accessor = storage->OpenFileReadWrite(kFileName);
    ASSERT_TRUE(first_accessor);

    auto second_accessor = storage->OpenFileWriteOnly(kFileName);
    ASSERT_FALSE(second_accessor);
    EXPECT_THAT(second_accessor.Error(), Eq(PerErrc::kResourceBusy));
}

TEST_F(FileStorageGenericTest, OpenFileReadOnlyFailsIfWriteAccessorCreatedWithSameName)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();

    auto first_accessor = storage->OpenFileWriteOnly(kFileName);
    ASSERT_TRUE(first_accessor);

    auto second_accessor = storage->OpenFileReadOnly(kFileName);
    ASSERT_FALSE(second_accessor);
    EXPECT_THAT(second_accessor.Error(), Eq(PerErrc::kResourceBusy));
}

TEST_F(FileStorageGenericTest, OpenFileReadOnlyFailsIfReadWriteAccessorCreatedWithSameName)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();

    auto first_accessor = storage->OpenFileReadWrite(kFileName);
    ASSERT_TRUE(first_accessor);

    auto second_accessor = storage->OpenFileReadOnly(kFileName);
    ASSERT_FALSE(second_accessor);
    EXPECT_THAT(second_accessor.Error(), Eq(PerErrc::kResourceBusy));
}

TEST_F(FileStorageGenericTest, OpenFileReadWriteFailsIfReadAccessorCreatedWithSameName)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();

    auto first_accessor = storage->OpenFileReadOnly(kFileName);
    ASSERT_TRUE(first_accessor);

    auto second_accessor = storage->OpenFileReadWrite(kFileName);
    ASSERT_FALSE(second_accessor);
    EXPECT_THAT(second_accessor.Error(), Eq(PerErrc::kResourceBusy));
}

TEST_F(FileStorageGenericTest, OpenFileReadWriteFailsIfWriteAccessorCreatedWithSameName)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();

    auto first_accessor = storage->OpenFileWriteOnly(kFileName);
    ASSERT_TRUE(first_accessor);

    auto second_accessor = storage->OpenFileReadWrite(kFileName);
    ASSERT_FALSE(second_accessor);
    EXPECT_THAT(second_accessor.Error(), Eq(PerErrc::kResourceBusy));
}

TEST_F(FileStorageGenericTest, DeleteFileFailsWithNonExistingFile)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);

    auto storage = std::move(result).Value();

    auto fileExistsResult = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_FALSE(fileExistsResult.Value());
    EXPECT_FALSE(FileHelper::PathExists(kFileInFolderPath));

    auto deleteResult = storage->DeleteFile(kFileInFolderPath);
    ASSERT_FALSE(deleteResult);
    EXPECT_EQ(deleteResult.Error(), PerErrc::kFileNotFound);
}

TEST_F(FileStorageGenericTest, DeleteFileSucceedsWithExistingFile)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);
    auto storage = std::move(result).Value();

    auto fileExistsResult = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    EXPECT_TRUE(storage->DeleteFile(kFileName));
    ASSERT_TRUE(fileExistsResult);
    fileExistsResult = storage->FileExists(kFileName);
    EXPECT_FALSE(fileExistsResult.Value());
    EXPECT_FALSE(FileHelper::PathExists(kFileInFolderPath));
}

TEST_F(FileStorageGenericTest, DeleteFileFailsWithFileInUseByReadAccessor)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);
    auto storage = std::move(result).Value();

    auto fileExistsResult = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto accessor = storage->OpenFileReadOnly(kFileName);
    ASSERT_TRUE(accessor);

    auto deleted = storage->DeleteFile(kFileName);
    ASSERT_FALSE(deleted);
    EXPECT_THAT(deleted.Error(), Eq(PerErrc::kResourceBusy));

    fileExistsResult = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));
}

TEST_F(FileStorageGenericTest, DeleteFileFailsWithFileInUseByReadWriteAccessor)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);
    auto storage = std::move(result).Value();

    auto fileExistsResult = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto accessor = storage->OpenFileReadWrite(kFileName);
    ASSERT_TRUE(accessor);

    auto deleted = storage->DeleteFile(kFileName);
    ASSERT_FALSE(deleted);
    EXPECT_THAT(deleted.Error(), Eq(PerErrc::kResourceBusy));

    fileExistsResult = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));
}

TEST_F(FileStorageGenericTest, DeleteFileFailsWithFileInUseByWriteAccessor)
{
    const auto kFileInFolderPath = String(kFolderName) + "/" + kFileName;

    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto result = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(result);
    auto storage = std::move(result).Value();

    auto fileExistsResult = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto accessor = storage->OpenFileWriteOnly(kFileName);
    ASSERT_TRUE(accessor);

    auto deleted = storage->DeleteFile(kFileName);
    ASSERT_FALSE(deleted);
    EXPECT_THAT(deleted.Error(), Eq(PerErrc::kResourceBusy));

    fileExistsResult = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));
}

TEST_F(FileStorageGenericTest, OpenFileReadOnlySucceedsWithConfiguredReadOnlyPort)
{
    const auto kFileInFolderPath = String(kReadOnlyFolderName) + "/" + kReadOnlyPortPath;

    ScopedFolder folder(kReadOnlyFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kReadOnlyFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto storage = OpenFileStorage(manifestRecords_[2].specifier_);
    ASSERT_TRUE(storage);

    auto accessor = std::move(storage).Value()->OpenFileReadOnly(kReadOnlyPortPath);
    ASSERT_TRUE(accessor);
}

TEST_F(FileStorageGenericTest, OpenFileWriteOnlyFailsWithConfiguredReadOnlyPort)
{
    const auto kFileInFolderPath = String(kReadOnlyFolderName) + "/" + kReadOnlyPortPath;

    ScopedFolder folder(kReadOnlyFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kReadOnlyFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto storage = OpenFileStorage(manifestRecords_[2].specifier_);
    ASSERT_TRUE(storage);

    auto accessor = std::move(storage).Value()->OpenFileWriteOnly(kReadOnlyPortPath);
    ASSERT_FALSE(accessor);
}

TEST_F(FileStorageGenericTest, OpenFileReadWriteFailsWithConfiguredReadOnlyPort)
{
    const auto kFileInFolderPath = String(kReadOnlyFolderName) + "/" + kReadOnlyPortPath;

    ScopedFolder folder(kReadOnlyFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kReadOnlyFolderName));

    ScopedFile file(kFileInFolderPath);
    EXPECT_TRUE(FileHelper::PathExists(kFileInFolderPath));

    auto storage = OpenFileStorage(manifestRecords_[2].specifier_);
    ASSERT_TRUE(storage);

    auto accessor = std::move(storage).Value()->OpenFileReadWrite(kReadOnlyPortPath);
    ASSERT_FALSE(accessor);
}

TEST_F(FileStorageGenericTest, FileStorageFactoriesWithSameNameAreShared)
{
    ScopedFolder folder(kFolderName);
    EXPECT_TRUE(FileHelper::PathExists(kFolderName));

    auto firstResult = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(firstResult);

    auto secondResult = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(secondResult);

    auto firstFactory = std::move(firstResult).Value();
    auto secondFactory = std::move(secondResult).Value();

    auto fileExistsResult = firstFactory->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_FALSE(fileExistsResult.Value());

    fileExistsResult = secondFactory->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_FALSE(fileExistsResult.Value());

    {
        auto file = firstFactory->OpenFileWriteOnly(kFileName);
        ASSERT_TRUE(file);
    }

    fileExistsResult = firstFactory->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());

    fileExistsResult = secondFactory->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());

    EXPECT_TRUE(secondFactory->DeleteFile(kFileName));

    fileExistsResult = firstFactory->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_FALSE(fileExistsResult.Value());

    fileExistsResult = secondFactory->FileExists(kFileName);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_FALSE(fileExistsResult.Value());
}

}  // namespace per
}  // namespace ara
