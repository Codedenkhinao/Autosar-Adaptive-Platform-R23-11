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

#include "ara/log/logger.h"
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/test_helpers/manifest_data.h"
#include "ara/per/test/file/file_helper.h"
#include "redundancy/redundancy.h"
#include "ara/per/key_value_storage.h"
#include "ara/per/file_storage.h"

#include "ara/core/string.h"

#include "ara/per/test/per_base_test.h"
#include "gmock/gmock.h"

using ::testing::Eq;
using ara::core::String;
using ara::core::StringView;

namespace
{
constexpr auto kRedundantFileSuffix = ".copy";
}  // namespace

namespace ara
{
namespace per
{

ara::per::RecoveryReportKind recoveryReportKind_;
ara::core::Vector<ara::core::String> reportedElements_;
ara::core::Vector<std::uint8_t> reportedInstances_;

/// @brief Simple test cases for the file proxy implementation
struct RedundancyTest : test::PerBaseTest
{
    RedundancyTest()
        : folder_("folder/")
        , filename_("testfile")
    { }

protected:
    void SetUp() override
    {
        reportedElements_.clear();
        reportedInstances_.clear();
        FileHelper::CreateFolder(folder_);
        FileHelper::CreateFolder("test_folder");
        FileHelper::CreateFolder("initfolder/");
        FileHelper::WriteToFile("initfolder/initfile", "abcdef");
        FileHelper::CreateFile("test_folder/kvsstorage.json");

        manifestRecords
            = {ManifestData(ara::core::InstanceSpecifier("ara/port/simple"),
                   false,
                   "database",
                   "test_folder/kvsdatabase.json",
                   128,
                   8192,
                   0,
                   "[{\"key\":\"key-bool\",\"value\":{\"bool\":true}},{\"key\":\"key-bool-updatestrategy\",\"value\":{"
                   "\"uint32\":2}}]",
                   {{"initfolder/initfile", "testfile"}},
                   false,
                   false,
                   0,
                   0,
                   "",
                   "",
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
                    {{"initfolder/initfile", "testfile"}},
                    false,
                    false,
                    0,
                    0,
                    "",
                    "",
                    "",
                    ""),
                ManifestData(ara::core::InstanceSpecifier("ara/port/FileArray"),
                    false,
                    filename_,
                    folder_,
                    128,
                    8192,
                    0,
                    "",
                    {{"initfolder/initfile", "testfile", 2}},
                    false,
                    false,
                    0,
                    0,
                    "",
                    "",
                    "",
                    ""),
                ManifestData(ara::core::InstanceSpecifier("ara/port/FileArray1"),
                    false,
                    "FileArray",
                    folder_,
                    128,
                    8192,
                    1,
                    "",
                    {{"initfolder/initfile", "testfile"}},
                    false,
                    false,
                    0,
                    0,
                    "",
                    "",
                    "",
                    ""),
                ManifestData(ara::core::InstanceSpecifier("ara/port/kvsredundancy"),
                    false,
                    "database",
                    "test_folder/kvsstorage.json",
                    128,
                    8192,
                    1,
                    "[{\"key\":\"key-bool\",\"value\":{\"bool\":true}}]",
                    {{"", ""}},
                    true,
                    false,
                    5,
                    3,
                    "",
                    "",
                    "",
                    ""),
                ManifestData(ara::core::InstanceSpecifier("ara/port/FileArray"),
                    false,
                    "FileArray",
                    folder_,
                    128,
                    8192,
                    0,
                    "",
                    {{"initfolder/initfile", "testfile", 2}},
                    true,
                    false,
                    6,
                    4,
                    "",
                    "",
                    "",
                    "")};

        manifest_.AccessInstance().AddData(manifestRecords);

        for (auto const& name : FileHelper::GetRedundantPaths(
                 ManifestHelper::GetRedundantCopiesCount(manifestRecords[4].specifier_), manifestRecords[4].uri_)) {
            FileHelper::CreateFile(name);
            ASSERT_TRUE(FileHelper::PathExists(name));
        }
    }

