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

#include <tuple>

#include "ara/ucm/packagemanagement_common.h"  // PackageManagerStatusType

#include "fsm/package_manager_cleaningup_state.h"  // FinalActionType

#include "fsm/package_manager_activated_state.h"
#include "fsm/package_manager_activating_state.h"
#include "fsm/package_manager_cleaningup_state.h"
#include "fsm/package_manager_idle_state.h"
#include "fsm/package_manager_processing_state.h"
#include "fsm/package_manager_ready_state.h"
#include "fsm/package_manager_rolledback_state.h"
#include "fsm/package_manager_rollingback_state.h"
#include "fsm/package_manager_verifying_state.h"

#include "fsm/fsm_manager.h"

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

class FsmManagerFixture
    : public testing::TestWithParam<  //
          std::tuple<PackageManagerStatusType,  // state where a call is received
              std::function<ara::core::Future<void>(FsmManager& fsm)>,  // external call to test
              UcmErrorsErrc  // expected error
              >>
{
public:
    FsmManagerFixture()
        : swclManager_{std::make_unique<FileSystemSWCLManagerStub>("/var/lib/apd_ucm", fsMock_, swclParserMock_)}
        // string value is ignored
        , swpManager_{std::make_unique<SoftwarePackageManagerStub>(fsMock_)}

        , executorOfActivate_{std::make_unique<ExecutorOfActivateMock>()}
        , executorOfCleanup_{std::make_unique<ExecutorOfCleanupMock>()}
        , executorOfProcessSwPackage_{std::make_unique<ExecutorOfProcessSwPackageMock>()}
        , executorOfRollback_{std::make_unique<ExecutorOfRollbackMock>()}
        , executorOfVerify_{std::make_unique<ExecutorOfVerifyMock>()}
        , currentStatusKVS_(std::make_shared<CurrentStatusKvs>())
        , smService_(std::make_unique<UpdateRequestServiceMock>())
    { }

    void createFsm(PackageManagerStatusType status)
    {
        fsm_ = std::make_unique<FsmManager>(
            fsMock_,
            [&](const PackageManagerStatusType& s) { collectedStatuses_.emplace_back(s); },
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
    }

    libs::FilesystemMock fsMock_;  // may be used by others, should be created (one of) first
    std::unique_ptr<FileSystemSWCLManagerStub> swclManager_;
    std::unique_ptr<SoftwarePackageManagerStub> swpManager_;

    StrictMock<SoftwareClusterManifestParserMock> swclParserMock_;
    std::unique_ptr<ExecutorOfActivateMock> executorOfActivate_;
    std::unique_ptr<ExecutorOfCleanupMock> executorOfCleanup_;
    std::unique_ptr<ExecutorOfProcessSwPackageMock> executorOfProcessSwPackage_;
    std::unique_ptr<ExecutorOfRollbackMock> executorOfRollback_;
    std::unique_ptr<ExecutorOfVerifyMock> executorOfVerify_;
    std::shared_ptr<CurrentStatusKvs> currentStatusKVS_;

    std::unique_ptr<UpdateRequestServiceMock> smService_;

    std::unique_ptr<FsmManager> fsm_;

    ara::core::Vector<PackageManagerStatusType> collectedStatuses_;
};

TEST_F(FsmManagerFixture, TestNotAbleToRevertPackages)
{
    ara::core::Promise<void> promise;
    auto future = promise.get_future();
    promise.SetError(UcmErrorsErrc::kProcessedSoftwarePackageInconsistent);

    EXPECT_CALL(*executorOfCleanup_, runInThread(_, _)).WillOnce(Return(ByMove(std::move(future))));

    createFsm(PackageManagerStatusType::kReady);
    ASSERT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{PackageManagerStatusType::kReady}));
    auto result = fsm_->RevertProcessedSwPackages().GetResult();

    ASSERT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{
            PackageManagerStatusType::kReady, PackageManagerStatusType::kCleaningUp}));
    ASSERT_TRUE(result.CheckError(UcmErrorsErrc::kNotAbleToRevertPackages));
}
// Tests for IDLE state

