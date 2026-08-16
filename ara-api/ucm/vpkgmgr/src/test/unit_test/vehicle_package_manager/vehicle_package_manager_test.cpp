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
#include "memory"
#include "fsm/vpm_state_machine.h"
#include "vehicle_package_manager.h"
#include "extraction/filesystem.h"
#include "vehicle_package_manager_impl.h"
#include "extraction/lib_poco_zip_extractor.h"
#include "transfer/software_package_data_factory.h"
#include "parsing/vehicle_package_parser.h"
#include "vehicle_package_manager.h"
#include "vehicle_package_manager_impl.h"
#include "subordinates.h"
#include "test-helpers/test_helper.h"
#include "ara/ucm/impl_type_gethistorytype.h"
#include "ara/core/future.h"
#include "ara/core/promise.h"

// rapidjson
#include "rapidjson/writer.h"
#include "rapidjson/prettywriter.h"
#include "rapidjson/filereadstream.h"
#include "rapidjson/error/en.h"
#include <rapidjson/istreamwrapper.h>
#include "rapidjson/schema.h"
#include "rapidjson/document.h"

using testing::Return;
using testing::ByMove;
using testing::StrictMock;
using testing::ReturnRef;
using testing::_;
using testing::DoAll;
using testing::SaveArgPointee;
using testing::SaveArg;

namespace ara
{
namespace ucm
{
namespace vpkgmgr
{

ara::ucm::SwClusterInfoVectorType swClusterInfos{{"SWC1", "1.0.1", ara::ucm::SwClusterStateType::kPresent},
    {"SWC2", "1.1.1", ara::ucm::SwClusterStateType::kPresent}};

/// Data to populate the VPM Campaign History
ara::ucm::GetHistoryType ucmAction1
    = {1620813184093, "SWCL_TEST1_VENDOR_A", "0.1.0-1547190872", ActionType::kInstall, ResultType::kActivated, 0};

ara::ucm::GetHistoryType ucmAction2
    = {1620813184093, "SWCL_TEST1_VENDOR_A", "0.2.0-1549030348", ActionType::kUpdate, ResultType::kActivated, 0};

ara::ucm::GetHistoryType ucmAction3
    = {1620813184093, "SWCL_TEST1_VENDOR_A", "0.2.0-1549030348", ActionType::kRemove, ResultType::kActivated, 0};

ara::ucm::GetHistoryType ucmAction4
    = {1620813184100, "SWCL_TEST1_VENDOR_B", "0.1.0-1547190872", ActionType::kInstall, ResultType::kActivated, 0};

ara::ucm::GetHistoryType ucmAction5
    = {1620813184100, "SWCL_TEST1_VENDOR_B", "0.2.0-1549030348", ActionType::kUpdate, ResultType::kActivated, 0};

ara::ucm::GetHistoryType ucmAction6
    = {1620813184100, "SWCL_TEST1_VENDOR_B", "0.2.0-1549030348", ActionType::kRemove, ResultType::kActivated, 0};

HistoryType ucmSub1{{"Ucm1"}, {ucmAction1, ucmAction2, ucmAction3}};
HistoryType ucmSub2{{"Ucm2"}, {ucmAction4, ucmAction5, ucmAction6}};

HistoryVectorType ucmSubsHistory{ucmSub1, ucmSub2};

CampaignResultType campaignSnapshot = {UcmMasterResolutionType::kSuccess, {}, 1, 1620813185000};

CampaignHistoryType campaignHistory = {campaignSnapshot, ucmSubsHistory};

const ara::core::String kVpmHistorySchema{
    "{\"$schema\":\"http://json-schema.org/draft-07/"
    "schema#\",\"type\":\"object\",\"title\":\"Schema\",\"description\":\"JSONschemaforvalidatingJsonfile\","
    "\"properties\":{\"campaignHistory\":{\"type\":\"array\",\"properties\":{\"ucmID\":{\"type\":\"string\"},"
    "\"ucmActions\":{\"type\":\"array\",\"properties\":{\"ucmAction\":{\"type\":\"object\",\"properties\":{\"Time\":{"
    "\"type\":\"integer\"},\"Name\":{\"type\":\"string\"},\"Version\":{\"type\":\"string\"},\"Action\":{\"type\":"
    "\"string\"},\"Resolution\":{\"type\":\"string\"}},\"required\":[\"Time\",\"Name\",\"Version\",\"Action\","
    "\"Resolution\"]}}}}},\"campaignResult\":{\"type\":\"object\",\"properties\":{\"campaignResolution\":{\"type\":"
    "\"string\"},\"ucmStepErrors\":{\"type\":\"array\"},\"campaignStartTime\":{\"type\":\"integer\"},"
    "\"campaignResolutionTime\":{\"type\":\"integer\"}},\"required\":[\"campaignResolution\",\"ucmStepErrors\","
    "\"campaignStartTime\",\"campaignResolutionTime\"]}},\"required\":[\"campaignHistory\",\"campaignResult\"]}"};

class SubordinatesMock : public Subordinates
{

public:
    SubordinatesMock(VpmStateMachine& owner, ara::core::String const& logPrefix, log::Logger& log)
        : Subordinates(owner, logPrefix, log)
    { }

