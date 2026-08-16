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

#include "storage/remove_action.h"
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
using namespace std::string_literals;

class RemoveActionTestFixture : public ::testing::Test
{

public:
    libs::FilesystemMock fsMock_;  // may be used by others, should be created (one of) first
    ara::log::Logger& log_{ara::log::CreateLogger("TEST",
        "Test",
        ara::log::LogLevel::kVerbose)};  // may be used by others, should be created (one of) first
    const ara::core::String sourcePath_ = "/value_1/value_2";
    const ara::core::String destinationPath_ = "/target/parent/dir";
    ara::core::String destinationParentPath_;

    std::unique_ptr<SoftwareCluster> softwareCluster_;
    std::unique_ptr<SoftwarePackageManifest> manifest_;
    std::unique_ptr<SoftwarePackage> softwarePackageMock_;
    ara::core::String shortName_;
    ara::core::String version_;
    ara::core::String extractionPath_;
    ActionType action_;
    ResultType resultType_;
    GetHistoryType snapshot_;

    void SetUp()
    {
        ara::core::Map<ara::core::String, ara::core::String> files;
        manifest_ = createSwpManifest(ActionType::kRemove, "", files, "shortName");
        SoftwareClusterManifest temp_("category",
            "changes",
            "license",
            libs::Version("0.5.0"),
            "shortName",
            "uuid",
            "uri",
            "vendorID",
            libs::Version("1.0.0"),
            "typeApproval",
            {"dependentSoftwareClusterA", "dependentSoftwareClusterB", "dependentSoftwareClusterC"},
            {"UpdatableApplicationFG"},
            {},
            "vendorSignature");
        softwareCluster_ = std::make_unique<SoftwareCluster>(temp_, destinationPath_ + "/manifestPath");

        destinationParentPath_ = destinationPath_.substr(0, destinationPath_.find_last_of("/"));

        softwarePackageMock_ = std::make_unique<SoftwarePackageMock>(*manifest_, sourcePath_, *softwareCluster_);
        /// TODO: clarify the access to the SoftwarePackageMock
        shortName_ = softwarePackageMock_->softwareCluster_.swclManifest_.shortName_;
        version_ = softwarePackageMock_->softwareCluster_.swclManifest_.version_.ToString();
        extractionPath_ = softwarePackageMock_->path_;
        action_ = manifest_->actionType_;
        resultType_ = ResultType::kActivated;
        snapshot_ = GetHistoryType{0, shortName_, version_, action_, resultType_, 0};
    }

    void TearDown()
    { }
};

