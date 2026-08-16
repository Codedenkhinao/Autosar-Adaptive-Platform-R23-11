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

#include <iostream>
#include "ara/log/logger.h"

#include "fsm/vpm_state_machine.h"

#include "vehicle_package_manager_impl.h"

#include "fsm/states/idle_state.h"
#include "fsm/states/syncing_state.h"
#include "fsm/states/vehicle_package_transferring_state.h"
#include "fsm/states/software_package_transferring_state.h"
#include "fsm/states/processing_state.h"
#include "fsm/states/activating_state.h"
#include "fsm/states/vehicle_checking_state.h"
#include "fsm/states/cancelling_state.h"
#include "vehicle_package_manager_impl.h"
#include "subordinates.h"
#include "test-helpers/test_helper.h"

namespace ara
{
namespace ucm
{
namespace vpkgmgr
{

using testing::StrictMock;
using ::testing::Eq;
using ::testing::Ne;
using ::testing::StrEq;
using ::testing::InSequence;
using ::testing::Exactly;
using ::testing::Return;
using ::testing::ByMove;
using ::testing::Exactly;
using ::testing::DoAll;
using ::testing::Invoke;
using ::testing::_;

static const ara::core::String kTestTemporaryDir = "/var/lib/apd_ucm/tmp";

// Name starts with "Fsm" to differentiate this mock from SubordinatesMock used in vehicle_package_manager_test
class FsmSubordinatesMock : public Subordinates
{
public:
    FsmSubordinatesMock(VpmStateMachine& owner, ara::core::String const& logPrefix, log::Logger& log)
        : Subordinates(owner, logPrefix, log)
    { }
    MOCK_METHOD(void, GetUcmSubsInfo, (), (override));
    MOCK_METHOD(bool, IsAllCurrentStatusReady, (), (const, override));
    MOCK_METHOD(bool, IsAllCurrentStatusActivated, (), (const, override));
    MOCK_METHOD(bool, IsAllCurrentStatusIdle, (), (const, override));
};

// Name starts with "Fsm"to differentiate this mock from VehiclePackageManagerImplMock used in
// vehicle_package_manager_test
class FsmVehiclePackageManagerImplMock : public VehiclePackageManagerImpl
{
public:
    FsmVehiclePackageManagerImplMock(ara::core::String dir,
        ara::core::String const& logp,
        ara::log::Logger& logg,
        std::unique_ptr<VpmStateMachine> fsm,
        const libs::Filesystem& fs)
        : VehiclePackageManagerImpl(dir, logp, logg, std::move(fsm), fs)
    { }

    MOCK_METHOD(void, StartUpdateCampaign, (), (override));
    MOCK_METHOD(ara::core::Vector<ara::ucm::SwPackageInfoType>, GetSwPackages, (), (const, override));
    MOCK_METHOD(ara::core::Future<TransferStartOutput>,
        TransferStart,
        (const SwNameType& SoftwarePackageName),
        (override));
    MOCK_METHOD(ara::core::Future<TransferVehiclePackageOutput>,
        TransferVehiclePackage,
        (const std::uint64_t& size),
        (override));
    MOCK_METHOD(ara::core::Future<void>,
        TransferData,
        (const TransferIdType& id, const ByteVectorType& data, const std::uint64_t& blockCounter),
        (const override));
    MOCK_METHOD(ara::core::Future<void>, TransferExit, (const TransferIdType& id), (override));
    MOCK_METHOD(ara::core::Future<void>, DeleteTransfer, (const TransferIdType& id), (const, override));
    MOCK_METHOD(bool, IsProcessingStarted, (), (const, override));
    MOCK_METHOD((ara::core::Map<String, String>), GetNotificationAndApprovalInfo, (), (const, override));
    MOCK_METHOD(bool, NoApprovalNeeded, (ara::core::String), (override));
    MOCK_METHOD(bool, GetApproval, (ara::core::String), (override));
};

TEST(MainTest, FlyingOverAllPaths)
{
    const ara::core::String logPrefix{"fsm:"};
    ara::log::Logger& log{
        ara::log::CreateLogger("TEST", "VehiclePackageManagerImpl test", ara::log::LogLevel::kVerbose)};
    ara::ucm::libs::FilesystemMock fsMock;

    FsmVehiclePackageManagerImplMock implMock("/var/lib/apd_ucm/tmp", logPrefix, log, nullptr, fsMock);
    std::unique_ptr<VpmStateMachine> realFsm = std::make_unique<VpmStateMachine>(implMock, logPrefix, log, nullptr);
    std::unique_ptr<Subordinates> subMock = std::make_unique<FsmSubordinatesMock>(*realFsm, logPrefix, log);
    realFsm->SetSubordinates(std::move(subMock));
    implMock.SetFsm(std::move(realFsm));

    // IDLE -> SYNC
    EXPECT_CALL(*static_cast<FsmSubordinatesMock*>(implMock.fsm_->subordinates_.get()), GetUcmSubsInfo()).Times(1);
    ara::core::Promise<ara::ucm::VehiclePackageManagement::GetSwClusterInfoOutput> promise;
    implMock.fsm_->process_event(EvGetSwClusterInfo(std::move(promise)));
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kIdle);

