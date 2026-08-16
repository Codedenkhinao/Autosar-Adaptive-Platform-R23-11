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
using testing::_;
using testing::ContainerEq;
using testing::Eq;
using testing::Return;

#include "boost/property_tree/ptree.hpp"

#include "ara/core/optional.h"
#include "ara/core/vector.h"
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;

#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;

#include "uds_processors/0x19_read_dtc_information.h"
using ara::diag::dem::service::ReadDTCInformation;
#include "dem/diagnostic_event_manager_interface.h"
using ara::diag::dem::DEMInterface;
#include "dem/events/dem_dtc.h"
using ara::diag::dem::event::DemDtc;
#include "events/dtc_status_handler.h"
#include "dem/service_skeleton/dtc_information_impl.h"
#include "dem/events/event_related_data/diagnostic_freeze_frame.h"
using ara::diag::dem::eventdata::RecordTriggerEnum;
using ara::diag::dem::eventdata::DiagnosticFreezeFrame;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

namespace
{
class FreezeFrameSnapshotDataMock : public DiagnosticFreezeFrame
{
public:
    using DiagnosticFreezeFrame::DiagnosticFreezeFrame;
    virtual ~FreezeFrameSnapshotDataMock() = default;

    MOCK_CONST_METHOD0(getDidCount, uint32_t());
    MOCK_METHOD0(GetSnapshotData, const ara::core::Vector<uint8_t>());
};

class DemInterfaceMock : public DEMInterface
{
public:
    DemInterfaceMock() = default;

    MOCK_METHOD0(EnableDTCSetting, void(void));
    MOCK_METHOD0(DisableDTCSetting, void(void));
    MOCK_METHOD1(ClearDTC, ara::diag::ClearDtcErrorCode(uint32_t groupOfDTC));
    MOCK_METHOD2(GetDTCsFilteredBy, ara::core::Vector<DemDtc::Ptr>(uint8_t, uint8_t));
    MOCK_METHOD1(GetDTCBy, const ara::core::Optional<DemDtc::Ptr>(uint32_t));
};

const auto g_dtcConfig1 = StringToPropertyTree(R"..({
  "id": 1,
  "udsDtcValue": 7,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/filteredDTC1"
  }
})..");
const auto g_dtcConfig2 = StringToPropertyTree(R"..({
  "id": 2,
  "udsDtcValue": 8,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/filteredDTC2"
  }
})..");
const auto g_dtcConfig3 = StringToPropertyTree(R"..({
  "id": 3,
  "udsDtcValue": 9,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/filteredDTC3"
  }
})..");
const auto g_ReadDtcNumByMaskConfig = StringToPropertyTree(R"..({
  "SID": 25,
  "class": "builtin_ReadDTCInformation",
  "categories": [
    {
      "category" : "REPORT_NUMBER_OF_DTC_BY_STATUS_MASK"
    }
  ]
})..");
const auto g_ReadDtcByMaskConfig = StringToPropertyTree(R"..({
  "SID": 25,
  "class": "builtin_ReadDTCInformation",
  "categories": [
    {
      "category" : "REPORT_DTC_BY_STATUS_MASK"
    }
  ]
})..");
const auto g_ReadDtcByDtcNumberConfig = StringToPropertyTree(R"..({
  "SID": 25,
  "class": "builtin_ReadDTCInformation",
  "categories": [
    {
      "category" : "REPORT_DTC_SNAPSHOT_RECORD_BY_DTC_NUMBER"
    }
  ]
})..");
}  // namespace

struct ReadDTCInformationTest : ara::diag::internal::test::DiagBaseTest
{ };

TEST_F(ReadDTCInformationTest, subfunctionNotSupportedDueToConfiguration)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcNumByMaskConfig, dem};

    ByteVector payload{UdsServices::kReadDTCInformation, 0x05u};
    UdsMessageExt request{0xDECEu, 0xA5EDu, payload};
    const auto& expected = request.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported);

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected.GetPayload()));
}

