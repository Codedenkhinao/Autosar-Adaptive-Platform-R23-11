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

#include "ara/core/string.h"
#include "ara/per/manifestaccess/manifest_helper.h"

#include "ara/per/file_storage.h"
#include "ara/per/test_helpers/manifest_data.h"
#include "ara/per/test_helpers/test_manifests.h"

#include "ara/per/test/file/file_helper.h"
#include "ara/per/test/per_base_test.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include "fileaccess/checksum_calculator.h"
#include "fileaccess/file_stream.h"
#include "redundancy/file_redundancy.h"

#include <fstream>
#include <string>
#include <boost/filesystem.hpp>

using ara::core::Result;
using ara::core::String;
using ara::core::StringView;
using ::testing::Eq;

namespace fs = boost::filesystem;

namespace
{
constexpr auto kSimpleStorageName = "simple_folder";
constexpr auto kSimpleStoragePath = "./simple_folder";
constexpr auto kSimpleInitDataStorageName = "simple_folder_initdata";
constexpr auto kSimpleInitDataStoragePath = "./simple_folder_initdata";
ara::core::String kFolderName_Absolute = ara::per::FileHelper::MakePathAbsolute(kSimpleStorageName);
constexpr auto kFileName = "file";
constexpr auto kFileNameInitData = "file_initdata";
constexpr auto kFileNameInitDataWithCrc = "file_initdata_with_crc";
constexpr auto kNonExistingPortName = "non_existing_port";
constexpr auto kReadOnlyPortPath = "readonly";
constexpr auto kReadOnlyFolderName = "readonly_folder";
constexpr auto kRedundantFileSuffix = ".copy";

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

/// @brief Generic test cases for the file proxy implementation
class FileProxyMofNRedundancyTest : public test::PerBaseTest
{

protected:
    void SetUp() override
    {
        /*The purpose of initfolder/initfile is because when OpenFileStorage or
        OpenKeyValueStorage is called for the first time in the cpp test file,
        the init values of FileStorage and Key-Value Storage are written. However,
        when we go to the next test, all the files in the storages are deleted. To
        counter that, we can use FileHelper to recreate the files in storages with
        the same init data that is configured in the Manifest*/
        FileHelper::CreateFolder("initfolder1/");
        FileHelper::WriteToFile("initfolder1/initfile1", testFileInitData[0].initContent);

        FileHelper::CreateFolder(kSimpleInitDataStoragePath);
        FileHelper::CreateFolder(kSimpleStoragePath);
        manifestRecords_ = {ManifestData(ara::core::InstanceSpecifier("ara/port/generic_simple0"),
                                false,
                                kFileName,
                                kSimpleStoragePath,
                                128,
                                8192,
                                1,
                                "",
                                testFileInitNoData,
                                true,
                                false,
                                3,
                                2,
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
                testFileInitNoData,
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
                kSimpleStorageName,
                128,
                8192,
                1,
                "",
                testFileInitNoData,
                false,
                false,
                0,
                0,
                "",
                "",
                "",
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/generic_with_initdata"),
                false,
                kFileNameInitData,
                kSimpleInitDataStoragePath,
                128,
                8192,
                1,
                "",
                testFileInitData,
                true,
                false,
                5,
                3,
                "",
                "",
                "",
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/generic_with_initdata_and_crc"),
                false,
                kFileNameInitDataWithCrc,
                kSimpleInitDataStoragePath,
                128,
                8192,
                1,
                "",
                testFileInitData,
                true,
                true,
                3,
                2,
                "",
                "",
                "",
                "")};

        manifest_.AccessInstance().AddData(manifestRecords_);
    }

    void TearDown() override
    {
        FileHelper::DeleteFile(buildPath(kSimpleStoragePath, kFileName));
        FileHelper::DeleteFolder(kSimpleStoragePath);
        FileHelper::DeleteFile(buildPath(kSimpleInitDataStoragePath, kFileNameInitData));
        FileHelper::DeleteFolder(kSimpleInitDataStoragePath);
        FileHelper::DeleteFolder(kSimpleStorageName);
        FileHelper::DeleteFolder(kFolderName_Absolute);
        FileHelper::DeleteFolder("initfolder1/");
    }

