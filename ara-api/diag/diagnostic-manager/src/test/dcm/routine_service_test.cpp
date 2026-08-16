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

#include "service/processors/0x31_routine_service.h"
using ara::diag::dcm::service::RoutineService;
using ara::diag::dcm::service::RoutineServiceSubFunction;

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
#include "dcm/service/processors/routine_handler.h"
using ara::diag::dcm::service::RoutineHandler;
using ara::diag::dcm::service::RoutineStatus;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "test/stub_plugin_factory.h"
using ara::diag::test::PluginFactoryStub;

namespace
{
class MockRoutineHandler : public RoutineHandler
{
public:
    using RoutineHandler::RoutineHandler;
    virtual ~MockRoutineHandler() = default;

    MOCK_METHOD1(HandleStart, RoutineResult(const ByteVector& request));
    MOCK_METHOD1(HandleStop, RoutineResult(const ByteVector& request));
    MOCK_METHOD1(HandleRequestResult, RoutineResult(const ByteVector& request));
    MOCK_METHOD1(ChkStartRoutineServiceRequestValid, RoutineResult(const ByteVector& request));
    MOCK_METHOD1(ChkStopRoutineServiceRequestValid, RoutineResult(const ByteVector& request));
    MOCK_METHOD1(IsRoutineSupportedInSession, bool(SessionType session));
    MOCK_METHOD1(IsSubFunctionSupported, bool(RoutineServiceSubFunction sub_function));
    MOCK_CONST_METHOD1(IsServiceSupportedInActiveSession, bool(const SessionType&));
};

class TestRoutineService : public RoutineService
{
public:
    using RoutineService::RoutineService;
    virtual ~TestRoutineService() = default;

    void AddLookupTableEntry(const unsigned id, std::shared_ptr<MockRoutineHandler>& handler)
    {
        lookup_table_.AddEntry(id, handler);
    }
};

struct RoutineServiceFixture : ara::diag::internal::test::DiagBaseTest
{
    RoutineServiceFixture()
        : conversation_manager_(std::make_shared<ConversationManager>(
            (StringToPropertyTree(R"..({ "WorkerThreads": 0, "cmwDiagStatusSvcInstId": 100, "p2Timings": [] }).."))))
        , config_(StringToPropertyTree(R"..({ "multiplexer": [], "allowedSessions": [2,3,4] }).."))
        , conversation_(conversation_manager_, nullptr, 0, 0, 0)
        , service_processor_(new TestRoutineService(root_factory_, config_))
    { }

    std::shared_ptr<ConversationManager> conversation_manager_;

    boost::property_tree::ptree config_;

    const UdsMessage::Address sourceAddress_{0xAFFE};
    const UdsMessage::Address targetAddress_{0xCAFE};
    const uint8_t serviceId_{UdsServices::kRoutineService};

    Conversation conversation_;

    PluginFactoryStub root_factory_;
    std::unique_ptr<TestRoutineService> service_processor_;
};
}  // namespace