TEST_F(ReadDTCInformationTest, incorrectMessageLengthFor0x01)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcNumByMaskConfig, dem};

    ByteVector payload{UdsServices::kReadDTCInformation, 0x01u};
    ByteVector tooLongExtraPayload{0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u, 0x08u, 0x09u};
    payload.insert(payload.end(), tooLongExtraPayload.begin(), tooLongExtraPayload.end());
    UdsMessageExt request{0xDECE, 0xA5ED, payload};
    const auto& expected = request.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected.GetPayload()));
}

TEST_F(ReadDTCInformationTest, incorrectMessageLengthFor0x02)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcByMaskConfig, dem};

    ByteVector payload{UdsServices::kReadDTCInformation, 0x02u};
    ByteVector tooLongExtraPayload{0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u, 0x08u, 0x09u};
    payload.insert(payload.end(), tooLongExtraPayload.begin(), tooLongExtraPayload.end());
    UdsMessageExt request{0xDECE, 0xA5ED, payload};
    const auto& expected = request.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected.GetPayload()));
}

TEST_F(ReadDTCInformationTest, incorrectMessageLengthFor0x04)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcByDtcNumberConfig, dem};

    ByteVector payload{UdsServices::kReadDTCInformation, 0x04u};
    ByteVector tooLongExtraPayload{0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u, 0x08u, 0x09u};
    payload.insert(payload.end(), tooLongExtraPayload.begin(), tooLongExtraPayload.end());
    UdsMessageExt request{0xDECE, 0xA5ED, payload};
    const auto& expected = request.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected.GetPayload()));
}

TEST_F(ReadDTCInformationTest, CorrectlyReturnNumberOfDTCsForSubfunction0x01)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcNumByMaskConfig, dem};

    auto dtc1 = std::make_shared<DemDtc>(g_dtcConfig1);
    auto dtc2 = std::make_shared<DemDtc>(g_dtcConfig2);
    auto dtc3 = std::make_shared<DemDtc>(g_dtcConfig3);
    ara::core::Vector<DemDtc::Ptr> returned = {dtc1, dtc2, dtc3};

    EXPECT_CALL(dem, GetDTCsFilteredBy(_, _)).WillOnce(Return(returned));

    uint8_t formatIdentifier = 0x01u;
    uint8_t numberOfDtcsHighByte = 0x00u;
    uint8_t numberOfDtcsLowByte = 0x03u;
    ByteVector expected{0x59u, 0x01u, 0xFFu};
    expected.push_back(formatIdentifier);
    expected.push_back(numberOfDtcsHighByte);
    expected.push_back(numberOfDtcsLowByte);

    // We can asume any status mask like 0xFF, because filtering is tested elsewhere and assumed working!
    ByteVector payload{UdsServices::kReadDTCInformation, 0x01u, 0xFFu};
    UdsMessageExt request{0xDECE, 0xA5ED, payload};

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected));
}

TEST_F(ReadDTCInformationTest, CorrectlyReturnDTCsForSubfunction0x02)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcByMaskConfig, dem};

    auto dtc1 = std::make_shared<DemDtc>(g_dtcConfig1);
    auto dtc2 = std::make_shared<DemDtc>(g_dtcConfig2);
    auto dtc3 = std::make_shared<DemDtc>(g_dtcConfig3);
    ara::core::Vector<DemDtc::Ptr> returned = {dtc1, dtc2, dtc3};

    EXPECT_CALL(dem, GetDTCsFilteredBy(_, _)).WillOnce(Return(returned));

    ByteVector dtcAndStatusRecord1{0x00u, 0x00u, 0x00u, 0x07u, dtc1->GetStatus().Get()};
    ByteVector dtcAndStatusRecord2{0x00u, 0x00u, 0x00u, 0x08u, dtc1->GetStatus().Get()};
    ByteVector dtcAndStatusRecord3{0x00u, 0x00u, 0x00u, 0x09u, dtc1->GetStatus().Get()};
    ByteVector expected{0x59u, 0x02u, 0xFFu};
    expected.insert(expected.end(), dtcAndStatusRecord1.begin(), dtcAndStatusRecord1.end());
    expected.insert(expected.end(), dtcAndStatusRecord2.begin(), dtcAndStatusRecord2.end());
    expected.insert(expected.end(), dtcAndStatusRecord3.begin(), dtcAndStatusRecord3.end());

    // We can asume any status mask like 0xFF, because filtering is tested elsewhere and assumed working!
    ByteVector payload{UdsServices::kReadDTCInformation, 0x02u, 0xFFu};
    UdsMessageExt request{0xDECE, 0xA5ED, payload};

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected));
}