TEST_F(RemoveActionTestFixture, ExecuteSuccessfull)
{
    auto jsonHelperPtr = std::make_unique<JsonHelperMock>();
    auto& jsonHelperRef = *jsonHelperPtr;

    EXPECT_CALL(fsMock_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    // test creation
    RemoveAction action(fsMock_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::move(jsonHelperPtr));
    ASSERT_EQ(action.snapshot_.Resolution, resultType_);
    ASSERT_FALSE(action.allowCommitOrRevert_);

    // test execution
    EXPECT_CALL(fsMock_, DoesDirectoryExist(destinationParentPath_)).WillOnce(Return(true));
    EXPECT_CALL(jsonHelperRef, removeAllElementsStartingWithPrefix(_, _, _, _, _)).WillOnce(Return(true));
    const auto result = action.Execute({*softwareCluster_});
    ASSERT_EQ(action.snapshot_.Resolution, ResultType::kActivated);
    ASSERT_THAT(result.HasValue(), true);
    EXPECT_TRUE(action.allowCommitOrRevert_);
}

TEST_F(RemoveActionTestFixture, ExecuteFailed)
{
    EXPECT_CALL(fsMock_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    RemoveAction action(fsMock_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());

    // test execution
    EXPECT_CALL(fsMock_, DoesDirectoryExist(destinationParentPath_)).WillOnce(Return(false));
    const auto result = action.Execute({*softwareCluster_});
    ASSERT_THAT(result.HasValue(), false);
    ASSERT_FALSE(action.allowCommitOrRevert_);
}

TEST_F(RemoveActionTestFixture, RevertIsNotAllowed)
{
    EXPECT_CALL(fsMock_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    RemoveAction action(fsMock_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());

    // test the "revert"
    const auto result = action.RevertChanges();
    ASSERT_FALSE(result.HasValue());
}

TEST_F(RemoveActionTestFixture, RevertCannotRemoveDirectory)
{
    EXPECT_CALL(fsMock_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    RemoveAction action(fsMock_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());
    action.allowCommitOrRevert_ = true;

    // test the "revert"
    EXPECT_CALL(fsMock_, RemoveDirectory(extractionPath_))
        .WillOnce(Return(ara::core::Result<void>::FromError({ara::ucm::libs::UcmFilesystemErrc::kRemoveDirectory})));
    const auto result = action.RevertChanges();
    ASSERT_FALSE(result.HasValue());
}

TEST_F(RemoveActionTestFixture, RevertSuccessfull)
{
    EXPECT_CALL(fsMock_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    RemoveAction action(fsMock_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());
    action.allowCommitOrRevert_ = true;

    // test the "revert"
    EXPECT_CALL(fsMock_, RemoveDirectory(extractionPath_)).WillOnce(Return(ara::core::Result<void>()));
    const auto result = action.RevertChanges();
    EXPECT_TRUE(result.HasValue());
    ASSERT_EQ(action.snapshot_.Resolution, ResultType::kActivatedAndRolledBack);
    ASSERT_FALSE(action.allowCommitOrRevert_);
}

TEST_F(RemoveActionTestFixture, CommitIsNotAllowed)
{
    EXPECT_CALL(fsMock_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    RemoveAction action(fsMock_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());

    // test the "commit"
    const auto result = action.CommitChanges();
    ASSERT_FALSE(result.HasValue());
}

TEST_F(RemoveActionTestFixture, CommitCannotRemoveParentDirectory)
{
    EXPECT_CALL(fsMock_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    RemoveAction action(fsMock_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());
    action.allowCommitOrRevert_ = true;
    action.pathToPreviousSwclToRemove_ = "/target/parent/child";

    // test the "commit"
    EXPECT_CALL(fsMock_, RemoveDirectory(ara::core::String("/target/parent/child")))
        .WillOnce(Return(ara::core::Result<void>()));
    EXPECT_CALL(fsMock_, GetSubdirectories(ara::core::String("/target/parent")))
        .WillOnce(Return(ara::core::Vector<ara::core::String>()));
    EXPECT_CALL(fsMock_, RemoveDirectory(destinationParentPath_))
        .WillOnce(Return(ara::core::Result<void>::FromError({ara::ucm::libs::UcmFilesystemErrc::kRemoveDirectory})));
    const auto result = action.CommitChanges();
    ASSERT_FALSE(result.HasValue());
}

TEST_F(RemoveActionTestFixture, CommitCannotRemoveExtractionDirectory)
{
    EXPECT_CALL(fsMock_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    RemoveAction action(fsMock_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());
    action.allowCommitOrRevert_ = true;
    action.pathToPreviousSwclToRemove_ = "/target/parent/child";

    // test the "commit"
    EXPECT_CALL(fsMock_, RemoveDirectory(ara::core::String("/target/parent/child")))
        .WillOnce(Return(ara::core::Result<void>()));
    EXPECT_CALL(fsMock_, GetSubdirectories(ara::core::String("/target/parent")))
        .WillOnce(Return(ara::core::Vector<ara::core::String>()));
    EXPECT_CALL(fsMock_, RemoveDirectory(ara::core::String("/target/parent")))
        .WillOnce(Return(ara::core::Result<void>()));
    EXPECT_CALL(fsMock_, RemoveDirectory(extractionPath_))
        .WillOnce(Return(ara::core::Result<void>::FromError({ara::ucm::libs::UcmFilesystemErrc::kRemoveDirectory})));
    const auto result = action.CommitChanges();
    ASSERT_FALSE(result.HasValue());
}

TEST_F(RemoveActionTestFixture, CommitSuccessfull)
{
    EXPECT_CALL(fsMock_, DoesFileExist({"/new_"})).WillOnce(Return(true));
    RemoveAction action(fsMock_,
        destinationPath_,
        extractionPath_,
        *manifest_,
        snapshot_,
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());
    action.allowCommitOrRevert_ = true;
    action.pathToPreviousSwclToRemove_ = "/target/parent/child";

    // test the "commit"
    EXPECT_CALL(fsMock_, RemoveDirectory(ara::core::String("/target/parent/child")))
        .WillOnce(Return(ara::core::Result<void>()));
    EXPECT_CALL(fsMock_, GetSubdirectories(ara::core::String("/target/parent")))
        .WillOnce(Return(ara::core::Vector<ara::core::String>()));
    EXPECT_CALL(fsMock_, RemoveDirectory(ara::core::String("/target/parent")))
        .WillOnce(Return(ara::core::Result<void>()));
    EXPECT_CALL(fsMock_, RemoveDirectory(extractionPath_)).WillOnce(Return(ara::core::Result<void>()));
    const auto result = action.CommitChanges();
    EXPECT_TRUE(result.HasValue());
    ASSERT_EQ(action.snapshot_.Resolution, ResultType::kActivated);
    ASSERT_FALSE(action.allowCommitOrRevert_);
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