    DefaultTestManifest manifest_;
    ara::core::Vector<ManifestData> manifestRecords_;
    ara::core::Vector<FileInitData> testFileInitNoData = {{"", ""}};
    ara::core::Vector<FileInitData> testFileInitData = {{"This is test init data", kFileNameInitData, 1}};
};

TEST_F(FileProxyMofNRedundancyTest, NoRedundantCopiesPresent)
{
    /*NoRedundantCopiesPresent for storage without init data*/
    {
        auto manifest = manifestRecords_[0];
        {
            auto storageResult = OpenFileStorage(manifest.specifier_);
            ASSERT_TRUE(storageResult);
            EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
            auto storage = std::move(storageResult).Value();
            auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
            ASSERT_TRUE(accessor_res);
            auto accessor = std::move(accessor_res).Value();
            auto write_res = accessor->WriteText("This is a test sentence");
            ASSERT_TRUE(write_res);
            auto sync_res = accessor->SyncToFile();
            ASSERT_TRUE(sync_res);
        }
        /*After SyncToFile is called, the redundant files are created because CreateNCopies is called*/
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, manifest.name_)));
        std::size_t const nValue1 = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
        // Manually delete redundant files
        for (std::size_t i = 0; i < nValue1; i++) {
            auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
            ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
            FileHelper::DeleteFile(buildPath(manifest.uri_, redundantfilename));
        }
        {
            auto storageResult = OpenFileStorage(manifest.specifier_);
            ASSERT_FALSE(storageResult);
        }
    }

    /*NoRedundantCopiesPresent for storage with init data*/
    {
        auto manifest = manifestRecords_[3];
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, manifest.name_)));
        {
            auto storageResult = OpenFileStorage(manifest.specifier_);
            ASSERT_TRUE(storageResult);
            EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
            auto storage = std::move(storageResult).Value();
            auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
            ASSERT_TRUE(accessor_res);
            auto accessor = std::move(accessor_res).Value();
            auto write_res = accessor->WriteText("This is a test sentence");
            ASSERT_TRUE(write_res);
            auto sync_res = accessor->SyncToFile();
            ASSERT_TRUE(sync_res);
        }
        /*After SyncToFile is called, the redundant files are created because CreateNCopies is called*/
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, manifest.name_)));
        std::size_t const nValue2 = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);

        // Manually delete redundant files
        for (std::size_t i = 0; i < nValue2; i++) {
            auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
            ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
            FileHelper::DeleteFile(buildPath(manifest.uri_, redundantfilename));
        }
        {
            auto storageResult = OpenFileStorage(manifest.specifier_);
            ASSERT_FALSE(storageResult);
        }
    }
}

TEST_F(FileProxyMofNRedundancyTest, CreateRedundantCopies)
{
    {
        /*CreateRedundantCopies test for file without init data*/
        auto manifest = manifestRecords_[0];
        ASSERT_FALSE(FileHelper::PathExists(buildPath(manifest.uri_, manifest.name_)));

        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);

        auto storage = std::move(storageResult).Value();

        /*Ensure redundant copy files are not previously created*/
        for (std::size_t i = 0; i < nValue; i++) {
            auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
            ASSERT_FALSE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        }

        {
            auto accessor = storage->OpenFileReadWrite(manifest.name_);
            ASSERT_TRUE(accessor);
        }

        for (std::size_t i = 0; i < nValue; i++) {
            auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
            ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        }
    }
    {
        /*CreateRedundantCopies test for file with init data*/
        auto manifest = manifestRecords_[3];
        ASSERT_FALSE(FileHelper::PathExists(buildPath(manifest.uri_, manifest.name_)));

        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);

        auto storage = std::move(storageResult).Value();

        /*Ensure redundant copy files are not previously created*/
        for (std::size_t i = 0; i < nValue; i++) {
            auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
            ASSERT_FALSE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        }

        {
            auto accessor = storage->OpenFileReadWrite(manifest.name_);
            ASSERT_TRUE(accessor);
        }

        for (std::size_t i = 0; i < nValue; i++) {
            auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
            ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        }
    }
}