TEST_F(ReadDTCInformationTest, NoDTCFoundForRequestedValue0x04)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcByDtcNumberConfig, dem};

    EXPECT_CALL(dem, GetDTCBy(_)).WillOnce(Return(ara::core::Optional<DemDtc::Ptr>{}));

    ByteVector payload{UdsServices::kReadDTCInformation, 0x04u, 0x00u, 0x00u, 0x00u, 0x07u, 0x42u};
    UdsMessageExt request{0xDECE, 0xA5ED, payload};
    const auto& expected = request.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected.GetPayload()));
}

TEST_F(ReadDTCInformationTest, reportOneSnapshotRecordFromDTCFor0x04)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcByDtcNumberConfig, dem};

    uint8_t recordNumber = 0x42;
    auto freezeFrame = std::make_shared<FreezeFrameSnapshotDataMock>(recordNumber, RecordTriggerEnum::TEST_FAILED);
    auto dtc1 = std::make_shared<DemDtc>(g_dtcConfig1);
    dtc1->SetFFRef(freezeFrame);

    ByteVector dtcAndStatusRecord1{0x00u, 0x00u, 0x00u, 0x07u, dtc1->GetStatus().Get()};
    ara::core::Vector<uint8_t> returnedSnapshotData{0x13, 0x37, 0x73, 0x31};
    auto returnedIdentifierCount = returnedSnapshotData.size();

    ByteVector expected{0x59u, 0x04u};
    expected.insert(expected.end(), dtcAndStatusRecord1.begin(), dtcAndStatusRecord1.end());
    expected.push_back(recordNumber);
    expected.push_back(returnedIdentifierCount);
    expected.insert(expected.end(), returnedSnapshotData.begin(), returnedSnapshotData.end());

    ByteVector payload{UdsServices::kReadDTCInformation, 0x04u, 0x00u, 0x00u, 0x00u, 0x07u};
    payload.push_back(recordNumber);
    UdsMessageExt request{0xDECE, 0xA5ED, payload};

    EXPECT_CALL(dem, GetDTCBy(_)).WillOnce(Return(ara::core::Optional<DemDtc::Ptr>{dtc1}));
    EXPECT_CALL(*freezeFrame, GetSnapshotData()).Times(1).WillOnce(Return(returnedSnapshotData));
    EXPECT_CALL(*freezeFrame, getDidCount()).Times(1).WillOnce(Return(returnedIdentifierCount));

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected));
}