    // SYNC -> IDLE
    implMock.fsm_->process_event(EvSyncingDone());
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kIdle);

    // IDLE -> SYNC
    implMock.fsm_->process_event(EvSwPackageInventory());
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kSyncing);

    // SYNC -> IDLE
    implMock.fsm_->process_event(EvSyncingDone());
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kIdle);

    // IDLE ->VEHICLEPACKAGE_TRANSFERRING
    implMock.fsm_->process_event(EvTransferVehiclePackage());
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kVehiclePackageTransferring);

    // VEHICLEPACKAGE_TRANSFERRING -> VEHICLEPACKAGE_TRANSFERRING
    implMock.fsm_->process_event(EvTransferData());
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kVehiclePackageTransferring);

    // VEHICLEPACKAGE_TRANSFERRING -> SOFTWAREPACKAGE_TRANSFERRING
    EXPECT_CALL(implMock, NoApprovalNeeded(testing::_)).WillOnce(Return(true));
    implMock.fsm_->process_event(EvTransferExit());
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kSoftwarePackage_Transferring);

    // SOFTWAREPACKAGE_TRANSFERRING -> SOFTWAREPACKAGE_TRANSFERRING
    implMock.fsm_->process_event(EvTransferData());
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kSoftwarePackage_Transferring);

    // SOFTWAREPACKAGE_TRANSFERRING -> PROCESSING
    EXPECT_CALL(implMock, NoApprovalNeeded(testing::_)).WillOnce(Return(false));
    EXPECT_CALL(implMock, GetApproval(testing::_)).WillOnce(Return(true));
    EXPECT_CALL(implMock, IsProcessingStarted()).WillRepeatedly(Return(false));
    implMock.fsm_->process_event(EvInternalDataChange());
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kProcessing);

    // PROCESSING -> ACTIVATING
    EXPECT_CALL(implMock, NoApprovalNeeded(testing::_)).WillOnce(Return(true));
    EXPECT_CALL(*static_cast<FsmSubordinatesMock*>(implMock.fsm_->subordinates_.get()), IsAllCurrentStatusReady())
        .WillOnce(Return(true));
    implMock.fsm_->process_event(EvInternalDataChange());
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kActivating);

    // ACTIVATING -> VEHICLE_CHECKING
    EXPECT_CALL(*static_cast<FsmSubordinatesMock*>(implMock.fsm_->subordinates_.get()), IsAllCurrentStatusActivated())
        .WillOnce(Return(true));
    implMock.fsm_->process_event(EvInternalDataChange());
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kVehicleChecking);

    // VEHICLE_CHECKING -> CANCELLING -> IDLE
    EXPECT_CALL(*static_cast<FsmSubordinatesMock*>(implMock.fsm_->subordinates_.get()), IsAllCurrentStatusIdle())
        .Times(Exactly(2))
        .WillOnce(Return(false))
        .WillOnce(DoAll(
            Invoke([&]() { EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kCancelling); }),
            Return(true)));
    ara::core::Promise<void> vehCheckPromise;
    implMock.fsm_->process_event(EvVehicleCheck(true, std::move(vehCheckPromise)));
    EXPECT_EQ(implMock.campaignStateFieldReplica_, ara::ucm::CampaignStateType::kIdle);
}

}  // namespace vpkgmgr
}  //  namespace ucm
}  //  namespace ara
