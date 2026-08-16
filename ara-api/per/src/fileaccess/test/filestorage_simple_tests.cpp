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
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/test_helpers/manifest_data.h"
#include "ara/per/test/file/file_helper.h"
#include "update_persistency.h"

#include "ara/core/string.h"
#include "gmock/gmock.h"
#include "ara/per/test/per_base_test.h"

#include <fstream>
#include <string>

using ara::core::String;
using ::testing::Eq;

namespace ara
{
namespace per
{

/// @brief Simple test cases for the file proxy implementation
struct FileStorageSimpleTest : test::PerBaseTest
{
    FileStorageSimpleTest()
        : folder_("folder/")
        , filename_("testfile")
        , readonly_filename_("readonly")
        , readonly_folder_("readonly_folder/")
        , redundancy_filename_("redundancy_file")
        , redundancy_folder_("redundancy_folder/")
    { }

protected:
    void SetUp() override
    {
        FileHelper::CreateFolder(folder_);
        FileHelper::CreateFolder(readonly_folder_);
        FileHelper::CreateFolder(redundancy_folder_);
        FileHelper::CreateFolder("initfolder/");
        FileHelper::WriteToFile(folder_ + filename_, "Hello!");
        FileHelper::WriteToFile(readonly_folder_ + readonly_filename_, "Read only content!");
        FileHelper::WriteToFile(redundancy_folder_ + redundancy_filename_, "Redundancy content!");

        /*The purpose of initfolder/initfile is because when OpenFileStorage or
        OpenKeyValueStorage is called for the first time in the cpp test file,
        the init values of FileStorage and Key-Value Storage are written. However,
        when we go to the next test, all the files in the storages are deleted. To
        counter that, we can use FileHelper to recreate the files in storages with
        the same init data that is configured in the Manifest*/
        FileHelper::WriteToFile("initfolder/initfile", "Initial_content_of_testfile");
        FileHelper::WriteToFile("initfolder/initfile1", "Initial_content_of_testfile1");

        manifestRecords = {ManifestData(ara::core::InstanceSpecifier("ara/port/simple"),
                               false,
                               filename_,
                               folder_,
                               5,
                               80,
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
            ManifestData(ara::core::InstanceSpecifier("ara/port/read_only"),
                true,
                readonly_filename_,
                readonly_folder_,
                5,
                80,
                1,
                "",
                readonlyFileInitData,
                false,
                false,
                0,
                0,
                "",
                "",
                "",
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/redundancy"),
                false,
                redundancy_filename_,
                redundancy_folder_,
                5,
                80,
                1,
                "",
                testRedundantFileInitData,
                true,
                false,
                5,
                3,
                "",
                "",
                "",
                "")};

        manifest_.AccessInstance().AddData(manifestRecords);
    }

    void TearDown() override
    {
        FileHelper::DeleteFile(folder_ + filename_);
        FileHelper::DeleteFile(readonly_folder_ + readonly_filename_);
        FileHelper::DeleteFolder(folder_);
        FileHelper::DeleteFolder("initfolder/");
    }

    String folder_;
    String filename_;
    String readonly_filename_;
    String readonly_folder_;
    String redundancy_filename_;
    String redundancy_folder_;
    DefaultTestManifest manifest_;
    ara::core::Vector<ManifestData> manifestRecords;
    ara::core::Vector<FileInitData> testFileInitData
        = {{"Initial_content_of_testfile", filename_, 1}, {"Initial_content_of_testfile1", "testfile1", 1}};
    ara::core::Vector<FileInitData> readonlyFileInitData = {{"Initial_content_of_readonlyfile", readonly_filename_, 1}};
    ara::core::Vector<FileInitData> testRedundantFileInitData = {{"This is test init data", redundancy_filename_, 1}};
};

TEST_F(FileStorageSimpleTest, OpenFileReadOnly)
{
    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    auto res = std::move(proxy).Value()->OpenFileReadOnly(filename_);
    ASSERT_TRUE(res);

    auto file = std::move(res).Value();

    auto result = file->ReadLine('\n');
    ASSERT_TRUE(result.HasValue());
    String retval = result.Value();

    ASSERT_EQ(retval, "Hello!");
}

TEST_F(FileStorageSimpleTest, OpenFileWriteOnlyExistingFile)
{
    {
        auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
        ASSERT_TRUE(proxy.HasValue());

        auto file = std::move(proxy).Value()->OpenFileWriteOnly(filename_);
        ASSERT_TRUE(file.HasValue());
        (*(std::move(file).Value())) << "Overwriting!";
    }

    String retval = FileHelper::ReadFromFile(folder_ + filename_);
    ASSERT_EQ(retval, "Overwriting!");
}

TEST_F(FileStorageSimpleTest, OpenFileWriteOnlyNewFile)
{
    String const name(filename_ + "_new");

    {
        auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
        ASSERT_TRUE(proxy.HasValue());

        auto file = std::move(proxy).Value()->OpenFileWriteOnly(name);
        ASSERT_TRUE(file.HasValue());

        (*(std::move(file).Value())) << "NewFile!";
    }

    String retval = FileHelper::ReadFromFile(folder_ + name);

    ASSERT_EQ(retval, "NewFile!");
    FileHelper::DeleteFile(folder_ + "/" + name);
}

TEST_F(FileStorageSimpleTest, OpenFileReadWrite)
{
    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    auto res = std::move(proxy).Value()->OpenFileReadWrite(filename_);
    ASSERT_TRUE(res);

    auto file = std::move(res).Value();

    auto result = file->ReadLine('\n');
    ASSERT_TRUE(result.HasValue());
    String retval = result.Value();

    ASSERT_EQ(retval, "Hello!");
}

TEST_F(FileStorageSimpleTest, OpenFileReadWriteGetLineDefaultDelimiter)
{
    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    auto res = std::move(proxy).Value()->OpenFileReadWrite(filename_);
    ASSERT_TRUE(res);

    auto file = std::move(res).Value();
    // Test the default delimiter ('\n)
    auto result = file->ReadLine();
    ASSERT_TRUE(result.HasValue());
    String retval = result.Value();

    ASSERT_EQ(retval, "Hello!");
}

TEST_F(FileStorageSimpleTest, OpenFileReadWriteWithBuffer)
{
    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());
    {
        ara::core::Byte b[1];
        ara::core::Span<ara::core::Byte> buffer = ara::core::MakeSpan(b, 0);
        auto res = std::move(proxy).Value()->OpenFileReadWrite(filename_, OpenMode::kAtTheBeginning, buffer);
        ASSERT_TRUE(res);
    }
    ara::core::Byte b[4];
    ara::core::Span<ara::core::Byte> buffer = ara::core::MakeSpan(b, 4);
    auto res = std::move(proxy).Value()->OpenFileReadWrite(filename_, OpenMode::kAtTheBeginning, buffer);
    ASSERT_TRUE(res);

