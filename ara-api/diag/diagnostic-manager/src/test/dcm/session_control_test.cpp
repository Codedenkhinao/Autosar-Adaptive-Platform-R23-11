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

#include <memory>
#include <thread>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "boost/property_tree/ptree.hpp"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "common/timer.h"
using ara::diag::common::Timer;
#include "uds_transport/protocol_types_priv.h"
using ara::diag::uds_transport::UdsTransportProtocol;
#include "service/processors/0x10_session_control.h"
using ara::diag::dcm::service::SessionControl;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "dcm/connection/connection.h"
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "ara/diag/uds_transport/uds_message.h"
using ara::diag::uds_transport::UdsMessage;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "test/stub_connection.h"
using ara::diag::test::ConnectionStub;

namespace
{
const auto g_conversationConfig = StringToPropertyTree(R"..({
    "WorkerThreads": 0,
    "cmwDiagStatusSvcInstId": 100,
    "p2Timings": [
      { "Session": 1,
        "timing": {
          "p2": 5000,
          "p2_star": 10000
        }
      },
      { "Session": 2,
        "timing": {
          "p2": 5000,
          "p2_star": 10000
        }
      },
      { "Session": 3,
        "timing": {
          "p2": 5000,
          "p2_star": 10000
        }
      },
      { "Session": 4,
        "timing": {
          "p2": 5000,
          "p2_star": 10000
        }
      }
    ]
  })..");

const auto g_serviceConfig = StringToPropertyTree(R"..({
    "SID": 16,
    "class": "builtin_SessionControl",
    "allowedSessions": [ 1, 2, 3 ]
  })..");

struct SessionControlTestFixture : ara::diag::internal::test::DiagBaseTest
{
    const UdsMessage::Address sourceAddress_ = 0xAFFE;
    const UdsMessage::Address targetAddress_ = 0xCAFE;
    const uint8_t serviceId_ = UdsServices::kDiagnosticSessionControl;

    SessionControl service_processor_;

    std::shared_ptr<ConversationManager> conversation_manager_;

    std::shared_ptr<ConnectionStub> connection_;

    Conversation conversation_;

    SessionControlTestFixture()
        : service_processor_(g_serviceConfig)
        , conversation_manager_(new ConversationManager(g_conversationConfig))
        , connection_(new ConnectionStub(*conversation_manager_))
        , conversation_(conversation_manager_, connection_, sourceAddress_, targetAddress_, 0)
    { }
};
}  // namespace

TEST_F(SessionControlTestFixture, ForbiddenSessionTransition)
{
    // The only case when the transition is forbidden is when we request
    // an elevated session while another session is elevated already.
    const auto elevatedSourceAddress_ = static_cast<UdsMessage::Address>(sourceAddress_ + 1);
    Conversation elevatedConversation{conversation_manager_, connection_, elevatedSourceAddress_, targetAddress_, 0};
    elevatedConversation.ChangeSession(SessionType::kExtendedDiagnostic);

    const ByteVector payload{serviceId_, SessionType::kExtendedDiagnostic};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kBusyRepeatRequest);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(SessionControlTestFixture, HandleDefaultSession)
{
    const ByteVector payload{serviceId_, SessionType::kDefault};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{// P2 Server_max (HB)
        0x13,
        // P2 Server_max (LB)
        0x88,
        // P2* Server_max (HB)
        0x27,
        // P2* Server_max (LB)
        0x10};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
    std::cout << "Expected: " << expected_message << '\n';
    std::cout << "Actual: " << result.response_message << '\n';
}

