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

#include "storage/filesystem_swcl_manager.h"
#include "parsing/software_package.h"
#include "test_helper.h"
#include "extraction/filesystem.h"

#include "ara/core/string.h"
#include "ara/core/map.h"

#include "executors/executor_of_activate.h"  // ExecutorOfActivate
#include "executors/executor_of_cleanup.h"  // ExecutorOfCleanup
#include "executors/executor_of_process_sw_package.h"  // ExecutorOfProcessSwPackage
#include "executors/executor_of_rollback.h"  // ExecutorOfRollback
#include "executors/executor_of_verify.h"  // ExecutorOfVerify
#include "fsm/fsm_manager.h"  // FsmManager

using boost::property_tree::ptree;
using boost::property_tree::write_json;

using ::testing::Return;
using ::testing::Eq;
using ::testing::StrictMock;
using ::testing::SetArgReferee;
using ::testing::DoAll;
using ::testing::InSequence;

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class FilesystemSWCLManagerTestFixture : public ::testing::Test
{

public:
    StrictMock<libs::FilesystemMock> fsMock_;  // may be used by others, should be created (one of) first
    ara::log::Logger& log_{ara::log::CreateLogger("TEST",
        "Test",
        ara::log::LogLevel::kVerbose)};  // may be used by others, should be created (one of) first
    std::unique_ptr<FileSystemSWCLManager> swclManagerToTest_;
    std::unique_ptr<SoftwareCluster> swcl1_;
    std::unique_ptr<SoftwareCluster> swcl2_;
    std::unique_ptr<SoftwareCluster> swcl3_;
    std::unique_ptr<SoftwareCluster> swcl4_;
    std::unique_ptr<SoftwarePackageManifest> swPackageManifest1_;
    std::unique_ptr<SoftwarePackageManifest> swPackageManifest2_;
    std::unique_ptr<SoftwarePackageManifest> swPackageManifest3_;
    StrictMock<SoftwareClusterManifestParserMock> swclParserMock_;

    const ara::core::Vector<ara::core::String> files_{"SWCL_MANIFEST_PATH_1",
        "SWCL_MANIFEST_PATH_2",
        "SWCL_MANIFEST_PATH_3"};

    void SetUp()
    {
        swclManagerToTest_
            = std::make_unique<FileSystemSWCLManager>(ara::core::String(libs::kTestWorkingDirUcm + "/HISTORYtest.json"),
                libs::kSwclDir,
                libs::kTestTemporaryDir,
                ara::core::String(""),
                fsMock_,
                swclParserMock_);

        ara::core::Map<ara::core::String, ara::core::String> files;
        // Install SWCL_D 1.5.0 - depends on SWCL_A
        swPackageManifest1_ = createSwpManifest(ActionType::kInstall, "reboot", files, "SWCL_D");
        SoftwareClusterManifest temp_1("category",
            "changes",
            "license",
            libs::Version("1.0.0"),
            "SWCL_D",
            "uuid",
            "uri",
            "vendorID",
            libs::Version("1.5.0"),
            "typeApproval",
            {"SWCL_A"},
            {"UpdatableApplicationFG"},
            {},
            "vendorSignature");
        swcl1_ = std::make_unique<SoftwareCluster>(temp_1, "");

        // Remove SWCL_B 2.5.0
        swPackageManifest2_ = createSwpManifest(ActionType::kRemove, "", files, "SWCL_D");
        SoftwareClusterManifest temp_2("category",
            "changes",
            "license",
            libs::Version("1.0.0"),
            "SWCL_B",
            "uuid",
            "uri",
            "vendorID",
            libs::Version("2.5.0"),
            "typeApproval",
            {},
            {"UpdatableApplicationFG"},
            {},
            "vendorSignature");
        swcl2_ = std::make_unique<SoftwareCluster>(temp_2, "");
        // Update SWCL_C 2.5.0 depends on E
        swPackageManifest3_ = createSwpManifest(ActionType::kUpdate, "", files, "SWCL_D");
        SoftwareClusterManifest temp_3("category",
            "changes",
            "license",
            libs::Version("1.0.0"),
            "SWCL_C",
            "uuid",
            "uri",
            "vendorID",
            libs::Version("2.5.0"),
            "typeApproval",
            {"SWCL_E"},
            {"UpdatableApplicationFG"},
            {},
            "vendorSignature");
        swcl3_ = std::make_unique<SoftwareCluster>(temp_3, "");

        SoftwareClusterManifest temp_4("category",
            "changes",
            "license",
            libs::Version("1.0.0"),
            "SWCL_A",
            "uuid",
            "uri",
            "vendorID",
            libs::Version("1.0.2"),
            "typeApproval",
            {"dependentSoftwareClusterA", "dependentSoftwareClusterB", "dependentSoftwareClusterC"},
            {"UpdatableApplicationFG"},
            {},
            "vendorSignature");
        swcl4_ = std::make_unique<SoftwareCluster>(temp_4, "");
    }

    void ProcessPackage()
    {
        const ara::core::String source_dir = libs::kTestOptPath + "-source";
        SoftwarePackageMock swPackage1(
            *swPackageManifest1_, source_dir, *swcl1_);  // Install SWCL_D - depends on SWCL_A
        SoftwarePackageMock swPackage2(*swPackageManifest2_, source_dir, *swcl2_);  // Remove SWCL_B

        swclManagerToTest_->AddSWCLChangeInfo(swPackage1);
        swclManagerToTest_->AddSWCLChangeInfo(swPackage2);
    }
};

