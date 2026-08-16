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
#include "fsm/package_manager_idle_state.h"  // PackageManagerIdleState
#include "transfer/map_of_serial_id_to_ptr.h"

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

class ExecutorOfProcessSwPackageFixture : public ::testing::Test
{
public:
    ExecutorOfProcessSwPackageFixture()
        : swclManager_{std::make_unique<StrictMock<FileSystemSWCLManagerStub>>("/var/lib/apd_ucm",
            fsMock_,
            swclParserMock_)}  // string value is ignored
        , swpManager_{std::make_unique<StrictMock<SoftwarePackageManagerStub>>(fsMock_)}

        , executorOfActivate_{std::make_unique<StrictMock<ExecutorOfActivateMock>>()}
        , executorOfCleanup_{std::make_unique<StrictMock<ExecutorOfCleanupMock>>()}
        , executorOfProcessSwPackage_{std::make_unique<StrictMock<ExecutorOfProcessSwPackage>>()}
        , executorOfRollback_{std::make_unique<StrictMock<ExecutorOfRollbackMock>>()}
        , executorOfVerify_{std::make_unique<StrictMock<ExecutorOfVerifyMock>>()}
        , currentStatusKVS_(std::make_shared<StrictMock<CurrentStatusKvs>>())

        , smService_(std::make_unique<StrictMock<UpdateRequestServiceMock>>())

        , helperFsm_{std::make_unique<FsmManager>(
              fsMock_,
              [&](const PackageManagerStatusType& status) { collectedStatuses_.emplace_back(status); },
              *currentStatusKVS_,
              PackageManagerStatusType::kIdle,
              FinalActionType::Commit,
              *swclManager_,
              *swpManager_,

              *executorOfActivate_,
              *executorOfCleanup_,
              *executorOfProcessSwPackage_,
              *executorOfRollback_,
              *executorOfVerify_,

              *smService_  //
              )}
    {
        EXPECT_THAT(collectedStatuses_,
            ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{PackageManagerStatusType::kIdle}));
    }

    libs::FilesystemMock fsMock_;  // may be used by others, should be created (one of) first
    const ara::log::Logger& log_{ara::log::CreateLogger("TEST",
        "Test",
        ara::log::LogLevel::kVerbose)};  // may be used by others, should be created (one of) first
    // helperFsm_ accesses the collectedStatuses_ in a constructor via provided lambda and if collectedStatuses_ is
    // created after helperFsm_, the lambda accesses random memory and crashes.
    ara::core::Vector<PackageManagerStatusType> collectedStatuses_;

    std::unique_ptr<StrictMock<FileSystemSWCLManagerStub>> swclManager_;
    std::unique_ptr<StrictMock<SoftwarePackageManagerStub>> swpManager_;
    std::unique_ptr<StrictMock<ExecutorOfActivateMock>> executorOfActivate_;
    std::unique_ptr<StrictMock<ExecutorOfCleanupMock>> executorOfCleanup_;
    std::unique_ptr<StrictMock<ExecutorOfProcessSwPackage>> executorOfProcessSwPackage_;
    std::unique_ptr<StrictMock<ExecutorOfRollbackMock>> executorOfRollback_;
    std::unique_ptr<StrictMock<ExecutorOfVerifyMock>> executorOfVerify_;
    std::shared_ptr<StrictMock<CurrentStatusKvs>> currentStatusKVS_;
    std::unique_ptr<StrictMock<UpdateRequestServiceMock>> smService_;

    std::unique_ptr<FsmManager> helperFsm_;
    StrictMock<SoftwareClusterManifestParserMock> swclParserMock_;
};

// In all following functions instead of calling an executor directly - which would need to expose the "state_" variable
// of an FsmManager class - the indirect call via FsmManager is used. In this code the FsmManager is not tested, but
// used as a helper instead.

TEST_F(ExecutorOfProcessSwPackageFixture, TestIdleToProcessingToIdle)
{
    libs::TransferIdToSoftwarePackageFactory stub;
    EXPECT_CALL(*swpManager_, getPackages()).WillOnce(ReturnRef(stub));
    EXPECT_CALL(*swpManager_, ThereAreNoProcessedPackages()).WillOnce(Return(true));

    auto future = helperFsm_->ProcessSwPackage(1, UcmInternalInfo{libs::Version("1.0.0"), "persistenceFile", "ucmId"});
    future.wait();
    const auto result = future.GetResult();

    EXPECT_FALSE(result.HasValue());

    EXPECT_TRUE(result.CheckError(UcmErrorsErrc::kInvalidTransferId));

    EXPECT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{//
            PackageManagerStatusType::kIdle,
            PackageManagerStatusType::kProcessing,
            PackageManagerStatusType::kIdle}));
}