    // Cannot be 'traditionally' mocked as it sets internal variable for future use.
    void GetUcmSubsInfo() override
    {
        swClusterInfos_ = swClusterInfos;
    }
};

class VehiclePackageManagerImplMock : public VehiclePackageManagerImpl
{
public:
    using VehiclePackageManagerImpl::VehiclePackageManagerImpl;

    VehiclePackageManagerImplMock(ara::core::String kTestTemporaryDir,
        ara::core::String const& logPrefix,
        log::Logger& log,
        const libs::Filesystem& fs)
        : VehiclePackageManagerImpl(kTestTemporaryDir, logPrefix, log, fs)
    {
        fsm_->subordinates_.reset();
        fsm_->subordinates_
            = std::make_unique<StrictMock<SubordinatesMock>>(*this->fsm_, logPrefix + " Subordinates:", log);
    }

    MOCK_METHOD(void, StartUpdateCampaign, (), (override));
    MOCK_METHOD((ara::core::Vector<ara::ucm::SwPackageInfoType>), GetSwPackages, (), (const, override));
    MOCK_METHOD((ara::core::Future<TransferStartOutput>),
        TransferStart,
        (const SwNameType& SoftwarePackageName),
        (override));
    MOCK_METHOD((ara::core::Future<TransferVehiclePackageOutput>),
        TransferVehiclePackage,
        (const std::uint64_t& size),
        (override));
    MOCK_METHOD((ara::core::Future<void>),
        TransferData,
        (const TransferIdType& id, const ByteVectorType& data, const std::uint64_t& blockCounter),
        (const, override));
    MOCK_METHOD((ara::core::Future<void>), TransferExit, (const TransferIdType& id), (override));
    MOCK_METHOD((ara::core::Future<void>), DeleteTransfer, (const TransferIdType& id), (const, override));
    MOCK_METHOD((ara::core::Future<Skeleton::GetCampaignHistoryOutput>),
        GetCampaignHistory,
        (const std::uint64_t timestampGE, const std::uint64_t timestampLT),
        (const, override));
};

class VehiclePackageManagerFixture : public ::testing::Test
{

public:
    VehiclePackageManagerFixture()
        : logPrefix_{"VehiclePackageManagerFixture:"}
        , log_{ara::log::CreateLogger("TEST", "VehiclePackageManagerFixture", ara::log::LogLevel::kVerbose)}
        , impl_(std::make_unique<StrictMock<VehiclePackageManagerImplMock>>(libs::kTestTemporaryDir,
              logPrefix_,
              log_,
              fsMock_))
    { }

protected:
    std::unique_ptr<ara::ucm::skeleton::VehiclePackageManagementSkeleton> ServiceInstance()
    {
        return std::make_unique<VehiclePackageManager>(std::move(impl_), ara::com::InstanceIdentifier("SOME/IP:909"));
    }