TEST_F(FilesystemSWCLManagerTestFixture, AddSWCLChangeInfo)
{
    const ara::core::String source_dir = libs::kTestOptPath + "-source";
    SoftwarePackageMock swPackage1(*swPackageManifest1_, source_dir, *swcl1_);
    SoftwarePackageMock swPackage2(*swPackageManifest2_, source_dir, *swcl2_);

    swclManagerToTest_->AddSWCLChangeInfo(swPackage1);
    swclManagerToTest_->AddSWCLChangeInfo(swPackage2);

    auto result = swclManagerToTest_->swclChangeInfo_;

    EXPECT_EQ(result.size(), 2);

    EXPECT_EQ(result[0].Name, "SWCL_D");
    EXPECT_EQ(result[0].Version, "1.5.0");
    EXPECT_EQ(result[0].State, SwClusterStateType::kAdded);

    EXPECT_EQ(result[1].Name, "SWCL_B");
    EXPECT_EQ(result[1].Version, "2.5.0");
    EXPECT_EQ(result[1].State, SwClusterStateType::kRemoved);

    swclManagerToTest_->ResetSWCLChangeInfo();

    result = swclManagerToTest_->swclChangeInfo_;

    EXPECT_EQ(result.size(), 0);
}

TEST_F(FilesystemSWCLManagerTestFixture, IsSWCLOldVersionTrue)
{
    const auto historyPath = ara::core::String(libs::kTestWorkingDirUcm + "/HISTORYtest2.json");
    const FileSystemSWCLManager manager(
        historyPath, libs::kSwclDir, libs::kTestTemporaryDir, ara::core::String(""), fsMock_, swclParserMock_);

    SoftwareClusterManifest temp_4_newer("category",
        "changes",
        "license",
        libs::Version("2.0.0"),
        "SWCL_A",
        "uuid",
        "uri",
        "vendorID",
        libs::Version("2.0.2"),
        "typeApproval",
        {"dependentSoftwareClusterA", "dependentSoftwareClusterB", "dependentSoftwareClusterC"},
        {"UpdatableApplicationFG"},
        {},
        "vendorSignature");

    {
        InSequence seq;
        EXPECT_CALL(fsMock_, ReadFromFile(_, _)).Times(1).WillOnce(Return(true));
        EXPECT_CALL(fsMock_, GetFilesRecursive({libs::kSwclDir})).Times(1).WillOnce(Return(files_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).Times(1).WillOnce(Return(temp_4_newer));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).Times(1).WillOnce(Return(temp_4_newer));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).Times(1).WillOnce(Return(temp_4_newer));
    }
    EXPECT_TRUE(manager.IsSWCLOldVersion(*swcl4_).Value());
}

TEST_F(FilesystemSWCLManagerTestFixture, IsSWCLOldVersionFalse)
{
    const FileSystemSWCLManager manager(ara::core::String(libs::kTestWorkingDirUcm + "/HISTORYtest2.json"),
        libs::kSwclDir,
        libs::kTestTemporaryDir,
        ara::core::String(""),
        fsMock_,
        swclParserMock_);

    {
        InSequence seq;
        EXPECT_CALL(fsMock_, ReadFromFile(_, _)).WillOnce(Return(true));
        EXPECT_CALL(fsMock_, GetFilesRecursive({libs::kSwclDir})).WillOnce(Return(files_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl1_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl2_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl3_->swclManifest_));
    }
    EXPECT_FALSE(manager.IsSWCLOldVersion(*swcl4_).Value());
}

TEST_F(FilesystemSWCLManagerTestFixture, IndexActionsAndSWCLs)
{
    auto newFiles = files_;
    newFiles.emplace_back("SWCL_MANIFEST_PATH_4");

    {
        InSequence seq;
        EXPECT_CALL(fsMock_, GetFilesRecursive({libs::kSwclDir})).WillOnce(Return(newFiles));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl1_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl2_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl3_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl4_->swclManifest_));
    }

    ProcessPackage();
    const auto result
        = swclManagerToTest_->IndexActionsAndSWCLs();  // SWCL_A: present, SWCL_B: remove, SWCL_C: present, SWCL_D: add
    EXPECT_TRUE(result.HasValue());
    EXPECT_EQ(result.Value().size(), 4);
}