    void TearDown() override
    {
        FileHelper::DeleteFile(folder_ + filename_);
        FileHelper::DeleteFolder(folder_);
        FileHelper::DeleteFolder("initfolder/");
        FileHelper::DeleteFolder("test_folder/");
        FileHelper::DeleteFile("perexecversion");
        FileHelper::DeleteFile("persoftwareclusterversion");
        FileHelper::DeleteFile("test_folder/kvsstorage.json");

        for (auto const& name : FileHelper::GetRedundantPaths(
                 ManifestHelper::GetRedundantCopiesCount(manifestRecords[4].specifier_), manifestRecords[4].uri_)) {
            FileHelper::DeleteFile(name);
            ASSERT_FALSE(FileHelper::PathExists(name));
        }
    }

    bool CreateKVSwithRedundancy()
    {
        auto result = OpenKeyValueStorage(manifestRecords[4].specifier_);
        if (!result) {
            return false;
        }

        auto db = std::move(result).Value();
        if (!db->SetValue("key-bool", true)) {
            return false;
        }
        return db->SyncToStorage().HasValue();
    }

    String folder_;
    String filename_;
    DefaultTestManifest manifest_;
    ara::core::Vector<ManifestData> manifestRecords;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
};

static void RecoveryCallBack(const ara::core::InstanceSpecifier& storage,
    ara::per::RecoveryReportKind recoveryReportKind,
    ara::core::Vector<ara::core::String> reportedElements,
    ara::core::Vector<std::uint8_t> reportedInstances)
{
    ara::log::Logger& perLogger = ara::log::CreateLogger("PER", "UnitTest Redundancy", ara::log::LogLevel::kVerbose);
    perLogger.LogInfo() << "InstanceSpecifier" << storage.ToString();
    perLogger.LogInfo() << "RecoveryCallBack"
                        << "recovery Kind" << static_cast<uint32_t>(recoveryReportKind);
    for (auto it = std::begin(reportedElements); it != std::end(reportedElements); ++it) {
        perLogger.LogInfo() << "Reported Elements" << *it;
    }
    for (auto it = std::begin(reportedInstances); it != std::end(reportedInstances); ++it) {
        perLogger.LogInfo() << "Reported Instances" << *it;
    }
    recoveryReportKind_ = recoveryReportKind;
    reportedElements_ = reportedElements;
    reportedInstances_ = reportedInstances;
}

TEST_F(RedundancyTest, RegisterRecoveryReportCallback)
{
    ManifestData& data = manifestRecords[0];
    ScopedFile database(data.uri_);
    ASSERT_TRUE(FileHelper::PathExists(data.uri_));
    ara::core::Vector<ara::core::String> reportedElements;
    ara::core::Vector<std::uint8_t> reportedInstances;

    ara::per::RegisterRecoveryReportCallback(&RecoveryCallBack);
    auto result = ara::per::Redundancy::InvokeRecoveryCallback(
        data.specifier_, ara::per::RecoveryReportKind::kFileRecovered, reportedElements, reportedInstances);
    ASSERT_TRUE(result);
}

TEST_F(RedundancyTest, RecoveryReportCallbackForNonRecoverableProblemKVS)
{
    auto manifest = manifestRecords[4];
    ara::per::RegisterRecoveryReportCallback(&RecoveryCallBack);
    ASSERT_TRUE(CreateKVSwithRedundancy());
    {
        /*Delete some redundant files so that the storage is non-recoverable*/
        for (auto const& name : FileHelper::GetRedundantPaths(
                 ManifestHelper::GetRedundantCopiesCount(manifest.specifier_), manifest.uri_)) {
            FileHelper::DeleteFile(name);
            ASSERT_FALSE(FileHelper::PathExists(name));
        }
    }
    auto storageResult = OpenKeyValueStorage(manifest.specifier_);
    ASSERT_FALSE(storageResult);
    ASSERT_EQ(recoveryReportKind_, RecoveryReportKind::kKeyValueStorageRecoveryFailed);
    ASSERT_TRUE(reportedElements_.empty());
    for (auto i : reportedInstances_) {
        ASSERT_TRUE(std::find(reportedInstances_.begin(), reportedInstances_.end(), i) != reportedInstances_.end());
    }
}

TEST_F(RedundancyTest, RecoveryReportCallbackForRecoverableProblemKVS)
{
    auto manifest = manifestRecords[4];
    ara::per::RegisterRecoveryReportCallback(&RecoveryCallBack);
    ASSERT_TRUE(CreateKVSwithRedundancy());
    {
        /*Delete some first redundant files but keep the storage recoverable*/
        for (auto const& name : FileHelper::GetRedundantPaths(
                 (ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifest.specifier_) - 1), manifest.uri_)) {
            FileHelper::DeleteFile(name);
            ASSERT_FALSE(FileHelper::PathExists(name));
        }
    }
    auto storageResult = OpenKeyValueStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);
    ASSERT_EQ(recoveryReportKind_, RecoveryReportKind::kKeyValueStorageRecovered);
    ASSERT_TRUE(reportedElements_.empty());
    for (auto i : reportedInstances_) {
        ASSERT_TRUE(std::find(reportedInstances_.begin(), reportedInstances_.end(), i) != reportedInstances_.end());
    }
}