TEST_F(ReadDTCInformationTest, reportOneSnapshotRecordFromTwoAvailableFor0x04)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcByDtcNumberConfig, dem};

    uint8_t anotherRecordNumber = 0x41;
    auto anotherFreezeFrame
        = std::make_shared<FreezeFrameSnapshotDataMock>(anotherRecordNumber, RecordTriggerEnum::TEST_FAILED);
    uint8_t recordNumber = 0x42;
    auto freezeFrame = std::make_shared<FreezeFrameSnapshotDataMock>(recordNumber, RecordTriggerEnum::TEST_FAILED);
    auto dtc1 = std::make_shared<DemDtc>(g_dtcConfig1);
    dtc1->SetFFRef(anotherFreezeFrame);
    dtc1->SetFFRef(freezeFrame);

    ByteVector dtcAndStatusRecord1{0x00u, 0x00u, 0x00u, 0x07u, dtc1->GetStatus().Get()};
    ara::core::Vector<uint8_t> returnedSnapshotData{0x13, 0x37, 0x73, 0x31};
    auto returnedIdentifierCount = returnedSnapshotData.size();

    ByteVector expected{0x59u, 0x04u};
    expected.insert(expected.end(), dtcAndStatusRecord1.begin(), dtcAndStatusRecord1.end());
    expected.push_back(recordNumber);
    expected.push_back(returnedIdentifierCount);
    expected.insert(expected.end(), returnedSnapshotData.begin(), returnedSnapshotData.end());

    ByteVector payload{UdsServices::kReadDTCInformation, 0x04u, 0x00u, 0x00u, 0x00u, 0x07u};
    payload.push_back(recordNumber);
    UdsMessageExt request{0xDECE, 0xA5ED, payload};

    EXPECT_CALL(dem, GetDTCBy(_)).WillOnce(Return(ara::core::Optional<DemDtc::Ptr>{dtc1}));
    EXPECT_CALL(*freezeFrame, GetSnapshotData()).Times(1).WillOnce(Return(returnedSnapshotData));
    EXPECT_CALL(*freezeFrame, getDidCount()).Times(1).WillOnce(Return(returnedIdentifierCount));

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected));
}

TEST_F(ReadDTCInformationTest, reportAllSnapshotRecordsFromTwoAvailableFor0x04)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcByDtcNumberConfig, dem};

    uint8_t anotherRecordNumber = 0x41;
    auto anotherFreezeFrame
        = std::make_shared<FreezeFrameSnapshotDataMock>(anotherRecordNumber, RecordTriggerEnum::TEST_FAILED);
    uint8_t recordNumber = 0x42;
    auto freezeFrame = std::make_shared<FreezeFrameSnapshotDataMock>(recordNumber, RecordTriggerEnum::TEST_FAILED);
    auto dtc1 = std::make_shared<DemDtc>(g_dtcConfig1);
    dtc1->SetFFRef(anotherFreezeFrame);
    dtc1->SetFFRef(freezeFrame);

    ByteVector dtcAndStatusRecord1{0x00u, 0x00u, 0x00u, 0x07u, dtc1->GetStatus().Get()};
    ara::core::Vector<uint8_t> returnedSnapshotData{0x13, 0x37, 0x73, 0x31};
    auto returnedIdentifierCount = returnedSnapshotData.size();

    ByteVector expected{0x59u, 0x04u};
    expected.insert(expected.end(), dtcAndStatusRecord1.begin(), dtcAndStatusRecord1.end());
    expected.push_back(anotherRecordNumber);
    expected.push_back(returnedIdentifierCount);
    expected.insert(expected.end(), returnedSnapshotData.begin(), returnedSnapshotData.end());
    expected.push_back(recordNumber);
    expected.push_back(returnedIdentifierCount);
    expected.insert(expected.end(), returnedSnapshotData.begin(), returnedSnapshotData.end());

    ByteVector payload{UdsServices::kReadDTCInformation, 0x04u, 0x00u, 0x00u, 0x00u, 0x07u};
    payload.push_back(0xff);
    UdsMessageExt request{0xDECE, 0xA5ED, payload};

    EXPECT_CALL(dem, GetDTCBy(_)).WillOnce(Return(ara::core::Optional<DemDtc::Ptr>{dtc1}));
    EXPECT_CALL(*anotherFreezeFrame, GetSnapshotData()).Times(1).WillRepeatedly(Return(returnedSnapshotData));
    EXPECT_CALL(*anotherFreezeFrame, getDidCount()).Times(1).WillRepeatedly(Return(returnedIdentifierCount));
    EXPECT_CALL(*freezeFrame, GetSnapshotData()).Times(1).WillRepeatedly(Return(returnedSnapshotData));
    EXPECT_CALL(*freezeFrame, getDidCount()).Times(1).WillRepeatedly(Return(returnedIdentifierCount));

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected));
}

