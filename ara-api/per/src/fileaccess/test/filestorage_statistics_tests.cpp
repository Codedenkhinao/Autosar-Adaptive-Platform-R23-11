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
#include <boost/filesystem.hpp>

#include "ara/per/file_storage.h"
#include "ara/per/test_helpers/test_manifests.h"

#include "ara/per/test/file/file_helper.h"

using ara::core::String;

namespace fs = boost::filesystem;

namespace ara
{
namespace per
{

/// @brief Simple test cases for the file proxy implementation
struct FileStorageStatisticsTest : test::PerBaseTest
{
public:
    FileStorageStatisticsTest()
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
        manifestRecord_ = ManifestData(ara::core::InstanceSpecifier("ara/port/statistics_simple"),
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

        // Own section for autoclosing the stream
        {
            std::fstream setup_1;
            setup_1.open((folder_ + "/" + filename_ + "1").c_str());
            // Write something
            setup_1 << "Hello!";
            std::fstream setup_2;
            setup_2.open((folder_ + "/" + filename_ + "2").c_str());
            // Write something
            setup_2 << "Hello!";
            std::fstream setup_3;
            setup_3.open((folder_ + "/" + filename_ + "3").c_str());
            // Write something
            setup_3 << "Hello!";
        }
    }

    void TearDown() override
    {
        FileHelper::DeleteFile(folder_ + "/" + filename_ + "1");
        FileHelper::DeleteFile(folder_ + "/" + filename_ + "2");
        FileHelper::DeleteFile(folder_ + "/" + filename_ + "3");
        FileHelper::DeleteFolder(folder_);
    }

    String folder_;
    String filename_;
    DefaultTestManifest manifest_;
    ManifestData manifestRecord_;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
};

TEST_F(FileStorageStatisticsTest, GetCurrentFileSize)
{
    auto result = OpenFileStorage(manifestRecord_.specifier_);
    ASSERT_TRUE(result.HasValue());
    auto proxy = std::move(result).Value();

    auto size = fs::file_size((folder_ + "/" + filename_ + "1").c_str());
    String const filename_1(filename_ + "1");
    auto resultSize_ = proxy->GetCurrentFileSize(filename_1);
    ASSERT_TRUE(resultSize_.HasValue());
    auto resultSize = std::move(resultSize_).Value();

    EXPECT_EQ(resultSize, size);
}

TEST_F(FileStorageStatisticsTest, GetCurrentFileStorageSize)
{
    auto size = fs::file_size((folder_ + "/" + filename_ + "1").c_str());
    size += fs::file_size((folder_ + "/" + filename_ + "2").c_str());
    size += fs::file_size((folder_ + "/" + filename_ + "3").c_str());

    auto resultSize_ = GetCurrentFileStorageSize(manifestRecord_.specifier_);
    auto resultSize = std::move(resultSize_).Value();

    EXPECT_EQ(resultSize, size);
}

TEST_F(FileStorageStatisticsTest, GetCurrentFileStorageSizeWithBackup)
{
    FileHelper::CreateFile(folder_ + "/" + "backup-" + filename_ + "1");
    FileHelper::CreateFile(folder_ + "/" + "backup-" + filename_ + "2");
    FileHelper::CreateFile(folder_ + "/" + "backup-" + filename_ + "3");
    FileHelper::WriteToFile(folder_ + "/" + "backup-" + filename_ + "1", "Test Content");
    FileHelper::WriteToFile(folder_ + "/" + "backup-" + filename_ + "2", "Test Content");
    FileHelper::WriteToFile(folder_ + "/" + "backup-" + filename_ + "3", "Test Content");

    auto size = fs::file_size((folder_ + "/" + filename_ + "1").c_str());
    size += fs::file_size((folder_ + "/" + filename_ + "2").c_str());
    size += fs::file_size((folder_ + "/" + filename_ + "3").c_str());
    size += fs::file_size((folder_ + "/" + "backup-" + filename_ + "1").c_str());
    size += fs::file_size((folder_ + "/" + "backup-" + filename_ + "2").c_str());
    size += fs::file_size((folder_ + "/" + "backup-" + filename_ + "3").c_str());

    auto resultSize_ = GetCurrentFileStorageSize(manifestRecord_.specifier_);
    auto resultSize = std::move(resultSize_).Value();

    EXPECT_EQ(resultSize, size);

    FileHelper::DeleteFile(folder_ + "/" + "backup-" + filename_ + "1");
    FileHelper::DeleteFile(folder_ + "/" + "backup-" + filename_ + "2");
    FileHelper::DeleteFile(folder_ + "/" + "backup-" + filename_ + "3");
}

}  // namespace per
}  // namespace ara
