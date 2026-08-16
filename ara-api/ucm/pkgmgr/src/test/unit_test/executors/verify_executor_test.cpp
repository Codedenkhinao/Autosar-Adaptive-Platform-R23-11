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

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include "test_helper.h"

#include "fsm/fsm_manager.h"
#include "fsm/package_manager_idle_state.h"

#include "error_domain_statemanagementerrors.h"

using ::testing::Eq;
using ::testing::Ne;
using ::testing::_;
using ::testing::Return;
using ::testing::StrictMock;

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class ExecutorOfVerifyTest : public testing::Test
{
public:
    ExecutorOfVerifyTest()
        : swclManager_{std::make_unique<FileSystemSWCLManagerStub>("/var/lib/apd_ucm", fsMock_, swclParserMock_)}
        // string value is ignored
        , swpManager_{std::make_unique<SoftwarePackageManagerStub>(fsMock_)}

        , executorOfActivate_{std::make_unique<ExecutorOfActivateMock>()}
        , executorOfCleanup_{std::make_unique<ExecutorOfCleanupMock>()}
        , executorOfProcessSwPackage_{std::make_unique<ExecutorOfProcessSwPackageMock>()}
        , executorOfRollback_{std::make_unique<ExecutorOfRollbackMock>()}
        , executorOfVerify_{std::make_unique<ExecutorOfVerify>()}
        , currentStatusKVS_(std::make_shared<CurrentStatusKvs>())

        , smService_(std::make_unique<UpdateRequestServiceMock>())
    { }
    void createReadyFsm()
    {
        helperFsm_ = std::make_unique<FsmManager>(
            fsMock_,
            [&](const PackageManagerStatusType& innerStatus) { collectedStatuses_.emplace_back(innerStatus); },
            *currentStatusKVS_,
            PackageManagerStatusType::kReady,
            FinalActionType::Commit,
            *swclManager_,
            *swpManager_,

            *executorOfActivate_,
            *executorOfCleanup_,
            *executorOfProcessSwPackage_,
            *executorOfRollback_,
            *executorOfVerify_,

            *smService_);
    }

    void SetUp()
    {
        SoftwareClusterManifest temp_1("category",
            "changes",
            "license",
            libs::Version("1.0.0"),
            "SWCL_A",
            "uuid",
            "uri",
            "vendorID",
            libs::Version("1.5.0"),
            "typeApproval",
            {},
            {"UpdatableApplicationFG"},
            {},
            "vendorSignature");
        swcl_ = std::make_unique<SoftwareCluster>(temp_1, "");

        ara::core::Map<ara::core::String, ara::core::String> files;
        swpkg_manifest_reboot_ = createSwpManifest(ActionType::kInstall, "reboot", files, "SWCL_D");
        swpkg_manifest_not_reboot_ = createSwpManifest(ActionType::kInstall, "restartApplication", files, "SWCL_D");
    }

    libs::FilesystemMock fsMock_;  // may be used by others, should be created (one of) first
    ara::log::Logger& log_{ara::log::CreateLogger("TEST",
        "Test",
        ara::log::LogLevel::kVerbose)};  // may be used by others, should be created (one of) first
    // helperFsm_ accesses the collectedStatuses_ in a constructor via provided lambda and if collectedStatuses_ is
    // created after helperFsm_, the lambda accesses random memory and crashes.
    ara::core::Vector<PackageManagerStatusType> collectedStatuses_;

    std::unique_ptr<FileSystemSWCLManagerStub> swclManager_;
    std::unique_ptr<SoftwarePackageManagerStub> swpManager_;

    std::unique_ptr<ExecutorOfActivateMock> executorOfActivate_;
    std::unique_ptr<ExecutorOfCleanupMock> executorOfCleanup_;
    std::unique_ptr<ExecutorOfProcessSwPackageMock> executorOfProcessSwPackage_;
    std::unique_ptr<ExecutorOfRollbackMock> executorOfRollback_;
    std::unique_ptr<ExecutorOfVerify> executorOfVerify_;
    std::shared_ptr<CurrentStatusKvs> currentStatusKVS_;

    std::unique_ptr<UpdateRequestServiceMock> smService_;

    std::unique_ptr<FsmManager> helperFsm_;
    std::unique_ptr<SoftwareCluster> swcl_;
    std::unique_ptr<SoftwarePackageManifest> swpkg_manifest_reboot_;
    std::unique_ptr<SoftwarePackageManifest> swpkg_manifest_not_reboot_;
    StrictMock<SoftwareClusterManifestParserMock> swclParserMock_;
};

TEST_F(ExecutorOfVerifyTest, ResetMachine_VerificationFailed)
{
    ara::core::Promise<void> promise;
    promise.SetError(ara::sm::StateManagementErrorsErrc::kRejected);
    EXPECT_CALL(*smService_, ResetMachine()).WillOnce(Return(ByMove(std::move(promise.get_future()))));

    const auto result = executorOfVerify_->Verify(true, *swclManager_, *smService_, log_);

    EXPECT_TRUE(result.CheckError(UcmErrorsErrc::kVerificationFailed));
}

TEST_F(ExecutorOfVerifyTest, VerifyUpdate_VerificationFailed)
{
    ara::core::Promise<void> promise;
    promise.SetError(ara::sm::StateManagementErrorsErrc::kVerifyFailed);
    EXPECT_CALL(*smService_, VerifyUpdate(_)).WillRepeatedly(Return(ByMove(std::move(promise.get_future()))));
    EXPECT_CALL(*swclManager_, GetSwclsThatWillChangeAfterActivation())
        .WillOnce(Return(ara::core::Vector<SoftwareCluster>{*swcl_}));

    const auto result = executorOfVerify_->Verify(false, *swclManager_, *smService_, log_);

    EXPECT_TRUE(result.CheckError(UcmErrorsErrc::kVerificationFailed));
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