TEST_F(ReadDTCInformationTest, reportNoSnapshotRecordFromTwoAvailableFor0x04)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcByDtcNumberConfig, dem};

    uint8_t anotherRecordNumber = 0x41;
    auto anotherFreezeFrame
        = std::make_shared<FreezeFrameSnapshotDataMock>(anotherRecordNumber, RecordTriggerEnum::TEST_FAILED);
    uint8_t recordNumber = 0x42;
    auto freezeFrame = std::make_shared<FreezeFrameSnapshotDataMock>(recordNumber, RecordTriggerEnum::TEST_FAILED);
    auto dtc1 = std::make_shared<DemDtc>(g_dtcConfig1);
    dtc1->SetFFRef(anotherFreezeFrame);
    dtc1->SetFFRef(freezeFrame);
    uint8_t falseRecordNumber = 0x43;

    ByteVector dtcAndStatusRecord1{0x00u, 0x00u, 0x00u, 0x07u, dtc1->GetStatus().Get()};

    ByteVector expected{0x59u, 0x04u};
    expected.insert(expected.end(), dtcAndStatusRecord1.begin(), dtcAndStatusRecord1.end());

    ByteVector payload{UdsServices::kReadDTCInformation, 0x04u, 0x00u, 0x00u, 0x00u, 0x07u};
    payload.push_back(falseRecordNumber);
    UdsMessageExt request{0xDECE, 0xA5ED, payload};

    EXPECT_CALL(dem, GetDTCBy(_)).WillOnce(Return(ara::core::Optional<DemDtc::Ptr>{dtc1}));
    EXPECT_CALL(*freezeFrame, GetSnapshotData()).Times(0);
    EXPECT_CALL(*freezeFrame, getDidCount()).Times(0);

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected));
}

TEST_F(ReadDTCInformationTest, reportOneSnapshotRecordWithMoreThan255DIDsFor0x04)
{
    // arrange
    DemInterfaceMock dem{};
    ReadDTCInformation readDTC{g_ReadDtcByDtcNumberConfig, dem};

    uint8_t anotherRecordNumber = 0x41;
    auto anotherFreezeFrame
        = std::make_shared<FreezeFrameSnapshotDataMock>(anotherRecordNumber, RecordTriggerEnum::TEST_FAILED);
    uint8_t recordNumber = 0x42;
    auto freezeFrame = std::make_shared<FreezeFrameSnapshotDataMock>(recordNumber, RecordTriggerEnum::TEST_FAILED);
    auto dtc1 = std::make_shared<DemDtc>(g_dtcConfig1);
    dtc1->SetFFRef(anotherFreezeFrame);
    dtc1->SetFFRef(freezeFrame);

    ByteVector dtcAndStatusRecord1{0x00u, 0x00u, 0x00u, 0x07u, dtc1->GetStatus().Get()};
    ara::core::Vector<uint8_t> returnedSnapshotData{0x13, 0x37, 0x73, 0x31};
    uint32_t returnedIdentifierCount = 0x00;

    ByteVector expected{0x59u, 0x04u};
    expected.insert(expected.end(), dtcAndStatusRecord1.begin(), dtcAndStatusRecord1.end());
    expected.push_back(recordNumber);
    expected.push_back(returnedIdentifierCount);
    expected.insert(expected.end(), returnedSnapshotData.begin(), returnedSnapshotData.end());

    ByteVector payload{UdsServices::kReadDTCInformation, 0x04u, 0x00u, 0x00u, 0x00u, 0x07u};
    payload.push_back(recordNumber);
    UdsMessageExt request{0xDECE, 0xA5ED, payload};

    EXPECT_CALL(dem, GetDTCBy(_)).WillOnce(Return(ara::core::Optional<DemDtc::Ptr>{dtc1}));
    EXPECT_CALL(*freezeFrame, GetSnapshotData()).Times(1).WillOnce(Return(returnedSnapshotData));
    EXPECT_CALL(*freezeFrame, getDidCount()).Times(1).WillOnce(Return(512));

    // act
    Conversation conversation{ConversationManager::Ptr(), nullptr, 0, 0, 0};
    auto response = readDTC.HandleMessage(request, conversation);
    auto actual = response.response_message.GetPayload();

    // assert
    ASSERT_THAT(actual, ContainerEq(expected));
}