TEST_F(RedundancyTest, RecoveryReportCallbackForNonRecoverableProblemFS)
{
    auto manifest = manifestRecords[2];
    String path = manifest.uri_ + manifest.name_;
    ara::per::RegisterRecoveryReportCallback(&RecoveryCallBack);

    auto storageResult = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);
    auto storage = std::move(storageResult).Value();
    auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
    ASSERT_TRUE(accessor_res);
    auto accessor = std::move(accessor_res).Value();
    auto write_res = accessor->WriteText("This is a test sentence");
    ASSERT_TRUE(write_res);
    auto sync_res = accessor->SyncToFile();
    ASSERT_TRUE(sync_res);

    /*After SyncToFile is called, the redundant files are created because CreateNCopies is called*/
    ASSERT_TRUE(FileHelper::PathExists(path));
    std::size_t const nValue1 = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    // Manually delete redundant files
    for (std::size_t i = 0; i < nValue1; i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(path));
        FileHelper::DeleteFile(manifest.uri_ + redundantfilename);
    }
    storageResult = OpenFileStorage(manifest.specifier_);
    ASSERT_FALSE(storageResult);
    ASSERT_EQ(recoveryReportKind_, RecoveryReportKind::kFileStorageRecoveryFailed);
    ASSERT_TRUE(reportedElements_.empty());
    for (auto i : reportedInstances_) {
        ASSERT_TRUE(std::find(reportedInstances_.begin(), reportedInstances_.end(), i) != reportedInstances_.end());
    }
}

TEST_F(RedundancyTest, RecoveryReportCallbackForRecoverableProblemFS)
{
    auto manifest = manifestRecords[2];
    String path = manifest.uri_ + manifest.name_;
    ara::per::RegisterRecoveryReportCallback(&RecoveryCallBack);

    auto storageResult = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);
    auto storage = std::move(storageResult).Value();
    auto accessor_res = storage->OpenFileReadWrite(manifest.name_);
    ASSERT_TRUE(accessor_res);
    auto accessor = std::move(accessor_res).Value();
    auto write_res = accessor->WriteText("This is a test sentence");
    ASSERT_TRUE(write_res);
    auto sync_res = accessor->SyncToFile();
    ASSERT_TRUE(sync_res);

    /*After SyncToFile is called, the redundant files are created because CreateNCopies is called*/
    ASSERT_TRUE(FileHelper::PathExists(path));
    std::size_t const nValue1 = ManifestHelper::GetRedundantCopiesCount(manifest.specifier_);
    std::size_t const mValue1 = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(manifest.specifier_);
    /*Delete some first redundant files but keep the storage recoverable*/
    for (std::size_t i = 0; i < (nValue1 - mValue1); i++) {
        auto redundantfilename = String(manifest.name_) + std::to_string(i) + kRedundantFileSuffix;
        ASSERT_TRUE(FileHelper::PathExists(path));
        FileHelper::DeleteFile(manifest.uri_ + redundantfilename);
    }
    storageResult = OpenFileStorage(manifest.specifier_);
    ASSERT_TRUE(storageResult);
    ASSERT_EQ(recoveryReportKind_, RecoveryReportKind::kFileStorageRecovered);
    ASSERT_TRUE(reportedElements_.empty());
    for (auto i : reportedInstances_) {
        ASSERT_TRUE(std::find(reportedInstances_.begin(), reportedInstances_.end(), i) != reportedInstances_.end());
    }
}

}  // namespace per
}  // namespace ara