TEST_F(FsmManagerFixture, TestFsmTransitionIdleToProcessing)
{
    createFsm(PackageManagerStatusType::kIdle);

    ASSERT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{PackageManagerStatusType::kIdle}));

    ara::core::Promise<void> promise;
    auto future = promise.get_future();
    promise.set_value();

    EXPECT_CALL(*executorOfProcessSwPackage_, runInThread(_, 1, _, _)).WillOnce(Return(ByMove(std::move(future))));

    fsm_->ProcessSwPackage(1, UcmInternalInfo{libs::Version("1.0.0"), "persistenceFile", "ucmId"}).wait();

    ASSERT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{
            PackageManagerStatusType::kIdle, PackageManagerStatusType::kProcessing}));
}

// Parametrized test to cover all possible immediate errors.
TEST_P(FsmManagerFixture, AllNotAllowedTransitions)
{
    const auto initialStatus = std::get<0>(GetParam());
    createFsm(initialStatus);

    ASSERT_THAT(collectedStatuses_, ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{initialStatus}));

    auto future = std::get<1>(GetParam())(*fsm_);
    future.wait();

    const auto result = future.GetResult();
    EXPECT_TRUE(result.CheckError(std::get<2>(GetParam())));
    ASSERT_THAT(collectedStatuses_, ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{initialStatus}));
}

namespace
{
// These helper wrappers are used to unify the signature of the external call.
static ara::core::Future<void> TestActivate(FsmManager& fsm)
{
    return fsm.Activate();
}
static ara::core::Future<void> TestCancel(FsmManager& fsm)
{
    libs::TransferIdToSoftwarePackageFactory stub;
    EXPECT_CALL(static_cast<SoftwarePackageManagerStub&>(fsm.swpManager_), getPackages())
        .Times(::testing::AnyNumber())
        .WillOnce(ReturnRef(stub));
    return fsm.Cancel(1);
}
static ara::core::Future<void> TestFinish(FsmManager& fsm)
{
    return fsm.Finish();
}
static ara::core::Future<void> TestProcessSwPackage(FsmManager& fsm)
{
    return fsm.ProcessSwPackage(1, UcmInternalInfo{libs::Version("1.0.0"), "persistenceFile", "ucmId"});
}
static ara::core::Future<void> TestRevertProcessedSwPackages(FsmManager& fsm)
{
    return fsm.RevertProcessedSwPackages();
}
static ara::core::Future<void> TestRollback(FsmManager& fsm)
{
    return fsm.Rollback();
}
}  // namespace

// Names in the next table become way too long, shorten them with aliases:
using state = PackageManagerStatusType;
using error = UcmErrorsErrc;