    auto file = std::move(res).Value();

    String retval = file->ReadLine('\n').Value();

    ASSERT_EQ(retval, "Hello!");
}

TEST_F(FileStorageSimpleTest, ResetAllFiles)
{

    EXPECT_TRUE(FileHelper::PathExists(folder_ + filename_));
    auto retval = FileHelper::ReadFromFile(folder_ + filename_);
    ASSERT_EQ(retval, "Hello!");

    EXPECT_FALSE(FileHelper::PathExists(folder_ + "testfile1"));

    auto proxy = ResetAllFiles(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    EXPECT_TRUE(FileHelper::PathExists(folder_ + filename_));
    EXPECT_TRUE(FileHelper::PathExists(folder_ + "testfile1"));

    retval = FileHelper::ReadFromFile(folder_ + filename_);
    ASSERT_EQ(retval, "Initial_content_of_testfile");

    retval = FileHelper::ReadFromFile(folder_ + "testfile1");
    ASSERT_EQ(retval, "Initial_content_of_testfile1");
}

TEST_F(FileStorageSimpleTest, ResetFile)
{
    auto result = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(result.HasValue());
    auto proxy = std::move(result).Value();

    EXPECT_TRUE(FileHelper::PathExists(folder_ + filename_));
    auto retval = FileHelper::ReadFromFile(folder_ + filename_);
    ASSERT_EQ(retval, "Hello!");

    proxy->ResetFile(filename_);

    EXPECT_TRUE(FileHelper::PathExists(folder_ + filename_));
    EXPECT_FALSE(FileHelper::PathExists(folder_ + "testfile1"));

    retval = FileHelper::ReadFromFile(folder_ + filename_);
    ASSERT_EQ(retval, "Initial_content_of_testfile");
}

TEST_F(FileStorageSimpleTest, Reading)
{
    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    auto handle = std::move(proxy).Value()->OpenFileReadOnly(filename_);
    ASSERT_TRUE(handle);

    auto file = std::move(handle).Value();

    String result = file->ReadText(2).Value();
    ASSERT_EQ(result, "He");

    ASSERT_EQ(file->GetSize(), 6);

    auto getchar = file->GetChar().Value();
    ASSERT_EQ(getchar, 'l');
    ASSERT_EQ(3, file->GetPosition());

    result = file->ReadText(1).Value();
    ASSERT_EQ(result, "l");

    auto peekedchar = file->PeekChar().Value();
    ASSERT_EQ(peekedchar, 'o');

    result = file->ReadText(1).Value();
    ASSERT_EQ(result, "o");

    auto invalidmove = file->MovePosition(Origin::kCurrent, -6);
    ASSERT_EQ(invalidmove.Error(), PerErrc::kInvalidPosition);
    ASSERT_EQ(file->GetPosition(), 5);

    file->MovePosition(Origin::kBeginning, 0);

    auto peekedbyte = file->PeekByte().Value();
    ASSERT_EQ(static_cast<unsigned char>(peekedbyte), 'H');

    auto getbyte = file->GetByte().Value();
    ASSERT_EQ(static_cast<unsigned char>(getbyte), 'H');

    result = file->ReadText().Value();
    ASSERT_EQ(result, "ello!");

    file->SetPosition(0);

    auto binaryresult = file->ReadBinary(2).Value();
    ASSERT_EQ(static_cast<unsigned char>(binaryresult[1]), 'e');

    binaryresult = file->ReadBinary(8).Value();

    ASSERT_EQ(static_cast<unsigned char>(binaryresult[3]), '!');

    ASSERT_TRUE(file->IsEof());
    ASSERT_EQ(file->GetSize(), 6);
    ASSERT_FALSE(file->SetPosition(7));
}

TEST_F(FileStorageSimpleTest, EofForExistingFile)
{
    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    auto handle = std::move(proxy).Value()->OpenFileReadWrite(filename_);
    ASSERT_TRUE(handle);

    auto file = std::move(handle).Value();

    ASSERT_EQ(file->GetPosition(), 0);
    ASSERT_FALSE(file->IsEof());

    file->ReadBinary(6);
    ASSERT_TRUE(file->IsEof());

    // Reset position to zero
    file->SetPosition(0);

    file->ReadLine();
    ASSERT_TRUE(file->IsEof());
    ASSERT_EQ(6, file->GetPosition());

    // Reset position to zero
    file->SetPosition(0);

    file->ReadText(8);
    ASSERT_TRUE(file->IsEof());
    ASSERT_EQ(6, file->GetPosition());

    // Reset position to zero
    file->SetPosition(0);

    file->WriteText("Hello!World!");
    ASSERT_EQ(file->GetPosition(), 12);
    ASSERT_TRUE(file->IsEof());
    ASSERT_FALSE(file->SetPosition(13));
}

TEST_F(FileStorageSimpleTest, EofForEmptyFile)
{
    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    auto handle = std::move(proxy).Value()->OpenFileReadWrite(filename_, OpenMode::kTruncate);
    ASSERT_TRUE(handle);

    auto file = std::move(handle).Value();
    ASSERT_EQ(file->GetSize(), 0);
    ASSERT_EQ(file->GetPosition(), 0);
    ASSERT_TRUE(file->IsEof());
}

TEST_F(FileStorageSimpleTest, Writing)
{
    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    auto handle = std::move(proxy).Value()->OpenFileReadWrite(filename_, OpenMode::kAppend);
    ASSERT_TRUE(handle);

    auto file = std::move(handle).Value();

    file->WriteText(ara::core::StringView("Wo\nrld!"));

    ASSERT_EQ(file->GetSize(), 13);

    file->MovePosition(Origin::kBeginning, 0);
    String result = file->ReadLine().Value();

    ASSERT_EQ(result, "Hello!Wo");

    auto currentpos = file->GetPosition();

    auto invalidpos = file->SetPosition(14);
    ASSERT_EQ(invalidpos.Error(), PerErrc::kInvalidPosition);

    ASSERT_EQ(currentpos, file->GetPosition());

    file->SetPosition(0);

    ara::core::Byte b[2] = {ara::core::Byte('a'), ara::core::Byte('b')};

    ara::core::Span<ara::core::Byte> span(ara::core::MakeSpan(b, static_cast<std::size_t>(2)));
    file->WriteBinary(span);
    file->SetPosition(0);
    ASSERT_EQ(file->GetSize(), 15);
    ASSERT_EQ(file->ReadText().Value(), "Hello!Wo\nrld!ab");

    ASSERT_TRUE(file->IsEof());
    ASSERT_EQ(file->GetSize(), 15);
}

TEST_F(FileStorageSimpleTest, Positioning)
{
    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    auto handle = std::move(proxy).Value()->OpenFileReadOnly(filename_);
    ASSERT_TRUE(handle);

    auto accessor = std::move(handle).Value();

    uint64_t pos = accessor->GetPosition();
    ASSERT_EQ(pos, 0);

    accessor->SetPosition(1);
    pos = accessor->GetPosition();
    ASSERT_EQ(pos, 1);

    pos = (accessor->MovePosition(Origin::kCurrent, 1)).Value();
    ASSERT_EQ(pos, 2);

    pos = (accessor->MovePosition(Origin::kCurrent, -1)).Value();
    ASSERT_EQ(pos, 1);

    pos = (accessor->MovePosition(Origin::kBeginning, 3)).Value();
    ASSERT_EQ(pos, 3);

    pos = (accessor->MovePosition(Origin::kEnd, 0)).Value();
    ASSERT_EQ(pos, 6);
}

TEST_F(FileStorageSimpleTest, RejectInvalidOpenModes)
{
    auto invalidKAtTheBeginningCombination = OpenMode(3);
    auto invalidKTruncateCombination = OpenMode(6);
    auto invalidKAtTheEndCombination = OpenMode(7);

    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    auto resOpenFileReadWrite
        = std::move(proxy).Value()->OpenFileReadWrite(filename_, invalidKAtTheBeginningCombination);
    EXPECT_EQ(resOpenFileReadWrite.Error(), PerErrc::kInvalidOpenMode);
    resOpenFileReadWrite = std::move(proxy).Value()->OpenFileReadWrite(filename_, invalidKTruncateCombination);
    EXPECT_EQ(resOpenFileReadWrite.Error(), PerErrc::kInvalidOpenMode);
    resOpenFileReadWrite = std::move(proxy).Value()->OpenFileReadWrite(filename_, invalidKAtTheEndCombination);
    EXPECT_EQ(resOpenFileReadWrite.Error(), PerErrc::kInvalidOpenMode);

    auto resOpenFileWriteOnly
        = std::move(proxy).Value()->OpenFileWriteOnly(filename_, invalidKAtTheBeginningCombination);
    EXPECT_EQ(resOpenFileWriteOnly.Error(), PerErrc::kInvalidOpenMode);
    resOpenFileWriteOnly = std::move(proxy).Value()->OpenFileWriteOnly(filename_, invalidKTruncateCombination);
    EXPECT_EQ(resOpenFileWriteOnly.Error(), PerErrc::kInvalidOpenMode);
    resOpenFileWriteOnly = std::move(proxy).Value()->OpenFileWriteOnly(filename_, invalidKAtTheEndCombination);
    EXPECT_EQ(resOpenFileWriteOnly.Error(), PerErrc::kInvalidOpenMode);

    auto resOpenFileReadOnly = std::move(proxy).Value()->OpenFileReadOnly(filename_, invalidKAtTheBeginningCombination);
    EXPECT_EQ(resOpenFileReadOnly.Error(), PerErrc::kInvalidOpenMode);
    resOpenFileReadOnly = std::move(proxy).Value()->OpenFileReadOnly(filename_, invalidKTruncateCombination);
    EXPECT_EQ(resOpenFileReadOnly.Error(), PerErrc::kInvalidOpenMode);
    resOpenFileReadOnly = std::move(proxy).Value()->OpenFileReadOnly(filename_, invalidKAtTheEndCombination);
    EXPECT_EQ(resOpenFileReadOnly.Error(), PerErrc::kInvalidOpenMode);
}

TEST_F(FileStorageSimpleTest, MaximumAllowedSize)
{
    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    FileHelper::WriteToFile(
        folder_ + filename_, "Writing dummy content to file to verify maximum storage limit of the file storage!!");

    auto handle = std::move(proxy).Value()->OpenFileReadWrite(filename_, OpenMode::kAppend);
    EXPECT_EQ(handle.Error(), PerErrc::kQuotaExceeded);
}

TEST_F(FileStorageSimpleTest, MinimumSustainedSize)
{
    auto proxy = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(proxy.HasValue());

    FileHelper::WriteToFile(folder_ + filename_, "Hi");

    auto handle = std::move(proxy).Value()->OpenFileReadWrite(filename_, OpenMode::kAppend);
    auto file = std::move(handle).Value();
    ASSERT_EQ(file->GetSize(), 2);

    auto resultSize_ = GetCurrentFileStorageSize(manifestRecords[0].specifier_);
    auto resultSize = std::move(resultSize_).Value();

    EXPECT_EQ(resultSize, 5);

    file->WriteText(ara::core::StringView("World"));
    ASSERT_EQ(file->GetSize(), 7);
}

TEST_F(FileStorageSimpleTest, SetFileSizeSucceedsWithOldPosition)
{
    auto storage = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(storage.HasValue());

    auto handle = std::move(storage).Value()->OpenFileReadWrite(filename_);
    ASSERT_TRUE(handle);

    auto file = std::move(handle).Value();

    EXPECT_EQ(file->GetSize(), 6);
    // Set position below new size, to check, if it stays unchanged
    file->SetPosition(1);
    auto result = file->SetFileSize(3);
    ASSERT_TRUE(result);

    // Check if size and position are handled correctly
    EXPECT_EQ(file->GetSize(), 3);
    EXPECT_EQ(file->GetPosition(), 1);

    // Read from beginning to end
    file->SetPosition(0);
    auto readRes = file->ReadText();
    ASSERT_TRUE(readRes);
    EXPECT_EQ(readRes.Value(), "Hel");
}

TEST_F(FileStorageSimpleTest, SetFileSizeSucceedsWithNewPosition)
{
    auto storage = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(storage.HasValue());

    auto handle = std::move(storage).Value()->OpenFileReadWrite(filename_);
    ASSERT_TRUE(handle);

    auto file = std::move(handle).Value();

    EXPECT_EQ(file->GetSize(), 6);
    // Set position higher than new size, to check if it is changed correctly
    file->SetPosition(4);
    auto result = file->SetFileSize(3);
    ASSERT_TRUE(result);

    // Check if size and position are handled correctly
    EXPECT_EQ(file->GetSize(), 3);
    EXPECT_EQ(file->GetPosition(), 3);

    // Read from beginning to end
    file->SetPosition(0);
    auto readRes = file->ReadText();
    ASSERT_TRUE(readRes);
    EXPECT_EQ(readRes.Value(), "Hel");
}

TEST_F(FileStorageSimpleTest, SetFileSizeSucceedsWithZero)
{
    auto storage = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(storage.HasValue());

    auto handle = std::move(storage).Value()->OpenFileReadWrite(filename_);
    ASSERT_TRUE(handle);

    auto file = std::move(handle).Value();

    EXPECT_EQ(file->GetSize(), 6);
    // Set position higher than new size, to check if it is changed correctly
    file->SetPosition(1);
    auto result = file->SetFileSize(0);
    ASSERT_TRUE(result);

    // Check if size and position are handled correctly
    EXPECT_EQ(file->GetSize(), 0);
    EXPECT_EQ(file->GetPosition(), 0);
}

TEST_F(FileStorageSimpleTest, SetFileSizeFailsWithInvalidSize)
{
    auto storage = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(storage.HasValue());

    auto handle = std::move(storage).Value()->OpenFileReadWrite(filename_);
    ASSERT_TRUE(handle);

    auto file = std::move(handle).Value();
    EXPECT_EQ(file->GetSize(), 6);
    file->SetPosition(1);

    // Exceed current file size by 1
    std::uint64_t currentSize = file->GetSize();
    std::uint64_t exceededSize = currentSize + 1;

    auto result = file->SetFileSize(exceededSize);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.Error(), PerErrc::kInvalidSize);

    // Check, if size and position are unchanged
    EXPECT_EQ(file->GetSize(), 6);
    EXPECT_EQ(file->GetPosition(), 1);
}

TEST_F(FileStorageSimpleTest, GetFileInfoFileCreatedByApplication)
{
    auto storage = OpenFileStorage(manifestRecords[0].specifier_);
    ASSERT_TRUE(storage.HasValue());

    auto handle = std::move(storage).Value();
    ASSERT_TRUE(handle);

    auto accessor_newfile_result = handle->OpenFileReadWrite("newfile");
    ASSERT_TRUE(accessor_newfile_result.HasValue());
    auto accessor_newfile = std::move(accessor_newfile_result).Value();
    accessor_newfile->WriteText(ara::core::StringView("Test data"));
    ASSERT_TRUE(accessor_newfile->SyncToFile());
    auto fileinfo_result = handle->GetFileInfo("newfile");
    ASSERT_TRUE(fileinfo_result);
    auto fileinfo = std::move(fileinfo_result).Value();
    EXPECT_NE(fileinfo.creationTime, 0);
    EXPECT_NE(fileinfo.modificationTime, 0);
    EXPECT_NE(fileinfo.accessTime, 0);
    EXPECT_EQ(fileinfo.fileCreationState, FileCreationState::kCreatedByApplication);
    EXPECT_EQ(fileinfo.fileModificationState, FileModificationState::kModifiedByApplication);
}

TEST_F(FileStorageSimpleTest, GetFileInfoCreatedInInstallation)
{
    auto manifest = manifestRecords[1];
    ResetPersistency();
    FileHelper::CreateFolder(readonly_folder_);
    auto storage = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storage.HasValue());