TEST_F(RoutineServiceFixture, HandleMessage_RoutineServiceNotAllowedInDefaultSession)
{
    auto h1 = std::make_shared<MockRoutineHandler>(0x01);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // Subfunction: StartRoutine
        0x01,
        // RoutineId HB
        0x00,
        // RoutineId LB
        0x01};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kServiceNotSupportedInActiveSession);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    conversation_.ChangeSession(SessionType::kDefault);

    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(RoutineServiceFixture, HandleMessage_StartRoutine_NoRequest_Good)
{
    auto h1 = std::make_shared<MockRoutineHandler>(0x01);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // Subfunction: StartRoutine
        0x01,
        // RoutineId HB
        0x00,
        // RoutineId LB
        0x01};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{0x00, 0x01};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    ByteVector b1 = {};

    RoutineHandler::RoutineResult res{RoutineStatus::kERoutineNoError, {}};

    EXPECT_CALL(*h1, IsSubFunctionSupported(RoutineServiceSubFunction::kStartRoutine))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, IsRoutineSupportedInSession(SessionType::kExtendedDiagnostic))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, ChkStartRoutineServiceRequestValid(b1)).Times(1).WillOnce(::testing::Return(res));
    EXPECT_CALL(*h1, HandleStart(b1)).Times(1).WillOnce(::testing::Return(res));

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(RoutineServiceFixture, HandleMessage_StartRoutine_RoutineHandleMissing)
{
    auto h1 = std::make_shared<MockRoutineHandler>(0x01);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // Subfunction: StartRoutine
        0x01,
        // RoutineId HB
        0x00,
        // RoutineId LB
        0x01};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kConditionsNotCorrect);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    ByteVector b1 = {};

    RoutineHandler::RoutineResult res{RoutineStatus::kERoutineNoError, {}};

    RoutineHandler::RoutineResult res2{RoutineStatus::kERoutineHandlerNotAvailable, {}};

    EXPECT_CALL(*h1, IsSubFunctionSupported(RoutineServiceSubFunction::kStartRoutine))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, IsRoutineSupportedInSession(SessionType::kExtendedDiagnostic))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, ChkStartRoutineServiceRequestValid(b1)).Times(1).WillOnce(::testing::Return(res));
    EXPECT_CALL(*h1, HandleStart(b1)).Times(1).WillOnce(::testing::Return(res2));

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(RoutineServiceFixture, HandleMessage_StartRoutine_NoRequest_NotSupportedInActiveSession)
{
    auto h1 = std::make_shared<MockRoutineHandler>(0x01);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // Subfunction: StartRoutine
        0x01,
        // RoutineId HB
        0x00,
        // RoutineId LB
        0x01};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    ByteVector b1 = {};

    RoutineHandler::RoutineResult res{RoutineStatus::kERoutineNoError, {}};

    EXPECT_CALL(*h1, IsRoutineSupportedInSession(SessionType::kExtendedDiagnostic))
        .Times(1)
        .WillOnce(::testing::Return(false));

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(RoutineServiceFixture, HandleMessage_StartRoutine_SubFunctionNotSupported)
{
    auto h1 = std::make_shared<MockRoutineHandler>(0x01);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // Subfunction: StartRoutine
        0x01,
        // RoutineId HB
        0x00,
        // RoutineId LB
        0x01};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    EXPECT_CALL(*h1, IsRoutineSupportedInSession(SessionType::kExtendedDiagnostic))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, IsSubFunctionSupported(RoutineServiceSubFunction::kStartRoutine))
        .Times(1)
        .WillOnce(::testing::Return(false));

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(RoutineServiceFixture, HandleMessage_StartRoutine_Request_Good)
{
    auto h1 = std::make_shared<MockRoutineHandler>(0x01);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // Subfunction: StartRoutine
        0x01,
        // RoutineId HB
        0x00,
        // RoutineId LB
        0x01,
        // Request
        0xAB};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{0x00, 0x01};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    ByteVector b1 = {0xAB}; /* Request */

    RoutineHandler::RoutineResult res{RoutineStatus::kERoutineNoError, {}};

    EXPECT_CALL(*h1, IsSubFunctionSupported(RoutineServiceSubFunction::kStartRoutine))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, IsRoutineSupportedInSession(SessionType::kExtendedDiagnostic))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, ChkStartRoutineServiceRequestValid(b1)).Times(1).WillOnce(::testing::Return(res));
    EXPECT_CALL(*h1, HandleStart(b1)).Times(1).WillOnce(::testing::Return(res));

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(RoutineServiceFixture, HandleMessage_StartRoutine_Request_Invalid)
{
    auto h1 = std::make_shared<MockRoutineHandler>(0x01);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // Subfunction: StartRoutine
        0x01,
        // RoutineId HB
        0x00,
        // RoutineId LB
        0x01,
        // Request
        0xAB};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    ByteVector b1 = {0xAB}; /* Request */

    RoutineHandler::RoutineResult res{RoutineStatus::kERoutineRequestInvalid, {}};

    EXPECT_CALL(*h1, IsSubFunctionSupported(RoutineServiceSubFunction::kStartRoutine))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, IsRoutineSupportedInSession(SessionType::kExtendedDiagnostic))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, ChkStartRoutineServiceRequestValid(b1)).Times(1).WillOnce(::testing::Return(res));

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(RoutineServiceFixture, HandleMessage_StopRoutine_Request_Good)
{
    auto h1 = std::make_shared<MockRoutineHandler>(0x01);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // Subfunction: StopRoutine
        0x02,
        // RoutineId HB
        0x00,
        // RoutineId LB
        0x01,
        // Request
        0xCD};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{0x00, 0x01};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    ByteVector b1 = {0xCD}; /* Request */

    RoutineHandler::RoutineResult res{RoutineStatus::kERoutineNoError, {}};

    EXPECT_CALL(*h1, IsSubFunctionSupported(RoutineServiceSubFunction::kStopRoutine))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, IsRoutineSupportedInSession(SessionType::kExtendedDiagnostic))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, ChkStopRoutineServiceRequestValid(b1)).Times(1).WillOnce(::testing::Return(res));
    EXPECT_CALL(*h1, HandleStop(b1)).Times(1).WillOnce(::testing::Return(res));

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(RoutineServiceFixture, HandleMessage_StopRoutine_Request_Invalid)
{
    auto h1 = std::make_shared<MockRoutineHandler>(0x01);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // Subfunction: StopRoutine
        0x02,
        // RoutineId HB
        0x00,
        // RoutineId LB
        0x01,
        // Request
        0xBC};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    ByteVector b1 = {0xBC}; /* Request */

    RoutineHandler::RoutineResult res{RoutineStatus::kERoutineRequestInvalid, {}};

    EXPECT_CALL(*h1, IsSubFunctionSupported(RoutineServiceSubFunction::kStopRoutine))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, IsRoutineSupportedInSession(SessionType::kExtendedDiagnostic))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, ChkStopRoutineServiceRequestValid(b1)).Times(1).WillOnce(::testing::Return(res));

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(RoutineServiceFixture, HandleMessage_RequestResultRoutine_NoRequest_WithResult_Good)
{
    auto h1 = std::make_shared<MockRoutineHandler>(0x01);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // Subfunction: RequestResultRoutine
        0x03,
        // RoutineId HB
        0x00,
        // RoutineId LB
        0x01};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{0x00, 0x01, 0x11, 0x22};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    RoutineHandler::RoutineResult res{RoutineStatus::kERoutineNoError, {0x11, 0x22}};

    EXPECT_CALL(*h1, IsSubFunctionSupported(RoutineServiceSubFunction::kRequestRoutineResults))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, IsRoutineSupportedInSession(SessionType::kExtendedDiagnostic))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, HandleRequestResult(testing::_)).Times(1).WillOnce(::testing::Return(res));

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(RoutineServiceFixture, HandleMessage_RequestResultRoutine_RoutineError)
{
    auto h1 = std::make_shared<MockRoutineHandler>(0x01);

    EXPECT_NO_THROW(service_processor_->AddLookupTableEntry(0x0001, h1));

    const ByteVector payload{serviceId_,
        // Subfunction: RequestResultRoutine
        0x03,
        // RoutineId HB
        0x00,
        // RoutineId LB
        0x01};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kGeneralProgrammingFailure);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    RoutineHandler::RoutineResult res{RoutineStatus::kERoutineInternalError, {}};

    EXPECT_CALL(*h1, IsSubFunctionSupported(RoutineServiceSubFunction::kRequestRoutineResults))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, IsRoutineSupportedInSession(SessionType::kExtendedDiagnostic))
        .Times(1)
        .WillOnce(::testing::Return(true));
    EXPECT_CALL(*h1, HandleRequestResult(testing::_)).Times(1).WillOnce(::testing::Return(res));

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(RoutineServiceFixture, HandleMessage_RoutineNotExistent)
{
    const ByteVector payload{serviceId_, 0xAB, 0xCD, 0xEF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    ServiceProcessor::Response result{true, {0xDEAD, 0xBEEF}};

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);

    EXPECT_TRUE(result.send_response);
}

TEST_F(RoutineServiceFixture, HandleMessage_WrongSID)
{
    const ByteVector payload{UdsServices::kReadMemoryByAddress};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_THROW(
        result = service_processor_->CheckAndHandleMessage(request_message, conversation_), std::runtime_error);
}

TEST_F(RoutineServiceFixture, HandleMessage_MessageTooShort)
{
    const ByteVector payload{serviceId_, 0x00};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(RoutineServiceFixture, GetName)
{
    EXPECT_EQ(service_processor_->GetName(), "RoutineService");
}