TEST_F(SessionControlTestFixture, HandleDefaultSession_RequestTooLong)
{
    // This is too much payload
    const ByteVector payload{serviceId_, SessionType::kDefault, 0x00};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(SessionControlTestFixture, HandleDefaultSession_RequestTooShort)
{
    // Here is the SessionTypes missing
    const ByteVector payload{serviceId_};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(SessionControlTestFixture, HandleProgrammingSession)
{
    const ByteVector payload{serviceId_, SessionType::kProgramming};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{// P2 Server_max (HB)
        0x13,
        // P2 Server_max (LB)
        0x88,
        // P2* Server_max (HB)
        0x27,
        // P2* Server_max (LB)
        0x10};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(SessionControlTestFixture, HandleExtendedDiagnosticSession)
{
    const ByteVector payload{serviceId_, SessionType::kExtendedDiagnostic};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{// P2 Server_max (HB)
        0x13,
        // P2 Server_max (LB)
        0x88,
        // P2* Server_max (HB)
        0x27,
        // P2* Server_max (LB)
        0x10};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(SessionControlTestFixture, HandleSafetySystemDiagnosticSession)
{
    const ByteVector payload{serviceId_, SessionType::kSafetySystemDiagnostic};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{// P2 Server_max (HB)
        0x13,
        // P2 Server_max (LB)
        0x88,
        // P2* Server_max (HB)
        0x27,
        // P2* Server_max (LB)
        0x10};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(SessionControlTestFixture, HandleReservedSession)
{
    const ByteVector payload{serviceId_, SessionType::kISOSAEReserved};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

namespace
{
class ConversationMock : public Conversation
{
public:
    using Conversation::Conversation;
    MOCK_METHOD0(Cancel, void(void));

    void SetCurrentSession(const SessionType session)
    {
        current_session_ = session;
    }

    bool IsS3TimerRunning()
    {
        return s3_timer_.IsRunning();
    }

    auto S3TimerDuration()
    {
        return kS3_server_;
    }
};

struct SessionControlFixture : ara::diag::internal::test::DiagBaseTest
{
    ConversationMock conversation_;

    SessionControlFixture()
        : conversation_(ConversationManager::Ptr(), nullptr, 0xCAFE, 0, 0)
    { }
};
}  // namespace

TEST_F(SessionControlFixture, CorruptSessionState)
{
    conversation_.SetCurrentSession(static_cast<SessionType>(0xFF));
    EXPECT_THROW(conversation_.ChangeSession(SessionType::kDefault), std::runtime_error);
}

TEST_F(SessionControlFixture, ChangeSession)
{
    conversation_.SetCurrentSession(static_cast<SessionType>(0xFF));
    EXPECT_THROW(conversation_.ChangeSession(SessionType::kDefault), std::runtime_error);

    conversation_.SetCurrentSession(SessionType::kDefault);
    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kDefault));
    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kProgramming));
    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kExtendedDiagnostic));
    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kSafetySystemDiagnostic));

    EXPECT_TRUE(conversation_.ChangeSession(SessionType::kDefault));
    EXPECT_TRUE(conversation_.ChangeSession(SessionType::kProgramming));
    EXPECT_TRUE(conversation_.ChangeSession(SessionType::kExtendedDiagnostic));
    EXPECT_TRUE(conversation_.ChangeSession(SessionType::kSafetySystemDiagnostic));
}

TEST(SessionControl, IsSessionSupported)
{
    EXPECT_TRUE(Conversation::IsSessionSupported(SessionType::kDefault));
    EXPECT_TRUE(Conversation::IsSessionSupported(SessionType::kProgramming));
    EXPECT_TRUE(Conversation::IsSessionSupported(SessionType::kExtendedDiagnostic));
    EXPECT_TRUE(Conversation::IsSessionSupported(SessionType::kSafetySystemDiagnostic));
    EXPECT_FALSE(Conversation::IsSessionSupported(static_cast<SessionType>(0)));
    EXPECT_FALSE(Conversation::IsSessionSupported(static_cast<SessionType>(0xFF)));
}

TEST_F(SessionControlFixture, S3Timer_Timeout)
{
    // Timer not running
    EXPECT_FALSE(conversation_.IsS3TimerRunning());
    // Default Session
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kDefault);

    // Change to programming session
    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kProgramming));

    // Timer running
    EXPECT_TRUE(conversation_.IsS3TimerRunning());
    // Non-Default Session
    EXPECT_NE(conversation_.GetCurrentSession(), SessionType::kDefault);

    // Wait for the Timeout + 10ms
    std::this_thread::sleep_for(conversation_.S3TimerDuration() + std::chrono::milliseconds(10));

    // Timer not running
    EXPECT_FALSE(conversation_.IsS3TimerRunning());
    // Default session
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kDefault);
}

