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

#include "ara/core/string.h"
#include "ara/core/optional.h"

#include "extraction/filesystem.h"
#include "vehicle_package_manager_impl.h"
#include "extraction/lib_poco_zip_extractor.h"
#include "transfer/software_package_data_factory.h"
#include "parsing/vehicle_package_parser.h"

#include "test-helpers/test_helper.h"

using ::testing::Eq;
using ::testing::Ne;
using ::testing::StrictMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::InSequence;
using ::testing::_;

namespace ara
{
namespace ucm
{
namespace vpkgmgr
{

static const ara::core::String kTestDataPath = "/usr/share/apdtest/vpm";
static const ara::core::String kTestTemporaryDir = "/var/lib/apd_ucm/tmp";
static const ara::core::String kTestInstallSwPackagePath = kTestDataPath + "/SWP_TEST1_INS.zip";

constexpr TransferIdType validTestTransferId = 14567;  // this one would succeed, all other fail

class VehiclePackageParserStub : public VehiclePackageParser
{
public:
    using VehiclePackageParser::VehiclePackageParser;
    using VehiclePackageParser::ParseVehiclePackage;
    MOCK_METHOD((ara::core::Result<std::unique_ptr<VehiclePackage>>),
        ParseVehiclePackage,
        ((const ara::core::String vpManifestPath),
            (const ara::core::Map<ara::core::String, ara::ucm::TransferIdType>& swpNameToTidForTransfer),
            (uint32_t & swpToTransferToSubordinateCounter),
            (uint32_t & swpToProcessCounter),
            (ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo)),
        (override));
};

class TransferStatusKvsMock;

class TransferStatusKvsMock : public libs::TransferStatusKvs
{
public:
    MOCK_METHOD(void,
        StoreStatus,
        ((ara::core::StringView key), (const ara::core::Array<std::uint64_t, 4> status)),
        (override));
    MOCK_METHOD((ara::core::Optional<value_type>), GetStatus, (ara::core::StringView key), (const, override));
    MOCK_METHOD(void, RemoveStatus, (ara::core::StringView key), (override));
};

class SoftwarePackageDataMock : public libs::SoftwarePackageData
{
public:
    SoftwarePackageDataMock(TransferStatusKvsMock& kvsMock, ara::log::Logger& log, const libs::Filesystem& fs)
        : SoftwarePackageData(1, kTestTemporaryDir, kvsMock, log, fs)
        , defaultID(1)
    {
        ON_CALL(*this, GetID()).WillByDefault(::testing::ReturnRef(defaultID));
    }
    MOCK_METHOD((TransferIdType const&), GetID, (), (const, noexcept, override));
    MOCK_METHOD((libs::TransferStartReturnType), TransferStart, (std::uint64_t size), (noexcept, override));
    MOCK_METHOD((libs::TransferExitReturnType), TransferExit, (), (noexcept, override));
    auto CallTransferStart(std::uint64_t size) -> libs::TransferStartReturnType
    {
        return libs::SoftwarePackageData::TransferStart(size);
    }
    TransferIdType defaultID;
};

class SoftwarePackageDataFactoryStub : public libs::SoftwarePackageDataFactory
{
public:
    SoftwarePackageDataFactoryStub(ara::core::String const& logPrefix,
        ara::log::Logger& log,
        const libs::Filesystem& fs)
        : SoftwarePackageDataFactory(kvsMock_, log, fs)
        , swPackageMock(std::make_unique<StrictMock<SoftwarePackageDataMock>>(kvsMock_, log, fs))
    {
        static_cast<void>(logPrefix);
    }
    std::unique_ptr<libs::SoftwarePackageData> Create(ara::core::String, TransferIdType) override
    {
        return std::move(swPackageMock);
    }
    TransferStatusKvsMock kvsMock_;
    std::unique_ptr<StrictMock<SoftwarePackageDataMock>> swPackageMock;
};

class VehiclePackageManagerImplFixture : public ::testing::Test
{
public:
    void SetUp() override
    {
        parser_ = std::make_unique<StrictMock<VehiclePackageParserStub>>(logPrefix_, log_);
        storage_ = std::make_unique<libs::TransferIdToSoftwarePackageFactory>();
        factory_ = std::make_unique<SoftwarePackageDataFactoryStub>(logPrefix_, log_, fsMock_);
        sPtr_ = storage_.get();  // lifetime is ok
        pm_ = std::make_unique<VehiclePackageManagerImpl>(  //
            [&](const CampaignStateType& status) { static_cast<void>(status); },
            [&](const TransferStateType& status) { static_cast<void>(status); },
            [&](const bool& req) { static_cast<void>(req); },
            [&](const SafetyConditionsVectorType&) {},
            [&](const SafetyStatesVectorType&) {},
            std::move(parser_),
            fsMock_,
            std::move(storage_),
            kTestTemporaryDir,
            logPrefix_,
            log_,
            execMode_,
            info_);
    }

    const ara::core::String logPrefix_{"VehiclePackageManagerImplFixture:"};
    ara::log::Logger& log_{
        ara::log::CreateLogger("TEST", "VehiclePackageManagerImpl test", ara::log::LogLevel::kVerbose)};

    const bool execMode_ = false;
    std::unique_ptr<SoftwarePackageDataFactoryStub> factory_;
    std::unique_ptr<libs::TransferIdToSoftwarePackageFactory> storage_;
    std::unique_ptr<VehiclePackageManagerImpl> pm_;
    std::unique_ptr<VehiclePackageParser> parser_;
    libs::TransferIdToSoftwarePackageFactory* sPtr_;
    VPMInternalInfo info_;
    StrictMock<libs::FilesystemMock> fsMock_;
};

TEST_F(VehiclePackageManagerImplFixture, SoftwareDataExistsAfterTransferVehiclePackage)
{
    constexpr uint64_t size = 100;
    constexpr TransferIdType packageId = 1;

    {
        InSequence seq;
        EXPECT_CALL(fsMock_, DoesDirectoryExist(_)).Times(1).WillOnce(Return(true));
        EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT64_MAX));
        EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
        EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    }
    pm_->TransferVehiclePackage(size).wait();
    const auto softwarePackageData = sPtr_->GetItem(packageId);
    ASSERT_TRUE(softwarePackageData != nullptr);
    EXPECT_EQ(softwarePackageData->GetState(), SwPackageStateType::kTransferring);
}

}  // namespace vpkgmgr
}  // namespace ucm
}  // namespace ara
