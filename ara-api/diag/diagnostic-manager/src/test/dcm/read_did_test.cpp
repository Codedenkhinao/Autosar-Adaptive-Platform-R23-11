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

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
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
#include "test/stub_did_handler.h"
using ara::diag::test::DidHandlerStub;
#include "test/stub_plugin_factory.h"
using ara::diag::test::PluginFactoryStub;

#include "service/processors/0x22_read_did.h"
using ara::diag::dcm::service::ReadDid;

using ::testing::_;

namespace
{
class MockDidHandler : public DidHandlerStub
{
public:
    using DidHandlerStub::DidHandlerStub;
    virtual ~MockDidHandler() = default;

    MOCK_METHOD0(HandleReadDid, ReadDidResult());
    MOCK_CONST_METHOD1(IsReadDidSupportedInSession, bool(const SessionType session));
};

class TestReadDid : public ReadDid
{
public:
    using ReadDid::ReadDid;
    virtual ~TestReadDid() = default;

    template <class T>
    void AddLookupTableEntry(const unsigned id, T& handler)
    {
        lookup_table_.AddEntry(id, handler);
    }
};

class ReadDidMock : public ReadDid
{
public:
    using ReadDid::ReadDid;
    MOCK_CONST_METHOD1(IsServiceSupportedInActiveSession, bool(const SessionType&));
};

struct ReadDidFixture : ara::diag::internal::test::DiagBaseTest
{
    ReadDidFixture()
        : config_(StringToPropertyTree(R"..({ "multiplexer": [], "allowedSessions": [1,2,3,4] }).."))
        , conversation_(ConversationManager::Ptr(), nullptr, 0, 0, 0)
        , service_processor_(new TestReadDid(root_factory_, config_))
    { }

    const UdsMessage::Address sourceAddress_ = 0xAFFE;
    const UdsMessage::Address targetAddress_ = 0xCAFE;
    const uint8_t serviceId_ = UdsServices::kReadDataByIdentifier;

    boost::property_tree::ptree config_;

    Conversation conversation_;

    std::unique_ptr<TestReadDid> service_processor_;
    PluginFactoryStub root_factory_;
};
}  // namespace

TEST_F(ReadDidFixture, HandleMessage_Good)
{
    auto h1 = std::make_shared<MockDidHandler>(1);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));
    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0002, h1));

    const ByteVector payload{serviceId_, 0x00, 0x01};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{0x00, 0x01, 0x11, 0x22, 0x33, 0x44};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, request_message};

    DidHandler::ReadDidResult res{DidStatus::kEDidNoError, {0x11, 0x22, 0x33, 0x44}};

    EXPECT_CALL(*h1, HandleReadDid()).Times(1).WillOnce(::testing::Return(res));
    EXPECT_CALL(*h1, IsReadDidSupportedInSession(::testing::_)).Times(1).WillOnce(::testing::Return(true));
    EXPECT_NO_THROW(result = service_processor_->HandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ReadDidFixture, HandleMessage_SidNotSuppotedInActiveSession)
{
    ReadDidMock service_processor{root_factory_, config_};

    const ByteVector payload{serviceId_, 0x00, 0x01};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kServiceNotSupportedInActiveSession);

    ServiceProcessor::Response result{false, request_message};

    EXPECT_CALL(service_processor, IsServiceSupportedInActiveSession(_)).WillOnce(::testing::Return(false));

    EXPECT_NO_THROW(result = service_processor.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ReadDidFixture, HandleMessage_WrongDid)
{
    auto h1 = std::make_shared<MockDidHandler>(1);
    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));
    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0002, h1));

    const ByteVector payload{serviceId_, 0x00, 0x03};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    ServiceProcessor::Response result{false, UdsMessageExt(0xDEAD, 0xBEEF)};

    EXPECT_CALL(*h1, HandleReadDid()).Times(0);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ReadDidFixture, HandleMessage_MessageTooShort)
{
    const ByteVector payload{serviceId_, 0x00};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    ServiceProcessor::Response result{false, request_message};
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ReadDidFixture, HandleMessage_WrongSID)
{
    const ByteVector payload{UdsServices::kReadMemoryByAddress};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};

    EXPECT_THROW(service_processor_->CheckAndHandleMessage(request_message, conversation_), std::runtime_error);
}

