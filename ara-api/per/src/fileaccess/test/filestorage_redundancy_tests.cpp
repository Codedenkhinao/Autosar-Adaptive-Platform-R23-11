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

#include <fstream>
#include <string>

#include "ara/per/test/per_base_test.h"

#include "ara/core/string.h"
#include "ara/per/file_storage.h"
#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/test_helpers/test_manifests.h"

#include "fileaccess/checksum_calculator.h"
#include "fileaccess/file_stream.h"
#include "ara/per/test/file/file_helper.h"

using ara::core::Result;
using ara::core::String;
using ara::core::StringView;
using ara::core::Vector;

namespace
{

constexpr auto kSimpleStorageName = "simple_folder";
constexpr auto kCRCStorageName = "crc_folder";

constexpr auto kFileName = "file";

String buildPath(StringView folder, StringView file)
{
    String fullPath(folder);
    fullPath += "/";
    fullPath += file;

    return fullPath;
}

}  // namespace

namespace ara
{
namespace per
{

/// @brief Simple test cases for the file proxy implementation
struct FileStorageRedundancyTest : test::PerBaseTest
{
protected:
    void SetUp() override
    {
        manifestRecords_ = {ManifestData(ara::core::InstanceSpecifier("ara/port/redundancytests_simple"),
                                false,
                                kFileName,
                                kSimpleStorageName,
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
            ManifestData(ara::core::InstanceSpecifier("ara/port/redundancytests_use_crc"),
                false,
                kFileName,
                kCRCStorageName,
                128,
                8192,
                1,
                "",
                testFileInitData,
                false,
                true,
                0,
                0,
                "",
                "",
                "",
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/redundancytests_use_crc2"),
                false,
                "test_file",
                "test_folder",
                128,
                8192,
                1,
                "",
                testFileInitData,
                false,
                true,
                0,
                0,
                "",
                "",
                "",
                "")};

        manifest_.AccessInstance().AddData(manifestRecords_);
    }

    void TearDown() override
    { }

    DefaultTestManifest manifest_;
    ara::core::Vector<ManifestData> manifestRecords_;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
};

TEST_F(FileStorageRedundancyTest, SimpleFileDoesNotCreateAnyAdditionalFiles)
{
    ScopedFolder folder_(manifestRecords_[0].uri_);

    auto storageResult = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(storageResult);
    EXPECT_FALSE(ManifestHelper::UseCRCForPort(manifestRecords_[0].specifier_));

    auto storage = std::move(storageResult).Value();

    const auto filePath = buildPath(manifestRecords_[0].uri_, manifestRecords_[0].name_);
    const auto crcFilePath = utils::getCRCFileName(filePath);

    // Ensure file does not exist
    ASSERT_FALSE(FileHelper::PathExists(filePath));
    // Ensure CRC file does not exist
    ASSERT_FALSE(FileHelper::PathExists(crcFilePath));

    {
        auto accessor = storage->OpenFileReadWrite(manifestRecords_[0].name_);
        ASSERT_TRUE(accessor);
    }

    // Ensure file exists
    ASSERT_TRUE(FileHelper::PathExists(filePath));
    // Ensure CRC file does not exist
    ASSERT_FALSE(FileHelper::PathExists(crcFilePath));
}

TEST_F(FileStorageRedundancyTest, NewCRCProtectedFileCreatesCRCFile)
{
    ScopedFolder folder_(manifestRecords_[1].uri_);

    auto storageResult = OpenFileStorage(manifestRecords_[1].specifier_);
    ASSERT_TRUE(storageResult);
    ASSERT_TRUE(ManifestHelper::UseCRCForPort(manifestRecords_[1].specifier_));

    auto storage = std::move(storageResult).Value();

    const auto filePath = buildPath(manifestRecords_[1].uri_, manifestRecords_[1].name_);
    const auto crcFilePath = utils::getCRCFileName(filePath);

    // Ensure file does not exist
    ASSERT_FALSE(FileHelper::PathExists(filePath));
    // Ensure CRC file does not exist
    ASSERT_FALSE(FileHelper::PathExists(crcFilePath));

    // Create and destroy file
    {
        auto file = storage->OpenFileReadWrite(manifestRecords_[1].name_);
        ASSERT_TRUE(file);
    }

    // Ensure file exists
    ASSERT_TRUE(FileHelper::PathExists(filePath));
    // Ensure CRC file exists
    ASSERT_TRUE(FileHelper::PathExists(crcFilePath));
}

TEST_F(FileStorageRedundancyTest, CRCIsUpdatedOnFSync)
{
    ScopedFolder folder_(manifestRecords_[1].uri_);
    auto filePath = buildPath(manifestRecords_[1].uri_, manifestRecords_[1].name_);

    auto storageResult = OpenFileStorage(manifestRecords_[1].specifier_);
    ASSERT_TRUE(storageResult);
    ASSERT_TRUE(ManifestHelper::UseCRCForPort(manifestRecords_[1].specifier_));

    auto storage = std::move(storageResult).Value();

    auto filenamesBeforeCreatingFile = storage->GetAllFileNames().ValueOr(Vector<String>());
    EXPECT_TRUE(filenamesBeforeCreatingFile.empty());

    auto fileResult = storage->OpenFileReadWrite(manifestRecords_[1].name_);
    ASSERT_TRUE(fileResult);

    auto file = std::move(fileResult).Value();
    *file << "Let's write some data";
    file->SyncToFile();

    auto crc1
        = utils::LoadCRCForFile(utils::getCRCFileName(buildPath(manifestRecords_[1].uri_, manifestRecords_[1].name_)));
    ASSERT_TRUE(crc1);

    *file << "Let's write another portion of data";
    file->SyncToFile();

    auto crc2
        = utils::LoadCRCForFile(utils::getCRCFileName(buildPath(manifestRecords_[1].uri_, manifestRecords_[1].name_)));
    ASSERT_TRUE(crc2);

    EXPECT_NE(crc1.Value(), crc2.Value());
    FileHelper::DeleteFile(filePath);
    FileHelper::DeleteFile(utils::getCRCFileName(filePath));
    FileHelper::DeleteFolder(manifestRecords_[1].uri_);
}

TEST_F(FileStorageRedundancyTest, CRCIsNotCheckedForTruncateMode)
{
    ScopedFolder folder_(manifestRecords_[1].uri_);

    auto storageResult = OpenFileStorage(manifestRecords_[1].specifier_);
    ASSERT_TRUE(storageResult);
    ASSERT_TRUE(ManifestHelper::UseCRCForPort(manifestRecords_[1].specifier_));

    auto storage = std::move(storageResult).Value();

    // Ensure there is no CRC file
    auto filePath = buildPath(manifestRecords_[1].uri_, manifestRecords_[1].name_);
    ASSERT_FALSE(FileHelper::PathExists(utils::getCRCFileName(filePath)));

    auto fileResult = storage->OpenFileReadWrite(manifestRecords_[1].name_, OpenMode::kTruncate);
    ASSERT_TRUE(fileResult);
    FileHelper::DeleteFile(filePath);
    FileHelper::DeleteFile(utils::getCRCFileName(filePath));
    FileHelper::DeleteFolder(manifestRecords_[1].uri_);
}

// Add this test back in when the OpenFileReadOnly without CRC file fails with empty file .
TEST_F(FileStorageRedundancyTest, OpenReadOnlyCRCProtectFileFailsWithoutCRCFile)
{
    const auto filePath = buildPath(manifestRecords_[1].uri_, manifestRecords_[1].name_);

    ScopedFolder folder_(manifestRecords_[1].uri_);
    ScopedFile file_(filePath);

    auto storageResult = OpenFileStorage(manifestRecords_[1].specifier_);
    ASSERT_TRUE(storageResult);
    ASSERT_TRUE(ManifestHelper::UseCRCForPort(manifestRecords_[1].specifier_));

    // Ensure file exists
    ASSERT_TRUE(FileHelper::PathExists(filePath));
    // Ensure CRC file does not exist
    ASSERT_FALSE(FileHelper::PathExists(utils::getCRCFileName(filePath)));

    auto storage = std::move(storageResult).Value();
    auto file = storage->OpenFileReadOnly(manifestRecords_[1].name_);
    ASSERT_FALSE(file);
    FileHelper::DeleteFile(filePath);
    FileHelper::DeleteFile(utils::getCRCFileName(filePath));
    FileHelper::DeleteFolder(manifestRecords_[1].uri_);
}

TEST_F(FileStorageRedundancyTest, OpenReadOnlyCRCProtectFileFailsWithWrongCRC)
{
    auto record = manifestRecords_[1];
    const auto filePath = buildPath(record.uri_, record.name_);
    const auto crcFilePath = utils::getCRCFileName(filePath);

    ScopedFolder folder_(record.uri_);

    auto storageResult = OpenFileStorage(record.specifier_);
    ASSERT_TRUE(storageResult);
    ASSERT_TRUE(ManifestHelper::UseCRCForPort(record.specifier_));

    auto storage = std::move(storageResult).Value();

    // Create file and force CRC file creation
    {
        auto fileResult = storage->OpenFileReadWrite(record.name_);
        ASSERT_TRUE(fileResult);
    }

    // Ensure file exists
    ASSERT_TRUE(FileHelper::PathExists(filePath));
    // Ensure CRC file exists
    ASSERT_TRUE(FileHelper::PathExists(crcFilePath));

    // Corrupt CRC file
    auto crc = utils::LoadCRCForFile(utils::getCRCFileName(filePath));
    ASSERT_TRUE(crc);
    auto saved = utils::StoreCRCForFile(filePath, ~crc.Value());
    ASSERT_TRUE(saved);
    {
        auto file = storage->OpenFileReadOnly(record.name_);
        ASSERT_FALSE(file);
    }
    FileHelper::DeleteFile(filePath);
    FileHelper::DeleteFile(utils::getCRCFileName(filePath));
    FileHelper::DeleteFolder(record.uri_);
}

TEST_F(FileStorageRedundancyTest, CRCFilesAreIgnoredByFileExistsMethod)
{
    auto record = manifestRecords_[1];
    const auto filePath = buildPath(record.uri_, record.name_);

    ScopedFolder folder_(record.uri_);

    auto storageResult = OpenFileStorage(record.specifier_);
    ASSERT_TRUE(storageResult);
    ASSERT_TRUE(ManifestHelper::UseCRCForPort(record.specifier_));

    auto storage = std::move(storageResult).Value();

    // Create file and force CRC file creation
    {
        auto fileResult = storage->OpenFileReadWrite(record.name_);
        ASSERT_TRUE(fileResult);
    }

    // Ensure file exists
    ASSERT_TRUE(FileHelper::PathExists(filePath));
    // Ensure CRC file exists
    ASSERT_TRUE(FileHelper::PathExists(utils::getCRCFileName(filePath)));

    auto fileExists = storage->FileExists(record.name_);
    ASSERT_TRUE(fileExists);
    EXPECT_TRUE(fileExists.Value());

    auto crcFileExists = storage->FileExists(utils::getCRCFileName(record.name_));
    ASSERT_TRUE(crcFileExists);
    EXPECT_FALSE(crcFileExists.Value());
    FileHelper::DeleteFile(filePath);
    FileHelper::DeleteFile(utils::getCRCFileName(filePath));
    FileHelper::DeleteFolder(record.uri_);
}

TEST_F(FileStorageRedundancyTest, CRCFilesAreIgnoredByGetAllFilenamesMethod)
{
    ScopedFolder folder_(manifestRecords_[1].uri_);

    auto storageResult = OpenFileStorage(manifestRecords_[1].specifier_);
    ASSERT_TRUE(storageResult);
    ASSERT_TRUE(ManifestHelper::UseCRCForPort(manifestRecords_[1].specifier_));

    auto storage = std::move(storageResult).Value();

    // Create file and force CRC file creation
    {
        auto fileResult = storage->OpenFileReadWrite(manifestRecords_[1].name_);
        ASSERT_TRUE(fileResult);
    }

    const auto filePath = buildPath(manifestRecords_[1].uri_, manifestRecords_[1].name_);

    // Ensure file exists
    ASSERT_TRUE(FileHelper::PathExists(filePath));
    // Ensure CRC file exists
    ASSERT_TRUE(FileHelper::PathExists(utils::getCRCFileName(filePath)));

    auto allFileNames = storage->GetAllFileNames();
    ASSERT_TRUE(allFileNames);
    EXPECT_EQ(allFileNames.Value().size(), 1u);

    for (auto name : allFileNames.Value()) {
        EXPECT_FALSE(utils::isCRCFileName(name));
    }
}

TEST_F(FileStorageRedundancyTest, DeleteFileRemovesServiceFilesAsWell)
{
    ScopedFolder folder_(manifestRecords_[1].uri_);

    auto storageResult = OpenFileStorage(manifestRecords_[1].specifier_);
    ASSERT_TRUE(storageResult);
    ASSERT_TRUE(ManifestHelper::UseCRCForPort(manifestRecords_[1].specifier_));

    auto storage = std::move(storageResult).Value();

    // Create file and force CRC file creation
    {
        auto fileResult = storage->OpenFileReadWrite(manifestRecords_[1].name_);
        ASSERT_TRUE(fileResult);
    }

    const auto filePath = buildPath(manifestRecords_[1].uri_, manifestRecords_[1].name_);
    const auto crcFilePath = utils::getCRCFileName(filePath);

    // Ensure file exists
    ASSERT_TRUE(FileHelper::PathExists(filePath));
    // Ensure CRC file exists
    ASSERT_TRUE(FileHelper::PathExists(crcFilePath));

    // Now remove file
    auto removed = storage->DeleteFile(manifestRecords_[1].name_);
    ASSERT_TRUE(removed);

    // Ensure file does not exist
    ASSERT_FALSE(FileHelper::PathExists(filePath));
    // Ensure file does not exist
    ASSERT_FALSE(FileHelper::PathExists(crcFilePath));
}

}  // namespace per
}  // namespace ara
