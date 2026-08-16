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

#include "boost/property_tree/ptree.hpp"

#include "gmock/gmock.h"
#include "gtest/gtest.h"
using ::testing::_;

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "ara/diag/uds_transport/uds_message.h"
using ara::diag::uds_transport::UdsMessage;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "dcm/service/processors/did_handler.h"
using ara::diag::dcm::service::DidHandler;
using ara::diag::dcm::service::DidStatus;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "service/processors/0x2e_write_did.h"
using ara::diag::dcm::service::WriteDid;
#include "test/stub_did_handler.h"
using ara::diag::test::DidHandlerStub;
#include "test/stub_plugin_factory.h"
using ara::diag::test::PluginFactoryStub;

namespace
{
class MockDidHandler : public DidHandlerStub
{
public:
    using DidHandlerStub::DidHandlerStub;
    virtual ~MockDidHandler() = default;

    MOCK_METHOD1(HandleWriteDid, WriteDidResult(const ByteVector& data_rec));
    MOCK_CONST_METHOD1(IsWriteDidSupportedInSession, bool(const SessionType session));
    // MOCK_CONST_METHOD0(GetDataSize, size_t(void));
    MOCK_CONST_METHOD1(IsDataRecordValid, WriteDidResult(const ByteVector&));
};

class TestWriteDid : public WriteDid
{
public:
    using WriteDid::WriteDid;
    virtual ~TestWriteDid() = default;

    template <class T>
    void AddLookupTableEntry(const unsigned id, T& handler)
    {
        lookup_table_.AddEntry(id, handler);
    }
};

class WriteDidMock : public WriteDid
{
public:
    using WriteDid::WriteDid;
    MOCK_CONST_METHOD1(IsServiceSupportedInActiveSession, bool(const SessionType&));
};

struct WriteDidFixture : ara::diag::internal::test::DiagBaseTest
{
    WriteDidFixture()
        : config_(StringToPropertyTree(R"..({ "multiplexer": [], "allowedSessions": [1,2,3,4] }).."))
        , conversation_(ConversationManager::Ptr(), nullptr, 0, 0, 0)
        , service_processor_(new TestWriteDid(root_factory_, config_))
    { }

    // put in any custom data members that you need
    boost::property_tree::ptree config_;

    Conversation conversation_;

    const UdsMessage::Address sourceAddress_ = 0xAFFE;
    const UdsMessage::Address targetAddress_ = 0xCAFE;
    const uint8_t serviceId_ = UdsServices::kWriteDataByIdentifier;

    std::unique_ptr<TestWriteDid> service_processor_;
    PluginFactoryStub root_factory_;
};
}  // namespace