TEST_F(SessionControlFixture, S3Timer_TesterPresent)
{
    // Timer not running
    EXPECT_FALSE(conversation_.IsS3TimerRunning());
    // Default Session
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kDefault);

    // Change to programming session
    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kProgramming));

    // Timer running
    EXPECT_TRUE(conversation_.IsS3TimerRunning());
    // Non-Default Session
    EXPECT_NE(conversation_.GetCurrentSession(), SessionType::kDefault);

    // Wait for the Timeout + 10ms
    Timer::Clock::time_point done_time{
        Timer::Clock::now() + conversation_.S3TimerDuration() + std::chrono::milliseconds(10)};
    Timer::Clock::duration sleep_duration{conversation_.S3TimerDuration() / 2};

    while (Timer::Clock::now() <= done_time) {
        std::this_thread::sleep_for(sleep_duration);
        conversation_.ResetS3Timer();
    }

    // Timer running
    EXPECT_TRUE(conversation_.IsS3TimerRunning());
    // Non-Default Session
    EXPECT_NE(conversation_.GetCurrentSession(), SessionType::kDefault);
    // Programming Session
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kProgramming);
}

TEST_F(SessionControlTestFixture, OtherSessionIsElevated_SessionControl)
{
    ConversationMock c1{conversation_manager_, connection_, 0x1, 0, 0};
    ConversationMock c2{conversation_manager_, connection_, 0x2, 0, 0};

    const ByteVector payload{serviceId_, SessionType::kExtendedDiagnostic};
    const UdsMessageExt message{sourceAddress_, targetAddress_, payload};

    c2.ChangeSession(SessionType::kDefault);

    EXPECT_CALL(c1, Cancel()).Times(0);
    EXPECT_CALL(c2, Cancel()).Times(1);

    EXPECT_EQ(c1.GetCurrentSession(), SessionType::kDefault);
    EXPECT_NO_THROW(auto result = service_processor_.CheckAndHandleMessage(message, c1));
    EXPECT_EQ(c1.GetCurrentSession(), SessionType::kExtendedDiagnostic);
}

namespace
{
class SessionFixture_WithParam
    : public SessionControlFixture
    , public ::testing::WithParamInterface<std::tuple<SessionType, SessionType>>
{
public:
    SessionType destination_session_;

    void SetUp()
    {
        SessionControlFixture::SetUp();
        SessionType initial_session_ = std::get<0>(GetParam());
        destination_session_ = std::get<1>(GetParam());
        conversation_.SetCurrentSession(initial_session_);
    }
};

class SessionFixture_WithParam_Valid : public SessionFixture_WithParam
{ };
class SessionFixture_WithParam_Invalid : public SessionFixture_WithParam
{ };
}  // namespace

TEST_P(SessionFixture_WithParam_Valid, IsSessionSupported)
{
    EXPECT_TRUE(conversation_.ChangeSession(destination_session_));
}

TEST_P(SessionFixture_WithParam_Invalid, IsSessionSupported)
{
    EXPECT_THROW(conversation_.ChangeSession(destination_session_), std::runtime_error);
}

INSTANTIATE_TEST_CASE_P(Session_Valid,
    SessionFixture_WithParam_Valid,
    ::testing::Combine(::testing::Values(SessionType::kDefault,
                           SessionType::kProgramming,
                           SessionType::kExtendedDiagnostic,
                           SessionType::kSafetySystemDiagnostic),
        ::testing::Values(SessionType::kDefault,
            SessionType::kProgramming,
            SessionType::kExtendedDiagnostic,
            SessionType::kSafetySystemDiagnostic)));

INSTANTIATE_TEST_CASE_P(Session_From_Invalid,
    SessionFixture_WithParam_Invalid,
    ::testing::Combine(::testing::Values(SessionType::kISOSAEReserved),
        ::testing::Values(SessionType::kDefault,
            SessionType::kProgramming,
            SessionType::kExtendedDiagnostic,
            SessionType::kSafetySystemDiagnostic,
            SessionType::kISOSAEReserved)));

INSTANTIATE_TEST_CASE_P(Session_To_Invalid,
    SessionFixture_WithParam_Invalid,
    ::testing::Combine(::testing::Values(SessionType::kDefault,
                           SessionType::kProgramming,
                           SessionType::kExtendedDiagnostic,
                           SessionType::kSafetySystemDiagnostic,
                           SessionType::kISOSAEReserved),
        ::testing::Values(SessionType::kISOSAEReserved)));
