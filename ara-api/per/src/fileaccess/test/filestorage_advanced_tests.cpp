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

#include "ara/core/string_view.h"

#include "ara/per/file_storage.h"
#include "ara/per/test_helpers/test_manifests.h"

#include "ara/per/test/file/file_helper.h"

using ara::core::String;

namespace ara
{
namespace per
{

/// @brief Advanced test cases for the file proxy implementation
struct FileStorageAdvancedTest : test::PerBaseTest
{
    FileStorageAdvancedTest()
        : folder_("folder")
        , filename_("testfile")
    { }

protected:
    void SetUp() override
    {
        FileHelper::CreateFolder(folder_);
        FileHelper::CreateFile(folder_ + "/" + filename_ + "1");
        FileHelper::CreateFile(folder_ + "/" + filename_ + "2");
        FileHelper::CreateFile(folder_ + "/" + filename_ + "3");
        FileHelper::CreateFile(folder_ + "/" + filename_ + "4");
        FileHelper::CreateFile(folder_ + "/" + filename_ + "5");
        manifestRecord_ = ManifestData(ara::core::InstanceSpecifier("ara/port/advancedtests_simple"),
            false,
            filename_,
            folder_,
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
            "");

        manifest_.AccessInstance().AddData(manifestRecord_);
    }

    void TearDown() override
    {
        FileHelper::DeleteFile(folder_ + "/" + filename_ + "5");
        FileHelper::DeleteFile(folder_ + "/" + filename_ + "4");
        FileHelper::DeleteFile(folder_ + "/" + filename_ + "3");
        FileHelper::DeleteFile(folder_ + "/" + filename_ + "2");
        FileHelper::DeleteFile(folder_ + "/" + filename_ + "1");
        FileHelper::DeleteFolder(folder_);
    }

    String folder_;
    String filename_;
    DefaultTestManifest manifest_;
    ManifestData manifestRecord_;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
};

TEST_F(FileStorageAdvancedTest, GetAllFileNames)
{
    auto result = OpenFileStorage(manifestRecord_.specifier_);
    ASSERT_TRUE(result.HasValue());

    auto proxy = std::move(result).Value();
    auto keysResult = proxy->GetAllFileNames();
    ASSERT_TRUE(keysResult);
    auto keys = std::move(keysResult).Value();

    EXPECT_NE(keys.end(), find(keys.begin(), keys.end(), filename_ + "1"));
    EXPECT_NE(keys.end(), find(keys.begin(), keys.end(), filename_ + "2"));
    EXPECT_NE(keys.end(), find(keys.begin(), keys.end(), filename_ + "3"));
    EXPECT_NE(keys.end(), find(keys.begin(), keys.end(), filename_ + "4"));
    EXPECT_NE(keys.end(), find(keys.begin(), keys.end(), filename_ + "5"));
}

TEST_F(FileStorageAdvancedTest, DeleteFile)
{
    auto result = OpenFileStorage(manifestRecord_.specifier_);
    ASSERT_TRUE(result.HasValue());

    auto proxy = std::move(result).Value();
    auto keysResult = proxy->GetAllFileNames();
    ASSERT_TRUE(keysResult);
    auto keys = std::move(keysResult).Value();

    String const filename_1(filename_ + "1");
    String const filename_3(filename_ + "3");
    String const filename_5(filename_ + "5");

    proxy->DeleteFile(filename_1);
    proxy->DeleteFile(filename_3);
    proxy->DeleteFile(filename_5);

    // Update
    keysResult = proxy->GetAllFileNames();
    ASSERT_TRUE(keysResult);
    keys = std::move(keysResult).Value();

    // Check the first file is deleted, rest still there.
    EXPECT_EQ(keys.end(), find(keys.begin(), keys.end(), filename_ + "1"));
    EXPECT_NE(keys.end(), find(keys.begin(), keys.end(), filename_ + "2"));
    EXPECT_EQ(keys.end(), find(keys.begin(), keys.end(), filename_ + "3"));
    EXPECT_NE(keys.end(), find(keys.begin(), keys.end(), filename_ + "4"));
    EXPECT_EQ(keys.end(), find(keys.begin(), keys.end(), filename_ + "5"));
}

TEST_F(FileStorageAdvancedTest, FileExists)
{
    auto result = OpenFileStorage(manifestRecord_.specifier_);
    ASSERT_TRUE(result.HasValue());

    String const filename_1(filename_ + "1");
    String const filename_2(filename_ + "2");
    String const filename_3(filename_ + "3");
    String const filename_4(filename_ + "4");
    String const filename_5(filename_ + "5");

    auto proxy = std::move(result).Value();

    auto fileExistsResult = proxy->FileExists(filename_1);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());

    fileExistsResult = proxy->FileExists(filename_2);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());

    fileExistsResult = proxy->FileExists(filename_3);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());

    fileExistsResult = proxy->FileExists(filename_4);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());

    fileExistsResult = proxy->FileExists(filename_5);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());

    proxy->DeleteFile(filename_1);
    proxy->DeleteFile(filename_3);
    proxy->DeleteFile(filename_5);

    fileExistsResult = proxy->FileExists(filename_1);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_FALSE(fileExistsResult.Value());

    fileExistsResult = proxy->FileExists(filename_2);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());

    fileExistsResult = proxy->FileExists(filename_3);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_FALSE(fileExistsResult.Value());

    fileExistsResult = proxy->FileExists(filename_4);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_TRUE(fileExistsResult.Value());

    fileExistsResult = proxy->FileExists(filename_5);
    ASSERT_TRUE(fileExistsResult);
    EXPECT_FALSE(fileExistsResult.Value());
}

}  // namespace per
}  // namespace ara
