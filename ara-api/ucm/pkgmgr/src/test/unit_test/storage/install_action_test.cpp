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

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "storage/install_action.h"
#include "parsing/software_package.h"
#include "test_helper.h"
#include "extraction/filesystem.h"

#include "ara/core/string.h"
#include "ara/core/map.h"

#include <fstream>
#include <cstdint>

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
using String = ara::core::String;
using ::testing::Eq;

class InstallActionTestFixture : public ::testing::Test
{

public:
    libs::FilesystemMock fs_;  // may be used by others, should be created (one of) first
    ara::log::Logger& log_{ara::log::CreateLogger("TEST",
        "Test",
        ara::log::LogLevel::kVerbose)};  // may be used by others, should be created (one of) first
    const ara::core::String sourcePath_ = "/value_1/value_2";
    const ara::core::String destinationPath_ = "/target/parent/dir";
    ara::core::String destinationParentPath_;

    std::unique_ptr<SoftwareCluster> softwareCluster_;
    std::unique_ptr<SoftwarePackageManifest> manifest_;
    std::unique_ptr<SoftwarePackage> softwarePackage_;
    ara::core::String shortName_;
    ara::core::String version_;
    ara::core::String extractionPath_;
    ActionType action_;
    ResultType resultType_;
    GetHistoryType snapshot_;

    void SetUp()
    {
        ara::core::Map<ara::core::String, ara::core::String> files;
        manifest_ = createSwpManifest(ActionType::kInstall, "", files, "shortName");
        SoftwareClusterManifest temp_("category",
            "changes",
            "license",
            libs::Version("0.5.0"),
            "swclShortName",
            "uuid",
            "uri",
            "vendorID",
            libs::Version("1.0.0"),
            "typeApproval",
            {"dependentSoftwareClusterA", "dependentSoftwareClusterB", "dependentSoftwareClusterC"},
            {"UpdatableApplicationFG"},
            {},
            "vendorSignature");
        softwareCluster_ = std::make_unique<SoftwareCluster>(temp_, "");

        destinationParentPath_ = destinationPath_.substr(0, destinationPath_.find_last_of("/"));

        softwarePackage_ = std::make_unique<SoftwarePackageMock>(*manifest_, sourcePath_, *softwareCluster_);
        /// TODO: clarify the access to the SoftwarePackageMock
        shortName_ = softwarePackage_->softwareCluster_.swclManifest_.shortName_;
        version_ = softwarePackage_->softwareCluster_.swclManifest_.version_.ToString();
        extractionPath_ = softwarePackage_->path_;
        action_ = manifest_->actionType_;
        resultType_ = ResultType::kActivated;
        snapshot_ = GetHistoryType{0, shortName_, version_, action_, resultType_, 0};
    }

    void TearDown()
    { }
};