    auto handle = std::move(storage).Value();
    ASSERT_TRUE(handle);

    handle->GetFileInfo(manifest.name_);
    auto accessor_result = handle->OpenFileReadOnly(manifest.name_);
    ASSERT_TRUE(accessor_result.HasValue());
    auto accessor = std::move(accessor_result).Value();
    ASSERT_TRUE(accessor->ReadLine());
    auto fileinfo_result = handle->GetFileInfo(manifest.name_);
    ASSERT_TRUE(fileinfo_result);
    auto fileinfo = std::move(fileinfo_result).Value();
    EXPECT_NE(fileinfo.creationTime, 0);
    EXPECT_NE(fileinfo.modificationTime, 0);
    EXPECT_NE(fileinfo.accessTime, 0);
    EXPECT_EQ(fileinfo.fileModificationState, FileModificationState::kModifiedDuringUpdate);
    EXPECT_EQ(fileinfo.fileCreationState, FileCreationState::kCreatedDuringInstallion);
}

TEST_F(FileStorageSimpleTest, GetFileInfoUpdateModification)
{
    auto manifest = manifestRecords[0];
    {
        ResetPersistency();
        FileHelper::CreateFolder(folder_);
        auto storage = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(storage.HasValue());

        auto handle = std::move(storage).Value();
        ASSERT_TRUE(handle);
        auto fileinfo_result = handle->GetFileInfo(manifest.name_);
        ASSERT_TRUE(fileinfo_result);
        auto fileinfo = std::move(fileinfo_result).Value();
        EXPECT_NE(fileinfo.creationTime, 0);
        EXPECT_NE(fileinfo.modificationTime, 0);
        EXPECT_EQ(fileinfo.accessTime, 0);
        EXPECT_EQ(fileinfo.fileModificationState, FileModificationState::kModifiedDuringUpdate);
        EXPECT_EQ(fileinfo.fileCreationState, FileCreationState::kCreatedDuringInstallion);
    }

    auto storage = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storage.HasValue());

