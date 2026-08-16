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
using ::testing::ByMove;

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class ExecutorOfRollbackTest : public testing::TestWithParam<PackageManagerStatusType>
{
public:
    ExecutorOfRollbackTest()
        : swclManager_{std::make_unique<StrictMock<FileSystemSWCLManagerStub>>("/var/lib/apd_ucm",
            fsMock_,
            swclParserMock_)}
        , swpManager_{std::make_unique<StrictMock<SoftwarePackageManagerStub>>(fsMock_)}

        , executorOfActivate_{std::make_unique<StrictMock<ExecutorOfActivateMock>>()}
        , executorOfCleanup_{std::make_unique<StrictMock<ExecutorOfCleanupMock>>()}
        , executorOfProcessSwPackage_{std::make_unique<StrictMock<ExecutorOfProcessSwPackageMock>>()}
        , executorOfRollback_{std::make_unique<ExecutorOfRollback>()}
        , executorOfVerify_{std::make_unique<StrictMock<ExecutorOfVerifyMock>>()}

        , currentStatusKVS_(std::make_shared<CurrentStatusKvs>())

        , smService_(std::make_unique<StrictMock<UpdateRequestServiceMock>>())
    { }

    void createFsm(PackageManagerStatusType status)
    {
        helperFsm_ = std::make_unique<FsmManager>(
            fsMock_,
            [&](const PackageManagerStatusType& innerStatus) { collectedStatuses_.emplace_back(innerStatus); },
            *currentStatusKVS_,
            status,
            FinalActionType::Commit,
            *swclManager_,
            *swpManager_,

            *executorOfActivate_,
            *executorOfCleanup_,
            *executorOfProcessSwPackage_,
            *executorOfRollback_,
            *executorOfVerify_,

            *smService_);
        // EXPECT_THAT(collectedStatuses_,
        // ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{GetParam()}));
    }

    void SetUp()
    { }

    libs::FilesystemMock fsMock_;
    ara::log::Logger& log_{ara::log::CreateLogger("TEST", "Test", ara::log::LogLevel::kVerbose)};

    // helperFsm_ accesses the collectedStatuses_ in a constructor via provided lambda and if collectedStatuses_ is
    // created after helperFsm_, the lambda accesses random memory and crashes.
    ara::core::Vector<PackageManagerStatusType> collectedStatuses_;

    std::unique_ptr<StrictMock<FileSystemSWCLManagerStub>> swclManager_;
    std::unique_ptr<StrictMock<SoftwarePackageManagerStub>> swpManager_;

    // all these are needed to init the FSM
    std::unique_ptr<StrictMock<ExecutorOfActivateMock>> executorOfActivate_;
    std::unique_ptr<StrictMock<ExecutorOfCleanupMock>> executorOfCleanup_;
    std::unique_ptr<StrictMock<ExecutorOfProcessSwPackageMock>> executorOfProcessSwPackage_;
    std::unique_ptr<ExecutorOfRollback> executorOfRollback_;
    std::unique_ptr<StrictMock<ExecutorOfVerifyMock>> executorOfVerify_;

    std::shared_ptr<CurrentStatusKvs> currentStatusKVS_;

    std::unique_ptr<StrictMock<UpdateRequestServiceMock>> smService_;

    std::unique_ptr<FsmManager> helperFsm_;
    std::unique_ptr<SoftwareCluster> swcl_;
    StrictMock<SoftwareClusterManifestParserMock> swclParserMock_;
};

TEST_P(ExecutorOfRollbackTest, RollbackIsNotAllowed)
{
    // TODO: this set of generated tests is actually testing the FSM, not of the executor
    // But the FSM is not mocked therefore at least the test is correct

    createFsm(GetParam());

    auto future = helperFsm_->Rollback();  // <-- testing the FSM functionality
    future.wait();

    EXPECT_TRUE(future.GetResult().CheckError(UcmErrorsErrc::kOperationNotPermitted));
    EXPECT_THAT(collectedStatuses_, ::testing::ContainerEq(std::vector<PackageManagerStatusType>{GetParam()}));
}

INSTANTIATE_TEST_CASE_P(  // StatesWhereRollbackIsNotAllowed,
    Generated,
    ExecutorOfRollbackTest,
    testing::Values(PackageManagerStatusType::kIdle,
        PackageManagerStatusType::kReady,
        PackageManagerStatusType::kProcessing,
        PackageManagerStatusType::kActivating,
        PackageManagerStatusType::kRollingBack,
        PackageManagerStatusType::kRolledBack,
        PackageManagerStatusType::kCleaningUp));

TEST_F(ExecutorOfRollbackTest, SmPrepareRollback_Success)
{
    SoftwareCluster testSwcl(SoftwareClusterManifest("category",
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
                                 "vendorSignature"),
        "");

    const ara::core::Vector<SoftwareCluster> clusters{testSwcl};

    EXPECT_CALL(*swclManager_, GetSwclsThatWillChangeAfterActivation()).WillOnce(Return(clusters));

    ara::core::Promise<void> promise;
    promise.set_value();
    EXPECT_CALL(*smService_, PrepareRollback(_)).WillOnce(Return(ByMove(std::move(promise.get_future()))));

    const auto result = executorOfRollback_->SmPrepareRollback(*swclManager_, *smService_, log_);
    EXPECT_TRUE(result);
}

TEST_F(ExecutorOfRollbackTest, SmPrepareRollback_Failure)
{
    SoftwareCluster testSwcl(SoftwareClusterManifest("category",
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
                                 "vendorSignature"),
        "");

    const ara::core::Vector<SoftwareCluster> clusters{testSwcl};

    EXPECT_CALL(*swclManager_, GetSwclsThatWillChangeAfterActivation()).WillOnce(Return(clusters));

    ara::core::Promise<void> promise;
    promise.SetError(ara::sm::StateManagementErrorsErrc::kPrepareFailed);
    EXPECT_CALL(*smService_, PrepareRollback(_)).WillOnce(Return(ByMove(std::move(promise.get_future()))));

    const auto result = executorOfRollback_->SmPrepareRollback(*swclManager_, *smService_, log_);
    ASSERT_FALSE(result);
}

TEST_F(ExecutorOfRollbackTest, SmResetMachine_Success)
{
    ara::core::Promise<void> promise;
    promise.set_value();
    EXPECT_CALL(*smService_, ResetMachine()).WillOnce(Return(ByMove(std::move(promise.get_future()))));

    const auto result = executorOfRollback_->SmResetMachine(true, *smService_, log_);
    EXPECT_TRUE(result);
}

TEST_F(ExecutorOfRollbackTest, SmResetMachine_Failure)
{
    ara::core::Promise<void> promise;
    promise.SetError(ara::sm::StateManagementErrorsErrc::kPrepareFailed);  //  exact error code does not matter
    EXPECT_CALL(*smService_, ResetMachine()).WillOnce(Return(ByMove(std::move(promise.get_future()))));

    const auto result = executorOfRollback_->SmResetMachine(true, *smService_, log_);
    ASSERT_FALSE(result);
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