TEST_F(WriteDidFixture, HandleMessage_CorrectDid)
{
    auto h1 = std::make_shared<MockDidHandler>(1);
    EXPECT_CALL(*h1, IsDataRecordValid(::testing::_))
        .WillOnce(::testing::Return(DidHandler::WriteDidResult{DidStatus::kEDidNoError}));

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // DID MSB
        0x00,
        // DID LSB
        0x01,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    // DID MSB, DID LSB
    const ByteVector responsePayload{0x00, 0x01};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    DidHandler::WriteDidResult res{DidStatus::kEDidNoError};

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    ByteVector data{0xEF, 0xEF, 0xEF, 0xEF, 0xEF, 0xEF};

    EXPECT_CALL(*h1, HandleWriteDid(data)).Times(1).WillOnce(::testing::Return(res));
    EXPECT_CALL(*h1, IsWriteDidSupportedInSession(::testing::_)).Times(1).WillOnce(::testing::Return(true));
    //  EXPECT_CALL(*h1, GetDataSize()).Times(1).WillOnce(::testing::Return(6));
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(WriteDidFixture, HandleMessage_TotalLengthTooShort)
{
    auto h1 = std::make_shared<MockDidHandler>(1);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // DID MSB
        0x00,
        // DID LSB
        0x01,
        // DataRec
        0xEF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    // const auto& expected_message =
    // request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    ByteVector data{0xEF, 0xEF, 0xEF, 0xEF, 0xEF, 0xEF};

    EXPECT_CALL(*h1, IsWriteDidSupportedInSession(::testing::_)).Times(1).WillOnce(::testing::Return(true));
    //  EXPECT_CALL(*h1, GetDataSize()).Times(1).WillOnce(::testing::Return(2));  // actually 1 would be correct
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    //  EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(WriteDidFixture, HandleMessage_SidNotSupportedInActiveSession)
{
    WriteDidMock service_processor(root_factory_, config_);
    const ByteVector payload{serviceId_,
        // DID MSB
        0x00,
        // DID LSB
        0x01,
        // DataRec
        0xEF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kServiceNotSupportedInActiveSession);

    EXPECT_CALL(service_processor, IsServiceSupportedInActiveSession(_)).WillOnce(::testing::Return(false));

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(WriteDidFixture, HandleMessage_WrongDid)
{
    const ByteVector payload{serviceId_, 0xAB, 0xCD, 0xEF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(WriteDidFixture, HandleMessage_WriteUnsuccessful)
{
    auto h1 = std::make_shared<MockDidHandler>(1);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // DID MSB
        0x00,
        // DID LSB
        0x01,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kGeneralProgrammingFailure);

    DidHandler::WriteDidResult res{DidStatus::kEDidWriteUnsuccessful};

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    ByteVector data{0xEF, 0xEF, 0xEF, 0xEF, 0xEF, 0xEF};
    EXPECT_CALL(*h1, HandleWriteDid(data)).Times(1).WillOnce(::testing::Return(res));
    EXPECT_CALL(*h1, IsDataRecordValid(::testing::_))
        .WillOnce(::testing::Return(DidHandler::WriteDidResult{DidStatus::kEDidNoError}));
    EXPECT_CALL(*h1, IsWriteDidSupportedInSession(SessionType::kDefault)).Times(1).WillOnce(::testing::Return(true));
    //  EXPECT_CALL(*h1, GetDataSize()).Times(1).WillOnce(::testing::Return(6));

    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(WriteDidFixture, HandleMessage_MessageTooShort)
{
    const ByteVector payload{serviceId_, 0x00};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(WriteDidFixture, HandleMessage_DataRecNotValid)
{
    auto h1 = std::make_shared<MockDidHandler>(1);

    EXPECT_CALL(*h1, IsWriteDidSupportedInSession(SessionType::kDefault)).WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, IsDataRecordValid(::testing::_))
        .WillOnce(::testing::Return(DidHandler::WriteDidResult{DidStatus::kEDidDataInvalid}));
    //  EXPECT_CALL(*h1, GetDataSize()).WillOnce(::testing::Return(6));

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // DID MSB
        0x00,
        // DID LSB
        0x01,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    ByteVector data{0xEF, 0xEF, 0xEF, 0xEF, 0xEF, 0xEF};

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(WriteDidFixture, HandleMessage_NotSupportedInActiveSession)
{
    auto h1 = std::make_shared<MockDidHandler>(1);

    EXPECT_CALL(*h1, IsWriteDidSupportedInSession(SessionType::kDefault)).Times(1).WillOnce(::testing::Return(false));

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_, 0x00, 0x01, 0xAA, 0xBB};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(WriteDidFixture, HandleMessage_DidHandlerMissing)
{
    auto h1 = std::make_shared<MockDidHandler>(1);
    EXPECT_CALL(*h1, IsDataRecordValid(::testing::_))
        .WillOnce(::testing::Return(DidHandler::WriteDidResult{DidStatus::kEDidNoError}));

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // DID MSB
        0x00,
        // DID LSB
        0x01,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF,
        // DataRec
        0xEF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kConditionsNotCorrect);

    DidHandler::WriteDidResult res{DidStatus::kEDidHandlerNotAvailable};

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    ByteVector data{0xEF, 0xEF, 0xEF, 0xEF, 0xEF, 0xEF};

    EXPECT_CALL(*h1, HandleWriteDid(data)).Times(1).WillOnce(::testing::Return(res));
    EXPECT_CALL(*h1, IsWriteDidSupportedInSession(::testing::_)).Times(1).WillOnce(::testing::Return(true));
    //  EXPECT_CALL(*h1, GetDataSize()).Times(1).WillOnce(::testing::Return(6));
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(WriteDidFixture, HandleMessage_WrongSID)
{
    const ByteVector payload{UdsServices::kReadMemoryByAddress};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};

    ServiceProcessor::Response result{true, {0xDEAD, 0xBEEF}};
    EXPECT_THROW(
        result = service_processor_->CheckAndHandleMessage(request_message, conversation_), std::runtime_error);
}

TEST_F(WriteDidFixture, GetName)
{
    EXPECT_EQ(service_processor_->GetName(), "WriteDID");
}