TEST_F(FileProxyMofNRedundancyTest, UpdateRedundantCopiesOnFsync)
{
    auto storageResult = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(storageResult);
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifestRecords_[0].specifier_));

    auto storage = std::move(storageResult).Value();

    ASSERT_FALSE(FileHelper::PathExists(buildPath(kSimpleStoragePath, kFileName)));

    auto accessor = storage->OpenFileReadWrite(kFileName);
    ASSERT_TRUE(accessor);
    auto file = std::move(accessor).Value();
    /*Call SyncToFile to create redundant copies*/
    ASSERT_TRUE(file->SyncToFile());

    // get size of first redundant copy
    auto filepath = buildPath(kSimpleStoragePath, "file0.copy");
    auto size = fs::file_size(filepath.c_str());

    *file << "Let's write some data";
    file->SyncToFile();

    // get size of first redundant copy after fsync
    auto size1 = fs::file_size(filepath.c_str());
    EXPECT_NE(size, size1);
}

TEST_F(FileProxyMofNRedundancyTest, RedundantFilesAreIgnoredByFileExistsMethod)
{
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifestRecords_[0].specifier_);

    auto storageResult = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(storageResult);
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifestRecords_[0].specifier_));

    auto storage = std::move(storageResult).Value();
    auto accessor = storage->OpenFileReadWrite(kFileName);
    ASSERT_TRUE(accessor);
    auto file = std::move(accessor).Value();
    ASSERT_TRUE(file->SyncToFile());

    // Ensure file exists
    ASSERT_TRUE(FileHelper::PathExists(buildPath(kSimpleStoragePath, kFileName)));
    // Ensure redundant copies exist
    for (std::size_t i = 0; i < nValue; i++) {
        auto redundantfilename = String(kFileName) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(kSimpleStoragePath, redundantfilename)));
    }

    // Fileexists call to check file is present
    auto fileExists = storage->FileExists(kFileName);
    ASSERT_TRUE(fileExists);
    EXPECT_TRUE(fileExists.Value());

    // Fileexists call ignores the reduntant copies
    for (std::size_t i = 0; i < nValue; i++) {
        auto redundantfilename = String(kFileName) + std::to_string(i) + kRedundantFileSuffix;
        auto redundantFileExists = storage->FileExists(redundantfilename);
        ASSERT_TRUE(redundantFileExists);
        EXPECT_FALSE(redundantFileExists.Value());
    }
}

TEST_F(FileProxyMofNRedundancyTest, RedundantFilesAreIgnoredByGetAllFilenamesMethod)
{
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifestRecords_[0].specifier_);

    auto storageResult = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(storageResult);
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifestRecords_[0].specifier_));

    auto storage = std::move(storageResult).Value();

    auto accessor = storage->OpenFileReadWrite(kFileName);
    ASSERT_TRUE(accessor);
    auto file = std::move(accessor).Value();
    ASSERT_TRUE(file->SyncToFile());

    // Ensure file exists
    ASSERT_TRUE(FileHelper::PathExists(buildPath(kSimpleStoragePath, kFileName)));
    // Ensure redundant copies exist
    for (std::size_t i = 0; i < nValue; i++) {
        auto redundantfilename = String(kFileName) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(kSimpleStoragePath, redundantfilename)));
    }

    auto allFileNames = storage->GetAllFileNames();
    ASSERT_TRUE(allFileNames);
    EXPECT_EQ(allFileNames.Value().size(), 1u);

    for (auto name : allFileNames.Value()) {
        EXPECT_FALSE(utils::isCRCFileName(name));
    }
}

