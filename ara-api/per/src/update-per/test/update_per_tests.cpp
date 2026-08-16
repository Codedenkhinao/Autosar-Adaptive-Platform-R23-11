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

#include "update_persistency.h"

#include "ara/log/logger.h"
#include "ara/per/update.h"
#include "ara/per/key_value_storage.h"
#include "ara/per/file_storage.h"
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/test_helpers/manifest_data.h"
#include "ara/per/test/file/file_helper.h"

#include "ara/core/string.h"

#include "ara/per/test/per_base_test.h"
#include "gmock/gmock.h"

using ::testing::Eq;
using ara::core::String;

namespace ara
{
namespace per
{

/// @brief Simple test cases for the file proxy implementation
struct UpdatePerTest : test::PerBaseTest
{
    UpdatePerTest()
        : folder_("folder/")
        , filename_("testfile")
    { }

protected:
    void SetUp() override
    {
        FileHelper::CreateFolder(folder_);
        FileHelper::WriteToFile(folder_ + filename_, "Hello!");
        FileHelper::CreateFolder("test_folder/");

        /*The purpose of initfolder/initfile is because when OpenFileStorage or
        OpenKeyValueStorage is called for the first time in the cpp test file,
        the init values of FileStorage and Key-Value Storage are written. However,
        when we go to the next test, all the files in the storages are deleted. To
        counter that, we can use FileHelper to recreate the files in storages with
        the same init data that is configured in the Manifest*/
        FileHelper::CreateFolder("initfolder1/");
        FileHelper::WriteToFile("initfolder1/initfile1", testFileInitData1[0].initContent);

        manifestRecords = {
            ManifestData(ara::core::InstanceSpecifier("ara/port/simple"),
                false,
                "database",
                "test_folder/kvsdatabase.json",
                50,
                8192,
                0,
                "[{\"key\":\"key-bool\",\"value\":{\"bool\":true}},{\"key\":\"key-bool-updatestrategy\",\"value\":{"
                "\"uint32\":2}}]",
                testFileInitData1,
                false,
                false,
                0,
                0,
                "0.0.0.1",
                "0.0.0.2",
                "",
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/simple1"),
                false,
                "database",
                "test_folder/kvsdatabase.json",
                128,
                8192,
                1,
                "[{\"key\":\"key-bool\",\"value\":{\"bool\":true}}]",
                testFileInitData1,
                false,
                false,
                0,
                0,
                "0.0.0.1",
                "0.0.0.2",
                "",
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/FileArray"),
                false,
                "testfile",
                folder_,
                128,
                8192,
                0,
                "",
                testFileInitData2,
                false,
                false,
                0,
                0,
                "0.0.0.1",
                "0.0.0.2",
                "",
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/FileArray1"),
                false,
                "testfile",
                folder_,
                128,
                8192,
                1,
                "",
                testFileInitData1,
                false,
                false,
                0,
                0,
                "0.0.0.1",
                "0.0.0.2",
                "",
                ""),

        };

        manifest_.AccessInstance().AddData(manifestRecords);
    }

    void TearDown() override
    {
        FileHelper::DeleteFile(folder_ + filename_);
        FileHelper::DeleteFolder(folder_);
        FileHelper::DeleteFolder("test_folder/");
        FileHelper::DeleteFile("perexecversion");
        FileHelper::DeleteFile("persoftwareclusterversion");
    }

