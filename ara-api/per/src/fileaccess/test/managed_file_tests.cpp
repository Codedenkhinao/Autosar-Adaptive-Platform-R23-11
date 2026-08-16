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

#include "ara/per/fileaccess/per_managed_physical_file.h"
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/test_helpers/manifest_data.h"
#include "fileaccess/checksum_calculator.h"
#include "ara/per/per_error_domain.h"

#include "ara/per/test/file/file_helper.h"

#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "ara/core/vector.h"

#include "ara/per/test/per_base_test.h"
#include "gmock/gmock.h"

// #include <fstream>
// #include <string>

using ara::core::String;
using ::testing::Eq;

namespace ara
{
namespace per
{

/// @brief test cases for the simple file stream
struct ManagedFileTest : test::PerBaseTest
{
    ManagedFileTest()
    { }

protected:
    void SetUp() override
    {
        manifestRecords = {ManifestData(ara::core::InstanceSpecifier("ara/port/simple"),
                               false,
                               "database",
                               "database.json",
                               5,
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
                               ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/readonly"),
                true,
                "database2",
                "database2.json",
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
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/usecrc"),
                false,
                "database3",
                "database3.json",
                5,
                8192,
                0,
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
            ManifestData(ara::core::InstanceSpecifier("ara/port/readonly_usecrc"),
                true,
                "database4",
                "database4.json",
                128,
                8192,
                0,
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
            ManifestData(ara::core::InstanceSpecifier("ara/port/encrypted"),
                false,
                "database5",
                "database5.json",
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
                "encrypted"),
            ManifestData(ara::core::InstanceSpecifier("ara/port/usecrc_encrypted"),
                false,
                "database6",
                "database6.json",
                128,
                8192,
                0,
                "",
                testFileInitData,
                false,
                true,
                0,
                0,
                "",
                "",
                "",
                "encrypted"),
            ManifestData(ara::core::InstanceSpecifier("ara/port/readonly_encrypted"),
                true,
                "database7",
                "database7.json",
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
                "encrypted"),
            ManifestData(ara::core::InstanceSpecifier("ara/port/readonly_usecrc_encrypted"),
                true,
                "database8",
                "database8.json",
                128,
                8192,
                0,
                "",
                testFileInitData,
                false,
                true,
                0,
                0,
                "",
                "",
                "",
                "encrypted")};

        manifest_.AccessInstance().AddData(manifestRecords);
    }

    void TearDown() override
    { }

    DefaultTestManifest manifest_;
    ara::core::Vector<ManifestData> manifestRecords;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
};

TEST_F(ManagedFileTest, IsReadOnlyMethodWorksCorrectly)
{
    for (auto record : manifestRecords) {
        ManagedFile managed(record.specifier_, record.uri_);
        ASSERT_THAT(managed.IsReadOnly(), record.isReadOnly_)
            << "Failed record: " << record.specifier_.ToString().data();
    }
}

TEST_F(ManagedFileTest, IsCrcProtectedMethodWorksCorrectly)
{
    for (auto record : manifestRecords) {
        ManagedFile managed(record.specifier_, record.uri_);
        ASSERT_THAT(managed.IsCrcProtected(), record.useCrc_)
            << "Failed record: " << record.specifier_.ToString().data();
    }
}

TEST_F(ManagedFileTest, GetCypherParametersMethodWorksCorrectly)
{
    for (auto record : manifestRecords) {
        ManagedFile managed(record.specifier_, record.uri_);
        ASSERT_THAT(managed.GetCypherParameters(), record.cypherParameters_)
            << "Failed record: " << record.specifier_.ToString().data();
    }
}

TEST_F(ManagedFileTest, SimpleFileCanBeDeleted)
{
    auto record = manifestRecords[0];
    ara::core::String filepath = record.uri_;

    FileHelper::CreateFile(filepath);
    ASSERT_TRUE(FileHelper::PathExists(filepath));

    ManagedFile managed(record.specifier_, record.uri_);
    auto deleteRes = managed.Delete();
    ASSERT_TRUE(deleteRes);
    ASSERT_FALSE(FileHelper::PathExists(filepath));
}

TEST_F(ManagedFileTest, NotExistingFilesCanBeDeleted)
{
    for (auto record : manifestRecords) {
        if (!record.isReadOnly_) {
            ManagedFile managed(record.specifier_, record.uri_);
            auto deleteRes = managed.Delete();

            EXPECT_TRUE(deleteRes) << "Failed record: " << record.specifier_.ToString().data();
        }
    }
}

TEST_F(ManagedFileTest, DeletingFilesWithCrcRemovesCrcFileAsWell)
{
    auto record = manifestRecords[2];
    ManagedFile managed(record.specifier_, record.uri_);
    ara::core::StringView s = "content";
    ara::core::String crcpath = utils::getCRCFileName(record.uri_);

    {
        auto accessRes = managed.GetOutputStream();
        ASSERT_TRUE(accessRes);

        accessRes.Value()->WriteText(s);
    }

    EXPECT_TRUE(FileHelper::PathExists(record.uri_));
    EXPECT_TRUE(FileHelper::PathExists(crcpath));

    auto deleteRes = managed.Delete();
    EXPECT_TRUE(deleteRes);
    EXPECT_FALSE(FileHelper::PathExists(record.uri_));
    EXPECT_FALSE(FileHelper::PathExists(crcpath));

    FileHelper::DeleteFile(record.uri_);
    FileHelper::DeleteFile(crcpath);
}

TEST_F(ManagedFileTest, ReadOnlyFilesCannotBeDeleted)
{
    for (auto record : manifestRecords) {
        if (record.isReadOnly_) {
            ScopedFile f(record.uri_);
            ManagedFile managed(record.specifier_, record.uri_);

            auto deleteRes = managed.Delete();
            EXPECT_FALSE(deleteRes) << "Failed record: " << record.specifier_.ToString().data();
            EXPECT_THAT(deleteRes.Error(), Eq(PerErrc::kIllegalWriteAccess))
                << "Failed record: " << record.specifier_.ToString().data();
        }
    }
}

TEST_F(ManagedFileTest, SimpleFileSizeCalculatedCorrectly)
{
    auto record = manifestRecords[0];
    ara::core::String filepath = record.uri_;

    FileHelper::WriteToFile(filepath, "some text");
    ASSERT_TRUE(FileHelper::PathExists(filepath));

    ManagedFile managed(record.specifier_, record.uri_);
    auto size = managed.Size();
    ASSERT_THAT(FileHelper::FileSize(filepath), size);

    FileHelper::DeleteFile(filepath);
}

TEST_F(ManagedFileTest, CrcFileSizeCalculatedCorrectly)
{
    auto record = manifestRecords[2];
    ara::core::String filepath = record.uri_;
    ara::core::String crcpath = utils::getCRCFileName(filepath);

    FileHelper::WriteToFile(filepath, "some text");
    FileHelper::WriteToFile(crcpath, "123456789");
    ASSERT_TRUE(FileHelper::PathExists(filepath));
    ASSERT_TRUE(FileHelper::PathExists(crcpath));

    ManagedFile managed(record.specifier_, record.uri_);
    auto size = managed.Size();
    ASSERT_THAT(FileHelper::FileSize(filepath) + FileHelper::FileSize(crcpath), size);

    FileHelper::DeleteFile(filepath);
    FileHelper::DeleteFile(crcpath);
}

TEST_F(ManagedFileTest, IsActiveIsFalseForFileWithNoActiveAccessors)
{
    auto record = manifestRecords[0];
    FileHelper::WriteToFile(record.uri_, "some text");
    ManagedFile managed(record.specifier_, record.uri_);

    ASSERT_FALSE(managed.IsActive());

    FileHelper::DeleteFile(record.uri_);
}

TEST_F(ManagedFileTest, IsActiveIsTrueForFileWithActiveAccessors)
{
    auto record = manifestRecords[0];
    FileHelper::WriteToFile(record.uri_, "some text");
    ManagedFile managed(record.specifier_, record.uri_);

    {
        auto streamRes = managed.GetOutputStream();
        if (!streamRes) {
            FAIL();
        }

        ASSERT_TRUE(managed.IsActive());
    }

    {
        auto streamRes = managed.GetInputStream();
        if (!streamRes) {
            FAIL();
        }

        ASSERT_TRUE(managed.IsActive());
    }

    FileHelper::DeleteFile(record.uri_);
}

TEST_F(ManagedFileTest, GetOutputStreamSimpleFile)
{
    auto record = manifestRecords[0];
    ManagedFile managed(record.specifier_, record.uri_);
    ara::core::StringView s = "content";
    ara::core::String expected(s);

    {
        auto accessorRes = managed.GetOutputStream();
        ASSERT_TRUE(accessorRes);

        accessorRes.Value()->WriteText(s);
    }

    EXPECT_THAT(FileHelper::ReadFromFile(record.uri_), Eq(expected));

    FileHelper::DeleteFile(record.uri_);
}

TEST_F(ManagedFileTest, GetOutputStreamCrcFile)
{
    auto record = manifestRecords[2];
    ManagedFile managed(record.specifier_, record.uri_);
    ara::core::StringView s = "content";
    ara::core::String contentCrc = "4274335913";
    ara::core::String expectedContent(s);

    {
        auto accessorRes = managed.GetOutputStream();
        ASSERT_TRUE(accessorRes);

        accessorRes.Value()->WriteText(s);
    }

    EXPECT_THAT(FileHelper::ReadFromFile(record.uri_), Eq(expectedContent));
    auto crc = FileHelper::ReadFromFile(utils::getCRCFileName(record.uri_));
    EXPECT_THAT(crc, Eq(contentCrc));

    FileHelper::DeleteFile(record.uri_);
    FileHelper::DeleteFile(utils::getCRCFileName(record.uri_));
}

TEST_F(ManagedFileTest, GetOutputStreamReturnErrorInCaseOfReadOnly)
{
    auto record = manifestRecords[1];
    ManagedFile managed(record.specifier_, record.uri_);

    auto streamRes = managed.GetOutputStream();
    ASSERT_FALSE(streamRes);
    ASSERT_THAT(streamRes.Error(), Eq(PerErrc::kIllegalWriteAccess));
}

TEST_F(ManagedFileTest, GetInputStreamSimpleFile)
{
    auto record = manifestRecords[0];
    ManagedFile managed(record.specifier_, record.uri_);
    ara::core::String content = "content";

    FileHelper::WriteToFile(record.uri_, content);

    auto accessorRes = managed.GetInputStream();
    ASSERT_TRUE(accessorRes);

    ara::core::String resultStr = (accessorRes.Value()->ReadText()).Value();

    EXPECT_THAT(resultStr, Eq(content));

    FileHelper::DeleteFile(record.uri_);
}

TEST_F(ManagedFileTest, GetInputStreamCrcFile)
{
    auto record = manifestRecords[2];
    ManagedFile managed(record.specifier_, record.uri_);
    ara::core::String content = "content";
    ara::core::String crc = "4274335913";

    FileHelper::WriteToFile(record.uri_, content);
    FileHelper::WriteToFile(utils::getCRCFileName(record.uri_), crc);

    auto accessorRes = managed.GetInputStream();
    ASSERT_TRUE(accessorRes);

    ara::core::String resultStr = (accessorRes.Value()->ReadText()).Value();

    EXPECT_THAT(resultStr, Eq(content));

    FileHelper::DeleteFile(record.uri_);
    FileHelper::DeleteFile(utils::getCRCFileName(record.uri_));
}

TEST_F(ManagedFileTest, GetInputStreamFailsInCaseCrcIsWrong)
{
    auto record = manifestRecords[2];
    ManagedFile managed(record.specifier_, record.uri_);
    ara::core::String content = "content";
    ara::core::String crc = "21132641";

    FileHelper::WriteToFile(record.uri_, content);
    FileHelper::WriteToFile(utils::getCRCFileName(record.uri_), crc);

    auto accessorRes = managed.GetInputStream();
    EXPECT_FALSE(accessorRes);
    EXPECT_THAT(accessorRes.Error(), Eq(PerErrc::kIntegrityCorrupted));

    FileHelper::DeleteFile(record.uri_);
    FileHelper::DeleteFile(utils::getCRCFileName(record.uri_));
}

TEST_F(ManagedFileTest, GetInputStreamFailsInCaseCrcIsMissing)
{
    auto record = manifestRecords[2];
    ManagedFile managed(record.specifier_, record.uri_);
    ara::core::String content = "content";

    FileHelper::WriteToFile(record.uri_, content);

    auto accessorRes = managed.GetInputStream();
    EXPECT_FALSE(accessorRes);
    EXPECT_THAT(accessorRes.Error(), Eq(PerErrc::kIntegrityCorrupted));

    FileHelper::DeleteFile(record.uri_);
}

TEST_F(ManagedFileTest, IsEmptyWorksProperly)
{
    auto record = manifestRecords[0];
    ManagedFile managed(record.specifier_, record.uri_);

    EXPECT_TRUE(managed.IsEmpty());

    FileHelper::CreateFile(record.uri_);
    EXPECT_TRUE(managed.IsEmpty());

    FileHelper::WriteToFile(record.uri_, "content");
    EXPECT_FALSE(managed.IsEmpty());

    FileHelper::DeleteFile(record.uri_);
}

}  // namespace per
}  // namespace ara