TEST_F(FileProxyMofNRedundancyTest, DeleteFileRemovesRedundantFilesAsWell)
{
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifestRecords_[0].specifier_);

    auto storageResult = OpenFileStorage(manifestRecords_[0].specifier_);
    ASSERT_TRUE(storageResult);
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifestRecords_[0].specifier_));

    auto storage = std::move(storageResult).Value();
    {
        auto accessor = storage->OpenFileReadWrite(kFileName);
        ASSERT_TRUE(accessor);
    }

    // Ensure file exists
    ASSERT_TRUE(FileHelper::PathExists(buildPath(kSimpleStoragePath, kFileName)));
    // Ensure redundant copies exist
    for (std::size_t i = 0; i < nValue; i++) {
        auto redundantfilename = String(kFileName) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(kSimpleStoragePath, redundantfilename)));
    }

    // Now remove file
    auto removed = storage->DeleteFile(kFileName);
    ASSERT_TRUE(removed);

    // Ensure file does not exists
    ASSERT_FALSE(FileHelper::PathExists(buildPath(kSimpleStoragePath, kFileName)));
    // Ensure redundant copies do not exist
    for (std::size_t i = 0; i < nValue; i++) {
        auto redundantfilename = String(kFileName) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_FALSE(FileHelper::PathExists(buildPath(kSimpleStoragePath, redundantfilename)));
    }
}

TEST_F(FileProxyMofNRedundancyTest, MOutOfNSucceedsForMExistingCopies)
{
    auto manifest = manifestRecords_[0];
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
        ASSERT_TRUE(accessor_res);
        auto accessor = std::move(accessor_res).Value();
        auto write_res = accessor->WriteText("This is a test sentence");
        ASSERT_TRUE(write_res);
        auto sync_res = accessor->SyncToFile();
        ASSERT_TRUE(sync_res);
    }
    /*After SyncToFile is called, the redundant files are created because CreateNCopies is called*/
    ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, manifest.name_)));
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifest.specifier_);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    // Manually delete N - M redundant files
    for (std::size_t i = 0; i < (nValue - mValue); i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        FileHelper::DeleteFile(buildPath(manifest.uri_, redundantfilename));
    }
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
    }
}

TEST_F(FileProxyMofNRedundancyTest, MOutOfNFailsForLessThanMExistingCopies)
{
    auto manifest = manifestRecords_[0];
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
        ASSERT_TRUE(accessor_res);
        auto accessor = std::move(accessor_res).Value();
        auto write_res = accessor->WriteText("This is a test sentence");
        ASSERT_TRUE(write_res);
        auto sync_res = accessor->SyncToFile();
        ASSERT_TRUE(sync_res);
    }
    /*After SyncToFile is called, the redundant files are created because CreateNCopies is called*/
    ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, manifest.name_)));
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifest.specifier_);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    // Manually delete N - M + 1 redundant files
    for (std::size_t i = 0; i < (nValue - mValue + 1); i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        FileHelper::DeleteFile(buildPath(manifest.uri_, redundantfilename));
    }
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_FALSE(storageResult);
        ASSERT_EQ(storageResult.Error(), PerErrc::kValidationFailed);
    }
}

TEST_F(FileProxyMofNRedundancyTest, MOutOfNFailsForLessThanMValidCopies)
{
    auto manifest = manifestRecords_[0];
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
        ASSERT_TRUE(accessor_res);
        auto accessor = std::move(accessor_res).Value();
        auto write_res = accessor->WriteText("This is a test sentence");
        ASSERT_TRUE(write_res);
        auto sync_res = accessor->SyncToFile();
        ASSERT_TRUE(sync_res);
    }
    /*After SyncToFile is called, the redundant files are created because CreateNCopies is called*/
    ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, manifest.name_)));
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifest.specifier_);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    // Manually corrupt N - M + 1 redundant files
    for (std::size_t i = 0; i < (nValue - mValue + 1); i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        FileHelper::WriteToFile(buildPath(manifest.uri_, redundantfilename), ("Corrupted Content" + std::to_string(i)));
    }
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_FALSE(storageResult);
        ASSERT_EQ(storageResult.Error(), PerErrc::kValidationFailed);
    }
}