    auto handle = std::move(storage).Value();
    ASSERT_TRUE(handle);

    auto accessor_result = handle->OpenFileReadWrite(manifest.name_);
    ASSERT_TRUE(accessor_result.HasValue());
    auto accessor = std::move(accessor_result).Value();
    ASSERT_TRUE(accessor->ReadLine());
    ASSERT_TRUE(accessor->WriteText("Hello World!"));
    ASSERT_TRUE(accessor->SyncToFile());
    auto fileinfo_result = handle->GetFileInfo(manifest.name_);
    ASSERT_TRUE(fileinfo_result);
    auto fileinfo = std::move(fileinfo_result).Value();
    EXPECT_NE(fileinfo.creationTime, 0);
    EXPECT_NE(fileinfo.modificationTime, 0);
    EXPECT_NE(fileinfo.accessTime, 0);
    EXPECT_EQ(fileinfo.fileModificationState, FileModificationState::kModifiedByApplication);
    EXPECT_EQ(fileinfo.fileCreationState, FileCreationState::kCreatedDuringInstallion);
}

TEST_F(FileStorageSimpleTest, GetFileInfoCreatedInResetAllFiles)
{
    auto manifest = manifestRecords[0];
    {
        EXPECT_TRUE(FileHelper::PathExists(manifest.uri_ + manifest.name_));
        auto retval = FileHelper::ReadFromFile(manifest.uri_ + manifest.name_);
        ASSERT_EQ(retval, "Hello!");

        EXPECT_FALSE(FileHelper::PathExists(manifest.uri_ + "testfile1"));

        auto proxy = ResetAllFiles(manifestRecords[0].specifier_);
        ASSERT_TRUE(proxy.HasValue());

        EXPECT_TRUE(FileHelper::PathExists(manifest.uri_ + manifest.name_));
        EXPECT_TRUE(FileHelper::PathExists(manifest.uri_ + "testfile1"));
    }

    auto storage = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storage.HasValue());

    auto handle = std::move(storage).Value();
    ASSERT_TRUE(handle);

    auto fileinfo_result = handle->GetFileInfo(manifest.name_);
    ASSERT_TRUE(fileinfo_result);
    auto fileinfo = std::move(fileinfo_result).Value();
    EXPECT_NE(fileinfo.creationTime, 0);
    EXPECT_NE(fileinfo.modificationTime, 0);
    EXPECT_EQ(fileinfo.accessTime, 0);
    EXPECT_EQ(fileinfo.fileModificationState, FileModificationState::kModifiedDuringReset);
    EXPECT_EQ(fileinfo.fileCreationState, FileCreationState::kCreatedDuringReset);
}