TEST_F(ReadDidFixture, HandleMessage_NotSupportedInActiveSession_OneDid)
{
    auto h1 = std::make_shared<MockDidHandler>(1);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_, 0x00, 0x01};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    ServiceProcessor::Response result{false, request_message};

    EXPECT_CALL(*h1, IsReadDidSupportedInSession(SessionType::kDefault)).Times(1).WillOnce(::testing::Return(false));
    EXPECT_NO_THROW(result = service_processor_->HandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ReadDidFixture, HandleMessage_NotSupportedInActiveSession_TwoDids)
{
    auto h1 = std::make_shared<MockDidHandler>(1);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));
    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0002, h1));

    const ByteVector payload{serviceId_, 0x00, 0x01, 0x00, 0x02};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    ServiceProcessor::Response result{false, request_message};

    EXPECT_CALL(*h1, IsReadDidSupportedInSession(SessionType::kDefault))
        .Times(2)
        .WillRepeatedly(::testing::Return(false));
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ReadDidFixture, HandleMessage_OneDid_NotSupportedInActiveSession_OneDid_SupportedInActiveSession)
{
    auto h1 = std::make_shared<MockDidHandler>(1);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));
    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0002, h1));

    const ByteVector payload{serviceId_, 0x00, 0x01, 0x00, 0x02};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{0x00, 0x02, 0x11, 0x22, 0x33, 0x44};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, request_message};

    DidHandler::ReadDidResult res{DidStatus::kEDidNoError, {0x11, 0x22, 0x33, 0x44}};

    EXPECT_CALL(*h1, IsReadDidSupportedInSession(SessionType::kDefault))
        .Times(2)
        .WillOnce(::testing::Return(false))
        .WillOnce(::testing::Return(true));

    EXPECT_CALL(*h1, HandleReadDid()).Times(1).WillOnce(::testing::Return(res));

    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ReadDidFixture, HandleMessage_TwoDids_OneDidHandlerMissing)
{
    auto h1 = std::make_shared<MockDidHandler>(1);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));
    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0002, h1));

    const ByteVector payload{serviceId_, 0x00, 0x01, 0x00, 0x02};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kConditionsNotCorrect);

    ServiceProcessor::Response result{false, request_message};

    DidHandler::ReadDidResult res{DidStatus::kEDidNoError, {0x11, 0x22, 0x33, 0x44}};
    DidHandler::ReadDidResult res2{DidStatus::kEDidHandlerNotAvailable, {}};

    EXPECT_CALL(*h1, IsReadDidSupportedInSession(SessionType::kDefault))
        .Times(2)
        .WillRepeatedly(::testing::Return(true));

    EXPECT_CALL(*h1, HandleReadDid()).Times(2).WillOnce(::testing::Return(res)).WillOnce(::testing::Return(res2));

    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ReadDidFixture, HandleMessage_ReadTwoDids)
{
    auto h1 = std::make_shared<MockDidHandler>(1);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));
    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0002, h1));

    const ByteVector payload{serviceId_, 0x00, 0x01, 0x00, 0x02};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{0x00, 0x01, 0x11, 0x22, 0x33, 0x44, 0x00, 0x02, 0x12, 0x23, 0x34, 0x45};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, request_message};

    DidHandler::ReadDidResult res1{DidStatus::kEDidNoError, {0x11, 0x22, 0x33, 0x44}};
    DidHandler::ReadDidResult res2{DidStatus::kEDidNoError, {0x12, 0x23, 0x34, 0x45}};

    EXPECT_CALL(*h1, IsReadDidSupportedInSession(SessionType::kDefault))
        .Times(2)
        .WillRepeatedly(::testing::Return(true));

    EXPECT_CALL(*h1, HandleReadDid()).Times(2).WillOnce(::testing::Return(res1)).WillOnce(::testing::Return(res2));

    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}