TEST_F(FilesystemSWCLManagerTestFixture, GetSwclsWhichWillExistAfterActivation)
{
    auto newFiles = files_;
    newFiles.emplace_back("SWCL_MANIFEST_PATH_4");

    {
        InSequence seq;
        EXPECT_CALL(fsMock_, GetFilesRecursive({libs::kSwclDir})).WillOnce(Return(newFiles));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl1_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl2_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl3_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl4_->swclManifest_));
    }
    ProcessPackage();
    const auto swcls = swclManagerToTest_->GetSwclsWhichWillExistAfterActivation();  // SWCL_A, SWCL_C, SWCL_D
    EXPECT_EQ(swcls.size(), 3);
}

TEST_F(FilesystemSWCLManagerTestFixture, GetSwclsThatWillChangeAfterActivation)
{
    auto newFiles = files_;
    newFiles.emplace_back("SWCL_MANIFEST_PATH_4");

    {
        InSequence seq;
        EXPECT_CALL(fsMock_, GetFilesRecursive({libs::kSwclDir})).WillOnce(Return(newFiles));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl1_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl2_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl3_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl4_->swclManifest_));
    }
    ProcessPackage();
    const auto swcls = swclManagerToTest_->GetSwclsThatWillChangeAfterActivation();  // SWCL_B(remove), SWCL_D(install)
    EXPECT_EQ(swcls.size(), 2);
}

TEST_F(FilesystemSWCLManagerTestFixture, GetMissingDependenciesSuccess)
{
    const SoftwareClusterManifest manifest("category",
        "changes",
        "license",
        libs::Version("1.0.0"),
        "SWCL_A",
        "uuid",
        "uri",
        "vendorID",
        libs::Version("1.0.2"),
        "typeApproval",
        {},
        {"UpdatableApplicationFG"},
        {},
        "vendorSignature");

    {
        InSequence seq;
        EXPECT_CALL(fsMock_, GetFilesRecursive({libs::kSwclDir})).WillOnce(Return(files_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl1_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl2_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(manifest));
    }
    ProcessPackage();
    const auto result = swclManagerToTest_->GetMissingDependencies();  // SWCL_D(add) depends on SWCL_A(present)
    EXPECT_TRUE(result.empty());
}

TEST_F(FilesystemSWCLManagerTestFixture, GetMissingDependenciesFailure)
{
    const SoftwareClusterManifest manifest("category",
        "changes",
        "license",
        libs::Version("1.0.0"),
        "SWCL_A",
        "uuid",
        "uri",
        "vendorID",
        libs::Version("1.0.2"),
        "typeApproval",
        {},
        {"UpdatableApplicationFG"},
        {},
        "vendorSignature");

    auto newFiles = files_;
    newFiles.emplace_back("SWCL_MANIFEST_PATH_4");

    {
        InSequence seq;
        EXPECT_CALL(fsMock_, GetFilesRecursive({libs::kSwclDir})).WillOnce(Return(newFiles));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl1_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl2_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(swcl3_->swclManifest_));
        EXPECT_CALL(swclParserMock_, ParseFromFile(_, _)).WillOnce(Return(manifest));
    }
    ProcessPackage();
    const auto result = swclManagerToTest_->GetMissingDependencies();
    EXPECT_EQ(result.size(), 1);
    EXPECT_EQ(result[0], "SWCL_E");
}

struct PackageManagerImplStub : public PackageManagerImpl
{
    PackageManagerImplStub(std::unique_ptr<FileSystemSWCLManager> testSwclManager,
        std::unique_ptr<SoftwarePackageManager> testSwpManager)
        : PackageManagerImpl({libs::Version("1.0.0"), ara::core::String(""), ara::core::String("")},
            std::move(testSwclManager),
            std::move(testSwpManager),
            nullptr,
            nullptr,
            nullptr,
            nullptr,
            nullptr,
            nullptr,
            nullptr)
    { }
};

TEST_F(FilesystemSWCLManagerTestFixture, GetSWPKGManifestsForActivation)
{
    const ara::core::String source_dir = libs::kTestOptPath + "-source";
    const auto softwarePackage = std::make_unique<SoftwarePackageMock>(*swPackageManifest1_, source_dir, *swcl1_);

    EXPECT_CALL(fsMock_, DoesFileExist({"/new_"})).WillOnce(Return(true));

    auto action = std::make_unique<InstallAction>(fsMock_,
        libs::kSwclDir + "/swcl_d",
        softwarePackage->path_,
        softwarePackage->swpManifest_,
        GetHistoryType{0,
            softwarePackage->softwareCluster_.swclManifest_.shortName_,
            softwarePackage->softwareCluster_.swclManifest_.version_.ToString(),
            softwarePackage->swpManifest_.actionType_,
            ResultType::kActivated,
            0},
        ara::core::String(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());

    std::unique_ptr<SoftwarePackageManager> swpManagerForImplTest
        = std::make_unique<SoftwarePackageManagerStub>(fsMock_);
    PackageManagerImplStub testImpl(std::move(swclManagerToTest_), std::move(swpManagerForImplTest));

    // no multithreading, no lock needed
    testImpl.actions_.emplace_back(std::move(action));

    const auto result = testImpl.SWCLManager_->GetSWPKGManifestsForActivation();
    EXPECT_EQ(result.size(), 1);
    ASSERT_EQ(result[0].activationAction_, "reboot");
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