TEST_F(InstallActionTestFixture, ExecuteSuccessfullCreatedDirectory)
{
    EXPECT_CALL(fs_, CreateDirectory(destinationParentPath_)).WillOnce(Return(true));
    EXPECT_CALL(fs_, CopyDirectory(sourcePath_, destinationPath_)).WillOnce(Return(ara::core::Result<void>()));

    using namespace std::string_literals;
    const ara::core::Vector<ara::core::String> array{"A"s, "B"s, "C"s, destinationPath_, "X"s, "Y"s, "Z"s};
    EXPECT_CALL(fs_, GetSubdirectories(ara::core::String("/target/parent/dir"))).WillOnce(Return(array));

    auto jsonHelperPtr = std::make_unique<JsonHelperMock>();
    auto& jsonHelperRef = *jsonHelperPtr;
    EXPECT_CALL(jsonHelperRef, appendItemsToProcesses(_, _, _, _, _)).WillOnce(Return(true));

    EXPECT_CALL(fs_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    InstallAction action(fs_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::move(jsonHelperPtr));

    const auto result = action.Execute({});

    ASSERT_THAT(result.HasValue(), true);
}

TEST_F(InstallActionTestFixture, ExecuteSuccessfullDirectoryExists)
{
    EXPECT_CALL(fs_, CreateDirectory(destinationParentPath_)).WillOnce(Return(false));
    EXPECT_CALL(fs_, DoesDirectoryExist(destinationParentPath_)).WillOnce(Return(true));
    EXPECT_CALL(fs_, CopyDirectory(sourcePath_, destinationPath_)).WillOnce(Return(ara::core::Result<void>()));

    using namespace std::string_literals;
    const ara::core::Vector<ara::core::String> array{"A"s, "B"s, "C"s, destinationPath_, "X"s, "Y"s, "Z"s};
    EXPECT_CALL(fs_, GetSubdirectories(ara::core::String("/target/parent/dir"))).WillOnce(Return(array));

    auto jsonHelperPtr = std::make_unique<JsonHelperMock>();
    auto& jsonHelperRef = *jsonHelperPtr;
    EXPECT_CALL(jsonHelperRef, appendItemsToProcesses(_, _, _, _, _)).WillOnce(Return(true));

    EXPECT_CALL(fs_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    InstallAction action(fs_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::move(jsonHelperPtr));

    const auto result = action.Execute({});

    EXPECT_TRUE(result.HasValue());
}

TEST_F(InstallActionTestFixture, ExecuteFailedToMove)
{
    EXPECT_CALL(fs_, CreateDirectory(destinationParentPath_)).WillOnce(Return(false));
    EXPECT_CALL(fs_, DoesDirectoryExist(destinationParentPath_)).WillOnce(Return(true));
    EXPECT_CALL(fs_, CopyDirectory(sourcePath_, destinationPath_))
        .WillOnce(Return(
            ara::core::Result<void>::FromError({UcmErrorsErrc::kServiceBusy})));  // some arbitrary error code

    auto jsonHelperPtr = std::make_unique<JsonHelperMock>();
    // auto& jsonHelperRef = *jsonHelperPtr;
    // EXPECT_CALL(jsonHelperRef, appendItemsToProcesses(_, _, _, _, _)).WillOnce(Return(true));

    EXPECT_CALL(fs_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    InstallAction action(fs_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::move(jsonHelperPtr));

    const auto result = action.Execute({});

    ASSERT_FALSE(result.HasValue());
}

TEST_F(InstallActionTestFixture, RevertFailedNotAllowed)
{
    auto jsonHelperPtr = std::make_unique<JsonHelperMock>();
    // auto& jsonHelperRef = *jsonHelperPtr;
    // EXPECT_CALL(jsonHelperRef, appendItemsToProcesses(_, _, _, _, _)).WillOnce(Return(true));

    EXPECT_CALL(fs_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    InstallAction action(fs_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::move(jsonHelperPtr));

    const auto result = action.RevertChanges();

    ASSERT_FALSE(result.HasValue());
}

TEST_F(InstallActionTestFixture, RevertFailedCannotRemoveDirectory)
{
    auto jsonHelperPtr = std::make_unique<JsonHelperMock>();
    // auto& jsonHelperRef = *jsonHelperPtr;
    // EXPECT_CALL(jsonHelperRef, appendItemsToProcesses(_, _, _, _, _)).WillOnce(Return(true));

    EXPECT_CALL(fs_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    InstallAction action(fs_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::move(jsonHelperPtr));

    action.allowCommitOrRevert_ = true;

    EXPECT_CALL(fs_, RemoveDirectory(destinationPath_))
        .WillOnce(Return(ara::core::Result<void>::FromError({ara::ucm::libs::UcmFilesystemErrc::kRemoveDirectory})));

    const auto result = action.RevertChanges();

    ASSERT_FALSE(result.HasValue());
}

TEST_F(InstallActionTestFixture, RevertSucceeded)
{
    auto jsonHelperPtr = std::make_unique<JsonHelperMock>();
    // auto& jsonHelperRef = *jsonHelperPtr;
    // EXPECT_CALL(jsonHelperRef, appendItemsToProcesses(_, _, _, _, _)).WillOnce(Return(true));

    EXPECT_CALL(fs_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    InstallAction action(fs_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::move(jsonHelperPtr));

    action.allowCommitOrRevert_ = true;

    EXPECT_CALL(fs_, RemoveDirectory(destinationPath_)).WillOnce(Return(ara::core::Result<void>()));

    const auto result = action.RevertChanges();

    EXPECT_TRUE(result.HasValue());
    ASSERT_FALSE(action.allowCommitOrRevert_);
    ASSERT_EQ(action.snapshot_.Resolution, ResultType::kActivatedAndRolledBack);
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