    String folder_;
    String filename_;
    DefaultTestManifest manifest_;
    ara::core::Vector<ManifestData> manifestRecords;
    ara::core::Vector<FileInitData> testFileInitData1 = {{"abcdef", "testfile", 1}};
    ara::core::Vector<FileInitData> testFileInitData2 = {{"abcdef", "testfile", 2}};
};

static void AppDataUpdate(const ara::core::InstanceSpecifier& storage, ara::core::String execVersion)
{
    ara::log::Logger& perLogger = ara::log::CreateLogger("PER", "UnitTest UpdatePer", ara::log::LogLevel::kVerbose);
    perLogger.LogInfo() << "InstanceSpecifier" << storage.ToString();
    perLogger.LogInfo() << "AppDataUpdate"
                        << "exec version" << execVersion;
}

TEST_F(UpdatePerTest, SimpleUpdatePersistency)
{
    ManifestData& data = manifestRecords[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    EXPECT_TRUE(FileHelper::PathExists(folder_ + filename_));
    auto retval = FileHelper::ReadFromFile(folder_ + filename_);
    ASSERT_EQ(retval, "Hello!");
    auto update = ara::per::UpdatePersistency();
    ASSERT_TRUE(update);

    ara::core::String expectedContent = "[{\"key\":\"key-bool\",\"value\":{\"string\":\"01\"}}]";
    ara::core::String content = FileHelper::ReadFromFile(data.uri_.c_str());
    ASSERT_THAT(content, Eq(expectedContent));

    EXPECT_TRUE(FileHelper::PathExists(folder_ + filename_));

    retval = FileHelper::ReadFromFile(folder_ + filename_);
    ASSERT_EQ(retval, "abcdef");
}

TEST_F(UpdatePerTest, SimpleResetPersistency)
{
    ManifestData& data = manifestRecords[2];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    EXPECT_TRUE(FileHelper::PathExists(folder_ + filename_));

    auto reset = ara::per::ResetPersistency();
    ASSERT_TRUE(reset);

    ASSERT_FALSE(FileHelper::PathExists(data.uri_));

    EXPECT_FALSE(FileHelper::PathExists(folder_));
}

TEST_F(UpdatePerTest, RegisterApplicationDataUpdateCallback)
{
    ManifestData& data = manifestRecords[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    ara::per::RegisterApplicationDataUpdateCallback(&AppDataUpdate);
    auto kvs = ara::per::OpenKeyValueStorage(data.specifier_);
    ASSERT_TRUE(kvs);
    auto fileStorage = ara::per::OpenFileStorage(manifestRecords[2].specifier_);
    ASSERT_TRUE(fileStorage);
}

TEST_F(UpdatePerTest, StoreExecutableSoftwareVersion)
{
    ManifestData& data = manifestRecords[3];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    EXPECT_FALSE(FileHelper::PathExists("perexecversion"));
    EXPECT_FALSE(FileHelper::PathExists("persoftwareclusterversion"));
    auto result = ara::per::UpdatePer::StoreExecutableSoftwareVersion();
    ASSERT_TRUE(result);

    EXPECT_TRUE(FileHelper::PathExists("perexecversion"));

    auto retval = FileHelper::ReadFromFile("perexecversion");
    ASSERT_EQ(retval, "0.0.0.1");

    EXPECT_TRUE(FileHelper::PathExists("persoftwareclusterversion"));

    retval = FileHelper::ReadFromFile("persoftwareclusterversion");
    ASSERT_EQ(retval, "0.0.0.2");
}

TEST_F(UpdatePerTest, KeyUpdateStrategy)
{
    ManifestData& data = manifestRecords[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto retval = ara::per::UpdatePer::KeyUpdateStrategy(data.specifier_, "key-bool");
    EXPECT_EQ(
        retval.Value(), static_cast<std::uint32_t>(UpdatePer::PersistencyElementLevelUpdateStrategyEnum::kDelete));
}

TEST_F(UpdatePerTest, NoElementLevelKeyUpdateStrategy)
{
    ManifestData& data = manifestRecords[1];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto retval = ara::per::UpdatePer::KeyUpdateStrategy(data.specifier_, "key-bool");
    EXPECT_EQ(
        retval.Value(), static_cast<std::uint32_t>(UpdatePer::PersistencyCollectionLevelUpdateStrategyEnum::kDelete));
}

TEST_F(UpdatePerTest, FileUpdateStrategy)
{
    ManifestData& data = manifestRecords[2];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto retval = ara::per::UpdatePer::FileUpdateStrategy(data.specifier_, filename_);
    EXPECT_EQ(
        retval.Value(), static_cast<std::uint32_t>(UpdatePer::PersistencyElementLevelUpdateStrategyEnum::kDelete));
}

TEST_F(UpdatePerTest, NoElementLevelFileUpdateStrategy)
{
    ManifestData& data = manifestRecords[3];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    auto retval = ara::per::UpdatePer::FileUpdateStrategy(data.specifier_, filename_);
    EXPECT_EQ(
        retval.Value(), static_cast<std::uint32_t>(UpdatePer::PersistencyCollectionLevelUpdateStrategyEnum::kDelete));
}

TEST_F(UpdatePerTest, InstallAllKeyValueStorages)
{
    ManifestData& data = manifestRecords[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    EXPECT_TRUE(FileHelper::PathExists(folder_ + filename_));

    auto install = ara::per::UpdatePer::InstallAllKeyValueStorages();
    ASSERT_TRUE(install);
}

TEST_F(UpdatePerTest, InstallAllFileStorages)
{
    ManifestData& data = manifestRecords[2];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    EXPECT_TRUE(FileHelper::PathExists(folder_ + filename_));

    auto install = ara::per::UpdatePer::InstallAllFileStorages();
    ASSERT_TRUE(install);
}

TEST_F(UpdatePerTest, UpdateAllKeyValueStorages)
{
    ManifestData& data = manifestRecords[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    EXPECT_TRUE(FileHelper::PathExists(folder_ + filename_));

    auto update = ara::per::UpdatePer::UpdateAllKeyValueStorages();
    ASSERT_TRUE(update);
}

TEST_F(UpdatePerTest, UpdateAllFileStorages)
{
    ManifestData& data = manifestRecords[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));

    EXPECT_TRUE(FileHelper::PathExists(folder_ + filename_));

    auto update = ara::per::UpdatePer::UpdateAllFileStorages();
    ASSERT_TRUE(update);
}
}  // namespace per
}  // namespace ara