    StrictMock<libs::FilesystemMock> fsMock_;
    const ara::core::String logPrefix_;
    log::Logger& log_;
    std::unique_ptr<StrictMock<VehiclePackageManagerImplMock>> impl_;
    const TransferIdType id{42};
    const uint32_t size{1024};
};

const ara::core::Vector<ara::ucm::SwNameVersionType> availableSw{{"SWC1", "1.1.0"},
    {"SWC2", "0.1.1"},
    {"SWC3", "1.0.0"}};
const ara::core::Vector<ara::ucm::SwPackageInfoType> swPackageInfos{
    {"SWC1", "1.0.0", 0, 1024, 6, ara::ucm::SwPackageStateType::kTransferring},
    {"SWC2", "1.1.1", 1, 2048, 16, ara::ucm::SwPackageStateType::kProcessed}};

MATCHER_P(SwClusterInfoVectorTypeEq, other, "")
{
    *result_listener << "Left size = " << arg.size() << ", Right size = " << other.size();
    if (arg.size() != other.size()) {
        *result_listener << "different sizes, left has " << arg.size() << ", right has " << other.size() << " elements";
        return false;
    }
    for (size_t i = 0; i < arg.size(); i++) {
        if (arg[i].Name != other[i].Name || arg[i].State != other[i].State || arg[i].Version != other[i].Version) {
            *result_listener << "mismatch on index " << i << ", left "
                             << "Name='" << arg[i].Name << "', State=" << static_cast<uint8_t>(arg[i].State)
                             << ", Version='" << arg[i].Version << "'"
                             << " are not equal to right "
                             << "Name='" << other[i].Name << "', State=" << static_cast<uint8_t>(other[i].State)
                             << ", Version='" << other[i].Version << "'";
            return false;
        }
    }
    return true;
}

TEST_F(VehiclePackageManagerFixture, GetSwClusterInfo)
{
    const auto service = ServiceInstance();
    const auto result = service->GetSwClusterInfo().GetResult();

    EXPECT_TRUE(result);
    ASSERT_THAT(result.Value().SwInfo, SwClusterInfoVectorTypeEq(swClusterInfos));
}

TEST_F(VehiclePackageManagerFixture, SwPackageInventory)
{

    const auto service = ServiceInstance();
    const auto result = service->SwPackageInventory(availableSw).GetResult();

    EXPECT_TRUE(result);
    EXPECT_EQ(result.Value().RequiredSoftwarePackages.size(), 1);
    EXPECT_EQ(result.Value().RequiredSoftwarePackages[0].Name, "SWC1");
    EXPECT_EQ(result.Value().RequiredSoftwarePackages[0].Version, "1.1.0");
}

TEST_F(VehiclePackageManagerFixture, GetSwPackages)
{
    EXPECT_CALL(*impl_, GetSwPackages()).WillOnce(Return(swPackageInfos));

    const auto service = ServiceInstance();
    const auto result = service->GetSwPackages().GetResult();

    EXPECT_TRUE(result);
    EXPECT_EQ(result.Value().Packages.size(), swPackageInfos.size());
}

TEST_F(VehiclePackageManagerFixture, TransferVehiclePackage_Success)
{
    ara::core::Future<TransferVehiclePackageOutput>::PromiseType promise;
    auto future = promise.get_future();
    promise.set_value({id, 1024});

    EXPECT_CALL(*impl_, TransferVehiclePackage(size)).WillOnce(Return(ByMove(std::move(future))));

    const auto service = ServiceInstance();
    const auto result = service->TransferVehiclePackage(size).GetResult();

    EXPECT_TRUE(result);
    EXPECT_EQ(result.Value().id, id);
}

TEST_F(VehiclePackageManagerFixture, TransferVehiclePackage_Error)
{
    ara::core::Future<TransferVehiclePackageOutput>::PromiseType promise;
    auto future = promise.get_future();
    promise.SetError(ara::ucm::UcmErrorsErrc::kInsufficientMemory);

    EXPECT_CALL(*impl_, TransferVehiclePackage(size)).WillOnce(Return(ByMove(std::move(future))));

    const auto service = ServiceInstance();
    const auto result = service->TransferVehiclePackage(size).GetResult();

    ASSERT_FALSE(result);
    EXPECT_EQ(result.Error(), ara::ucm::UcmErrorsErrc::kInsufficientMemory);
}

TEST_F(VehiclePackageManagerFixture, TransferData_Success)
{
    ara::core::Future<void>::PromiseType promise;
    auto future = promise.get_future();
    promise.set_value();

    ByteVectorType data{0xFF, 0xFF};
    EXPECT_CALL(*impl_, TransferData(size, data, 1)).WillOnce(Return(ByMove(std::move(future))));

    const auto service = ServiceInstance();
    const auto result = service->TransferData(size, data, 1).GetResult();

    EXPECT_TRUE(result);
}

TEST_F(VehiclePackageManagerFixture, TransferData_Error)
{
    ara::core::Future<void>::PromiseType promise;
    auto future = promise.get_future();
    promise.SetError(ara::ucm::UcmErrorsErrc::kIncorrectBlock);

    ByteVectorType data{0xFF, 0xFF};
    EXPECT_CALL(*impl_, TransferData(size, data, 1024)).WillOnce(Return(ByMove(std::move(future))));

    const auto service = ServiceInstance();
    const auto result = service->TransferData(size, data, 1024).GetResult();

    ASSERT_FALSE(result);
    EXPECT_EQ(result.Error(), ara::ucm::UcmErrorsErrc::kIncorrectBlock);
}

TEST_F(VehiclePackageManagerFixture, TransferExit_Success)
{
    ara::core::Future<void>::PromiseType promise;
    auto future = promise.get_future();
    promise.set_value();

    EXPECT_CALL(*impl_, TransferExit(id)).WillOnce(Return(ByMove(std::move(future))));

    impl_->updateCampaignStateField_ = [&](CampaignStateType const& status) { static_cast<void>(status); };

    // set VPM to appropriate state otherwise transfer exit won't succeed
    impl_->CampaignStateFieldTransition(CampaignStateType::kSoftwarePackage_Transferring);
    const auto service = ServiceInstance();
    const auto result = service->TransferExit(id).GetResult();
    EXPECT_TRUE(result);
}

TEST_F(VehiclePackageManagerFixture, TransferExit_Error)
{
    ara::core::Future<void>::PromiseType promise;
    auto future = promise.get_future();
    promise.SetError(ara::ucm::UcmErrorsErrc::kInsufficientData);

    EXPECT_CALL(*impl_, TransferExit(id)).WillOnce(Return(ByMove(std::move(future))));

    const auto service = ServiceInstance();
    const auto result = service->TransferExit(id).GetResult();

    ASSERT_FALSE(result);
    EXPECT_EQ(result.Error(), ara::ucm::UcmErrorsErrc::kInsufficientData);
}

TEST_F(VehiclePackageManagerFixture, DeleteTransfer_Success)
{
    ara::core::Promise<void> res;
    res.set_value();

    EXPECT_CALL(*impl_, DeleteTransfer(id)).WillOnce(Return(ByMove(res.get_future())));

    const auto service = ServiceInstance();
    const auto result = service->DeleteTransfer(id).GetResult();

    EXPECT_TRUE(result.HasValue());
}

TEST_F(VehiclePackageManagerFixture, DeleteTransfer_Error)
{
    ara::core::Promise<void> res;
    res.SetError(ara::ucm::UcmErrorsErrc::kInvalidTransferId);

    EXPECT_CALL(*impl_, DeleteTransfer(id)).WillOnce(Return(ByMove(res.get_future())));

    const auto service = ServiceInstance();
    const auto result = service->DeleteTransfer(id).GetResult();

    ASSERT_THAT(result.Error(), ara::ucm::UcmErrorsErrc::kInvalidTransferId);
}

TEST_F(VehiclePackageManagerFixture, GetCampaignHistorySuccess)
{
    const ara::ucm::skeleton::VehiclePackageManagementSkeleton::GetCampaignHistoryOutput campaignHistoryOut
        = {campaignHistory};

    ara::core::Future<ara::ucm::skeleton::VehiclePackageManagementSkeleton::GetCampaignHistoryOutput>::PromiseType prom;
    prom.set_value(campaignHistoryOut);

    /// Get the current time stamp in ms since Unix epoch
    const std::chrono::time_point<std::chrono::system_clock> nowTimeStampTp = std::chrono::high_resolution_clock::now();
    const std::uint64_t nowTimeStamp
        = std::chrono::duration_cast<std::chrono::milliseconds>(nowTimeStampTp.time_since_epoch()).count();

    EXPECT_CALL(*impl_, GetCampaignHistory(0, nowTimeStamp)).WillOnce(Return(ByMove(prom.get_future())));

    const auto service = ServiceInstance();
    const auto result = service->GetCampaignHistory(0, nowTimeStamp).GetResult();

    EXPECT_TRUE(result);
    EXPECT_EQ(result.Value().CampaignHistory.HistoryVector.size(), 2);
    EXPECT_EQ(result.Value().CampaignHistory.CampaignResult.UcmMasterResolution, UcmMasterResolutionType::kSuccess);
    EXPECT_EQ(result.Value().CampaignHistory.CampaignResult.UCMStepErrorVector.size(), 0);
}

TEST_F(VehiclePackageManagerFixture, CheckUcmMasterHistoryFile)
{
    using namespace rapidjson;
    VpmDatabase vpmDtb(ara::core::String("HistoryFilePath"), fsMock_);  // TODO: decouple from files
    ara::core::String campaignHistoryBuffer;
    EXPECT_CALL(fsMock_, UpdateCampaignHistoryFile(_, _))
        .WillOnce(DoAll(::testing::SaveArg<1>(&campaignHistoryBuffer), Return(true)));
    vpmDtb.SaveLastSnapshot(campaignHistory);

    // Prepare the schema that will validate the document structure
    Document schemaValidator;
    const bool invalidParsedSchema = schemaValidator.Parse(kVpmHistorySchema.c_str()).HasParseError();
    EXPECT_FALSE(invalidParsedSchema);
    if (invalidParsedSchema) {
        // JSON schema could not be parsed
        // Output diagnostic information
        log_.LogError() << "Issue in schema";
        log_.LogError() << "Error(offset):" << static_cast<unsigned>(schemaValidator.GetErrorOffset());
        log_.LogError() << "Error:" << GetParseError_En(schemaValidator.GetParseError());
        std::cerr << "Issue in schema" << std::endl;
        std::cerr << "Error(offset): " << static_cast<unsigned>(schemaValidator.GetErrorOffset()) << std::endl;
        std::cerr << "Error: " << GetParseError_En(schemaValidator.GetParseError()) << std::endl;
    }

    // Prepare the document that will be validated
    Document doc;
    const bool invalidParsedHistory = doc.Parse(campaignHistoryBuffer.c_str()).HasParseError();
    ASSERT_FALSE(invalidParsedHistory);
    if (invalidParsedHistory) {
        // Input file could not be parsed
        // Output diagnostic information
        log_.LogError() << "Issue in input file";
        log_.LogError() << "Error(offset):" << static_cast<unsigned>(doc.GetErrorOffset());
        log_.LogError() << "Error:" << GetParseError_En(doc.GetParseError());
        std::cerr << "Issue in input file" << std::endl;
        std::cerr << "Error(offset): " << static_cast<unsigned>(doc.GetErrorOffset()) << std::endl;
        std::cerr << "Error: " << GetParseError_En(doc.GetParseError()) << std::endl;
    }

    // Validate the structure of the document
    const SchemaDocument schema(schemaValidator);
    SchemaValidator validator(schema);
    const bool validSchema = doc.Accept(validator);
    EXPECT_TRUE(validSchema);
    if (!validSchema) {
        // Input file is invalid according to the schema
        // Output diagnostic information
        StringBuffer sb;
        validator.GetInvalidSchemaPointer().StringifyUriFragment(sb);
        log_.LogError() << "Invalid schema:" << sb.GetString();
        log_.LogError() << "Invalid keyword:" << validator.GetInvalidSchemaKeyword();
        sb.Clear();
        validator.GetInvalidDocumentPointer().StringifyUriFragment(sb);
        log_.LogError() << "Invalid document:" << sb.GetString();
    }
}

}  // namespace vpkgmgr
}  // namespace ucm
}  // namespace ara