TEST_F(FileProxyMofNRedundancyTest, MOutOfNSucceedsForMValidCopies)
{
    auto manifest = manifestRecords_[0];
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
        ASSERT_TRUE(accessor_res);
        auto accessor = std::move(accessor_res).Value();
        auto write_res = accessor->WriteText("This is a test sentence");
        ASSERT_TRUE(write_res);
        auto sync_res = accessor->SyncToFile();
        ASSERT_TRUE(sync_res);
    }
    /*After SyncToFile is called, the redundant files are created because CreateNCopies is called*/
    ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, manifest.name_)));
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifest.specifier_);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    // Manually corrupt N - M redundant files
    for (std::size_t i = 0; i < (nValue - mValue); i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        FileHelper::WriteToFile(buildPath(manifest.uri_, redundantfilename), ("Corrupted Content" + std::to_string(i)));
    }
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
    }
}

TEST_F(FileProxyMofNRedundancyTest, RecoverFileWithRedundantData)
{
    String customContent = "This is a test sentence";
    auto manifest = manifestRecords_[3];
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
        ASSERT_TRUE(accessor_res);
        auto accessor = std::move(accessor_res).Value();
        auto write_res = accessor->WriteText(customContent);
        ASSERT_TRUE(write_res);
        auto sync_res = accessor->SyncToFile();
        ASSERT_TRUE(sync_res);
    }
    auto storageResult = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
    auto storage = std::move(storageResult).Value();

    // Manually corrupt N - M + 1 redundant files and original file
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifest.specifier_);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    for (std::size_t i = 0; i < (nValue - mValue + 1); i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        FileHelper::WriteToFile(buildPath(manifest.uri_, redundantfilename), ("Corrupted Content" + std::to_string(i)));
    }
    FileHelper::WriteToFile(buildPath(manifest.uri_, manifest.name_), ("Corrupted Content"));

    storage->RecoverFile(manifest.name_);
    auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
    ASSERT_TRUE(accessor_res);
    auto accessor = std::move(accessor_res).Value();
    auto read_res = accessor->ReadText();
    ASSERT_TRUE(read_res);
    ASSERT_EQ(read_res.Value(), customContent);
}

TEST_F(FileProxyMofNRedundancyTest, RecoverFileWithoutInitData)
{
    String customContent = "This is a test sentence";
    auto manifest = manifestRecords_[0];
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
        ASSERT_TRUE(accessor_res);
        auto accessor = std::move(accessor_res).Value();
        auto write_res = accessor->WriteText(customContent);
        ASSERT_TRUE(write_res);
        auto sync_res = accessor->SyncToFile();
        ASSERT_TRUE(sync_res);
    }
    auto storageResult = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
    auto storage = std::move(storageResult).Value();

    // Manually corrupt N - M + 1 redundant files
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifest.specifier_);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    for (std::size_t i = 0; i < (nValue - mValue + 1); i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        FileHelper::WriteToFile(buildPath(manifest.uri_, redundantfilename), ("Corrupted Content" + std::to_string(i)));
    }

    ASSERT_TRUE(storage->RecoverFile(manifest.name_));
    auto accessor_res = storage->OpenFileReadOnly(manifest.name_);
    ASSERT_FALSE(accessor_res);
    ASSERT_EQ(accessor_res.Error(), PerErrc::kStorageNotFound);
}