TEST_F(ExecutorOfProcessSwPackageFixture, TestIdleToProcessingToReady1)
{
    libs::TransferIdToSoftwarePackageFactory stub;
    EXPECT_CALL(*swpManager_, getPackages()).WillOnce(ReturnRef(stub));
    EXPECT_CALL(*swpManager_, ThereAreNoProcessedPackages()).WillOnce(Return(false));

    // IDLE -> PROCESSING -> READY
    auto future = helperFsm_->ProcessSwPackage(1, UcmInternalInfo{libs::Version("1.0.0"), "persistenceFile", "ucmId"});
    future.wait();

    EXPECT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{//
            PackageManagerStatusType::kIdle,
            PackageManagerStatusType::kProcessing,
            PackageManagerStatusType::kReady}));
}

TEST_F(ExecutorOfProcessSwPackageFixture, TestReadyToProcessingToReady1)
{
    libs::TransferIdToSoftwarePackageFactory stub;
    EXPECT_CALL(*swpManager_, getPackages()).WillOnce(ReturnRef(stub));
    EXPECT_CALL(*swpManager_, ThereAreNoProcessedPackages()).WillOnce(Return(false));

    // IDLE -> PROCESSING -> READY
    auto future = helperFsm_->ProcessSwPackage(1, UcmInternalInfo{libs::Version("1.0.0"), "persistenceFile", "ucmId"});
    future.wait();

    EXPECT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{//
            PackageManagerStatusType::kIdle,
            PackageManagerStatusType::kProcessing,
            PackageManagerStatusType::kReady}));

    EXPECT_CALL(*swpManager_, getPackages()).WillOnce(ReturnRef(stub));
    EXPECT_CALL(*swpManager_, ThereAreNoProcessedPackages()).WillOnce(Return(false));

    // READY -> PROCESSING -> READY
    future = helperFsm_->ProcessSwPackage(1, UcmInternalInfo{libs::Version("1.0.0"), "persistenceFile", "ucmId"});
    future.wait();

    EXPECT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{//
            PackageManagerStatusType::kIdle,
            PackageManagerStatusType::kProcessing,
            PackageManagerStatusType::kReady,
            PackageManagerStatusType::kProcessing,
            PackageManagerStatusType::kReady}));
}

TEST_F(ExecutorOfProcessSwPackageFixture, TestReadyToProcessingToIdle)
{
    libs::TransferIdToSoftwarePackageFactory stub;
    EXPECT_CALL(*swpManager_, getPackages()).WillOnce(ReturnRef(stub));
    EXPECT_CALL(*swpManager_, ThereAreNoProcessedPackages()).WillOnce(Return(false));

    // IDLE -> PROCESSING -> READY
    auto future = helperFsm_->ProcessSwPackage(1, UcmInternalInfo{libs::Version("1.0.0"), "persistenceFile", "ucmId"});
    future.wait();

    EXPECT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{//
            PackageManagerStatusType::kIdle,
            PackageManagerStatusType::kProcessing,
            PackageManagerStatusType::kReady}));

    EXPECT_CALL(*swpManager_, getPackages()).WillOnce(ReturnRef(stub));
    EXPECT_CALL(*swpManager_, ThereAreNoProcessedPackages())
        .WillOnce(Return(true));  // Not sure if this case is possible in reality.

    // READY -> PROCESSING -> IDLE
    future = helperFsm_->ProcessSwPackage(1, UcmInternalInfo{libs::Version("1.0.0"), "persistenceFile", "ucmId"});
    future.wait();

    EXPECT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{//
            PackageManagerStatusType::kIdle,
            PackageManagerStatusType::kProcessing,
            PackageManagerStatusType::kReady,
            PackageManagerStatusType::kProcessing,
            PackageManagerStatusType::kIdle}));
}

TEST_F(ExecutorOfProcessSwPackageFixture, TestReadyToProcessingToReady2)
{
    libs::TransferIdToSoftwarePackageFactory stub;
    EXPECT_CALL(*swpManager_, getPackages()).WillOnce(ReturnRef(stub));
    EXPECT_CALL(*swpManager_, ThereAreNoProcessedPackages()).WillOnce(Return(false));

    // IDLE -> PROCESSING -> READY
    auto future = helperFsm_->ProcessSwPackage(1, UcmInternalInfo{libs::Version("1.0.0"), "persistenceFile", "ucmId"});
    future.wait();

    EXPECT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{//
            PackageManagerStatusType::kIdle,
            PackageManagerStatusType::kProcessing,
            PackageManagerStatusType::kReady}));

    EXPECT_CALL(*swpManager_, getPackages()).WillOnce(ReturnRef(stub));
    EXPECT_CALL(*swpManager_, ThereAreNoProcessedPackages()).WillOnce(Return(false));

    // READY -> PROCESSING -> READY
    future = helperFsm_->ProcessSwPackage(1, UcmInternalInfo{libs::Version("1.0.0"), "persistenceFile", "ucmId"});
    future.wait();

    EXPECT_THAT(collectedStatuses_,
        ::testing::ContainerEq(ara::core::Vector<PackageManagerStatusType>{//
            PackageManagerStatusType::kIdle,
            PackageManagerStatusType::kProcessing,
            PackageManagerStatusType::kReady,
            PackageManagerStatusType::kProcessing,
            PackageManagerStatusType::kReady}));
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