INSTANTIATE_TEST_CASE_P(
    /// TODO: each line in this table should get a test upstream mark.
    Generated,
    FsmManagerFixture,
    testing::Values(
        //
        // Activate
        //
        std::make_tuple(state::kIdle, &TestActivate, error::kOperationNotPermitted),
        // std::make_tuple( state::kReady,       &TestActivate, error::kOperationNotPermitted ),
        std::make_tuple(state::kProcessing, &TestActivate, error::kOperationNotPermitted),
        std::make_tuple(state::kActivating, &TestActivate, error::kOperationNotPermitted),
        std::make_tuple(state::kActivated, &TestActivate, error::kOperationNotPermitted),
        std::make_tuple(state::kRollingBack, &TestActivate, error::kOperationNotPermitted),
        std::make_tuple(state::kRolledBack, &TestActivate, error::kOperationNotPermitted),
        std::make_tuple(state::kCleaningUp, &TestActivate, error::kOperationNotPermitted),
        std::make_tuple(state::kVerifying, &TestActivate, error::kOperationNotPermitted),
        //
        // Cancel
        //
        std::make_tuple(state::kIdle, &TestCancel, error::kOperationNotPermitted),
        std::make_tuple(state::kReady, &TestCancel, error::kOperationNotPermitted),
        std::make_tuple(state::kProcessing, &TestCancel, error::kInvalidTransferId),
        std::make_tuple(state::kActivating, &TestCancel, error::kOperationNotPermitted),
        std::make_tuple(state::kActivated, &TestCancel, error::kOperationNotPermitted),
        std::make_tuple(state::kRollingBack, &TestCancel, error::kOperationNotPermitted),
        std::make_tuple(state::kRolledBack, &TestCancel, error::kOperationNotPermitted),
        std::make_tuple(state::kCleaningUp, &TestCancel, error::kOperationNotPermitted),
        std::make_tuple(state::kVerifying, &TestCancel, error::kOperationNotPermitted),
        //
        // Finish
        //
        std::make_tuple(state::kIdle, &TestFinish, error::kOperationNotPermitted),
        std::make_tuple(state::kReady, &TestFinish, error::kOperationNotPermitted),
        std::make_tuple(state::kProcessing, &TestFinish, error::kOperationNotPermitted),
        std::make_tuple(state::kActivating, &TestFinish, error::kOperationNotPermitted),
        // std::make_tuple( state::kActivated,   &TestFinish, error::kOperationNotPermitted ),
        std::make_tuple(state::kRollingBack, &TestFinish, error::kOperationNotPermitted),
        // std::make_tuple( state::kRolledBack,  &TestFinish, error::kOperationNotPermitted ),
        std::make_tuple(state::kCleaningUp, &TestFinish, error::kOperationNotPermitted),
        std::make_tuple(state::kVerifying, &TestFinish, error::kOperationNotPermitted),
        //
        // ProcessSwPackage
        //
        // std::make_tuple( state::kIdle,        &TestProcessSwPackage, error::kOperationNotPermitted ),
        // std::make_tuple( state::kReady,       &TestProcessSwPackage, error::kOperationNotPermitted ),
        std::make_tuple(state::kProcessing, &TestProcessSwPackage, error::kServiceBusy),
        std::make_tuple(state::kActivating, &TestProcessSwPackage, error::kOperationNotPermitted),
        std::make_tuple(state::kActivated, &TestProcessSwPackage, error::kOperationNotPermitted),
        std::make_tuple(state::kRollingBack, &TestProcessSwPackage, error::kOperationNotPermitted),
        std::make_tuple(state::kRolledBack, &TestProcessSwPackage, error::kOperationNotPermitted),
        std::make_tuple(state::kCleaningUp, &TestProcessSwPackage, error::kOperationNotPermitted),
        std::make_tuple(state::kVerifying, &TestProcessSwPackage, error::kOperationNotPermitted),
        //
        // RevertProcessedSwPackages
        //
        std::make_tuple(state::kIdle, &TestRevertProcessedSwPackages, error::kOperationNotPermitted),
        // std::make_tuple( state::kReady,       &TestRevertProcessedSwPackages, error::kOperationNotPermitted ),
        // std::make_tuple( state::kProcessing,  &TestRevertProcessedSwPackages, error::kOperationNotPermitted ),
        std::make_tuple(state::kActivating, &TestRevertProcessedSwPackages, error::kOperationNotPermitted),
        std::make_tuple(state::kActivated, &TestRevertProcessedSwPackages, error::kOperationNotPermitted),
        std::make_tuple(state::kRollingBack, &TestRevertProcessedSwPackages, error::kOperationNotPermitted),
        std::make_tuple(state::kRolledBack, &TestRevertProcessedSwPackages, error::kOperationNotPermitted),
        std::make_tuple(state::kCleaningUp, &TestRevertProcessedSwPackages, error::kOperationNotPermitted),
        std::make_tuple(state::kVerifying, &TestRevertProcessedSwPackages, error::kOperationNotPermitted),
        //
        // Rollback
        //
        std::make_tuple(state::kIdle, &TestRollback, error::kOperationNotPermitted),
        std::make_tuple(state::kReady, &TestRollback, error::kOperationNotPermitted),
        std::make_tuple(state::kProcessing, &TestRollback, error::kOperationNotPermitted),
        std::make_tuple(state::kActivating, &TestRollback, error::kOperationNotPermitted),
        // std::make_tuple( state::kActivated,   &TestRollback, error::kOperationNotPermitted ),
        std::make_tuple(state::kRollingBack, &TestRollback, error::kOperationNotPermitted),
        std::make_tuple(state::kRolledBack, &TestRollback, error::kOperationNotPermitted),
        std::make_tuple(state::kCleaningUp, &TestRollback, error::kOperationNotPermitted)
        // std::make_tuple( state::kVerifying,   &TestRollback, error::kOperationNotPermitted )
        ));
// clang-format on

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