TEST_F(FileProxyMofNRedundancyTest, RecoverFileWithInitData)
{
    String customContent = "This is a test sentence";
    auto manifest = manifestRecords_[3];
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
        ASSERT_TRUE(accessor_res);
        auto accessor = std::move(accessor_res).Value();
        auto write_res = accessor->WriteText(customContent);
        ASSERT_TRUE(write_res);
        auto sync_res = accessor->SyncToFile();
        ASSERT_TRUE(sync_res);
    }
    auto storageResult = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
    auto storage = std::move(storageResult).Value();

    // Manually corrupt all redundant files and original file
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    for (std::size_t i = 0; i < nValue; i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        FileHelper::WriteToFile(buildPath(manifest.uri_, redundantfilename), ("Corrupted Content" + std::to_string(i)));
    }
    FileHelper::WriteToFile(buildPath(manifest.uri_, manifest.name_), ("Corrupted Content"));

    ASSERT_TRUE(storage->RecoverFile(manifest.name_));
    auto accessor_res = storage->OpenFileReadOnly(manifest.name_);
    ASSERT_TRUE(accessor_res);
    auto accessor = std::move(accessor_res).Value();
    auto read_res = accessor->ReadText();
    ASSERT_TRUE(read_res);
    ASSERT_EQ(read_res.Value(), testFileInitData[0].initContent);
}

TEST_F(FileProxyMofNRedundancyTest, RecoverAllFilesWithRedundantData)
{
    String customContent = "This is a test sentence";
    String customContentForCreatedFile = "This is the custom content of the created file.";
    String created_filename = "created_file";
    auto manifest = manifestRecords_[4];
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
        ASSERT_TRUE(accessor_res);
        auto accessor = std::move(accessor_res).Value();
        auto write_res = accessor->WriteText(customContent);
        ASSERT_TRUE(write_res);
        auto sync_res = accessor->SyncToFile();
        ASSERT_TRUE(sync_res);

        auto created_accessor_res = storage->OpenFileReadWrite(created_filename);
        ASSERT_TRUE(created_accessor_res);
        auto created_accessor = std::move(created_accessor_res).Value();
        auto created_write_res = created_accessor->WriteText(customContentForCreatedFile);
        ASSERT_TRUE(created_write_res);
        auto created_sync_res = created_accessor->SyncToFile();
        ASSERT_TRUE(created_sync_res);
    }
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
    // Manually corrupt N - M + 1 redundant files and original file
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifest.specifier_);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    for (std::size_t i = 0; i < (nValue - mValue + 1); i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        FileHelper::WriteToFile(buildPath(manifest.uri_, redundantfilename), ("Corrupted Content" + std::to_string(i)));

        auto createdredundantfilename = created_filename + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, createdredundantfilename)));
        FileHelper::WriteToFile(
            buildPath(manifest.uri_, createdredundantfilename), ("Created Corrupted Content" + std::to_string(i)));
    }
    FileHelper::WriteToFile(buildPath(manifest.uri_, manifest.name_), ("Corrupted Content"));
    FileHelper::WriteToFile(buildPath(manifest.uri_, created_filename), ("Created Corrupted Content"));

    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_FALSE(storageResult);
    }
    auto result = RecoverAllFiles(manifest.specifier_);
    ASSERT_TRUE(result);

    auto storageResult = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);

    auto storage = std::move(storageResult).Value();
    auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
    ASSERT_TRUE(accessor_res);
    auto accessor = std::move(accessor_res).Value();
    auto read_res = accessor->ReadText();
    ASSERT_TRUE(read_res);
    ASSERT_EQ(read_res.Value(), customContent);

    auto created_accessor_res = storage->OpenFileReadWrite(created_filename);
    ASSERT_TRUE(created_accessor_res);
    auto created_accessor = std::move(created_accessor_res).Value();
    auto created_read_res = created_accessor->ReadText();
    ASSERT_TRUE(created_read_res);
    ASSERT_EQ(created_read_res.Value(), customContentForCreatedFile);
}