TEST_F(FileStorageSimpleTest, GetFileInfoCreatedInResetFile)
{
    auto manifest = manifestRecords[0];
    {
        auto result = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(result.HasValue());
        auto proxy = std::move(result).Value();

        EXPECT_TRUE(FileHelper::PathExists(manifest.uri_ + manifest.name_));
        auto retval = FileHelper::ReadFromFile(manifest.uri_ + manifest.name_);
        ASSERT_EQ(retval, "Hello!");

        proxy->ResetFile(manifest.name_);
    }

    auto storage = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storage.HasValue());

    auto handle = std::move(storage).Value();
    ASSERT_TRUE(handle);

    auto fileinfo_result = handle->GetFileInfo(manifest.name_);
    ASSERT_TRUE(fileinfo_result);
    auto fileinfo = std::move(fileinfo_result).Value();
    EXPECT_NE(fileinfo.creationTime, 0);
    EXPECT_NE(fileinfo.modificationTime, 0);
    EXPECT_EQ(fileinfo.accessTime, 0);
    EXPECT_EQ(fileinfo.fileModificationState, FileModificationState::kModifiedDuringReset);
    EXPECT_EQ(fileinfo.fileCreationState, FileCreationState::kCreatedDuringReset);
}

TEST_F(FileStorageSimpleTest, GetFileInfoCreatedInRecoverFile)
{
    auto manifest = manifestRecords[2];
    ResetPersistency();
    FileHelper::CreateFolder(manifest.uri_);
    {
        auto result = OpenFileStorage(manifest.specifier_);
        ASSERT_TRUE(result.HasValue());
        auto proxy = std::move(result).Value();
        EXPECT_TRUE(FileHelper::PathExists(manifest.uri_ + manifest.name_));
        proxy->RecoverFile(manifest.name_);
    }

    auto storage = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storage.HasValue());

    auto handle = std::move(storage).Value();
    ASSERT_TRUE(handle);

    auto fileinfo_result = handle->GetFileInfo(manifest.name_);
    ASSERT_TRUE(fileinfo_result);
    auto fileinfo = std::move(fileinfo_result).Value();
    EXPECT_NE(fileinfo.creationTime, 0);
    EXPECT_NE(fileinfo.modificationTime, 0);
    EXPECT_EQ(fileinfo.accessTime, 0);
    EXPECT_EQ(fileinfo.fileModificationState, FileModificationState::kModifiedDuringRecovery);
    EXPECT_EQ(fileinfo.fileCreationState, FileCreationState::kCreatedDuringRecovery);
}

}  // namespace per
}  // namespace ara