TEST_F(FileProxyMofNRedundancyTest, RecoverAllFilesResetFileWithInitAndDeleteNewFile)
{
    String customContent = "This is a test sentence";
    String customContentForCreatedFile = "This is the custom content of the created file.";
    String created_filename = "created_file";
    auto manifest = manifestRecords_[3];
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
        ASSERT_TRUE(accessor_res);
        auto accessor = std::move(accessor_res).Value();
        auto write_res = accessor->WriteText(customContent);
        ASSERT_TRUE(write_res);
        auto sync_res = accessor->SyncToFile();
        ASSERT_TRUE(sync_res);

        auto created_accessor_res = storage->OpenFileReadWrite(created_filename);
        ASSERT_TRUE(created_accessor_res);
        auto created_accessor = std::move(created_accessor_res).Value();
        auto created_write_res = created_accessor->WriteText(customContentForCreatedFile);
        ASSERT_TRUE(created_write_res);
        auto created_sync_res = created_accessor->SyncToFile();
        ASSERT_TRUE(created_sync_res);
    }
    EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
    // Manually corrupt N redundant files and original file
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    for (std::size_t i = 0; i < nValue; i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        FileHelper::WriteToFile(buildPath(manifest.uri_, redundantfilename), ("Corrupted Content" + std::to_string(i)));

        auto createdredundantfilename = created_filename + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, createdredundantfilename)));
        FileHelper::WriteToFile(
            buildPath(manifest.uri_, createdredundantfilename), ("Created Corrupted Content" + std::to_string(i)));
    }
    FileHelper::WriteToFile(buildPath(manifest.uri_, manifest.name_), ("Corrupted Content"));
    FileHelper::WriteToFile(buildPath(manifest.uri_, created_filename), ("Created Corrupted Content"));

    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_FALSE(storageResult);
    }
    auto result = RecoverAllFiles(manifest.specifier_);
    ASSERT_TRUE(result);

    auto storageResult = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);

    auto storage = std::move(storageResult).Value();
    auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
    ASSERT_TRUE(accessor_res);
    auto accessor = std::move(accessor_res).Value();
    auto read_res = accessor->ReadText();
    ASSERT_TRUE(read_res);
    ASSERT_EQ(read_res.Value(), testFileInitData[0].initContent);

    auto created_accessor_res = storage->OpenFileReadOnly(created_filename);
    ASSERT_FALSE(created_accessor_res);
}

TEST_F(FileProxyMofNRedundancyTest, ImplicitRecoveryWithMValidCopies)
{
    auto manifest = manifestRecords_[0];
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        EXPECT_TRUE(ManifestHelper::UseRedundantCopiesForPort(manifest.specifier_));
        auto storage = std::move(storageResult).Value();
        auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
        ASSERT_TRUE(accessor_res);
        auto accessor = std::move(accessor_res).Value();
        auto write_res = accessor->WriteText("This is a test sentence");
        ASSERT_TRUE(write_res);
        auto sync_res = accessor->SyncToFile();
        ASSERT_TRUE(sync_res);
    }
    /*After SyncToFile is called, the redundant files are created because CreateNCopies is called*/
    ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, manifest.name_)));
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifest.specifier_);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    // Manually corrupt N - M redundant files
    for (std::size_t i = 0; i < (nValue - mValue); i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(buildPath(manifest.uri_, redundantfilename)));
        FileHelper::WriteToFile(buildPath(manifest.uri_, redundantfilename), ("Corrupted Content" + std::to_string(i)));
    }
    {
        auto storageResult = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storageResult);
        for (std::size_t i = 0; i < (nValue - mValue); i++) {
            auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
            auto fileContent = FileHelper::ReadFromFile(buildPath(manifest.uri_, redundantfilename));
            // Check if the corrupted redundant files are implicitly recovered by OpenFileStorage with the previously
            // written content
            ASSERT_EQ(fileContent, "Thisisatestsentence");
        }
    }
}

}  // namespace per
}  // namespace ara
