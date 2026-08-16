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

#include "diag_base_test.h"
#include "general_test_helpers.h"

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
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;

#include "service/processors/0x3e_tester_present.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

struct TesterPresentFixture : ara::diag::internal::test::DiagBaseTest
{
    const UdsMessage::Address sourceAddress_ = 0xAFFE;
    const UdsMessage::Address targetAddress_ = 0xCAFE;
    const uint8_t serviceId_ = UdsServices::kTesterPresent;

    TesterPresent service_processor_;
    conversation::Conversation conversation_;

    TesterPresentFixture()
        : service_processor_(boost::property_tree::ptree())
        , conversation_(ConversationManager::Ptr(), nullptr, 0, 0, 0)
    { }
};

TEST_F(TesterPresentFixture, HandleMessage_Good_DefaultSession)
{
    const ByteVector payload{serviceId_, 0x00};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{0x00};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(TesterPresentFixture, HandleMessage_WrongPayloadSize_TooLong)
{
    // this is too much payload
    const ByteVector payload{serviceId_, 0x00, 0x00};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(TesterPresentFixture, HandleMessage_WrongPayloadSize_TooShort)
{
    // here is payload missing
    const ByteVector payload{serviceId_};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(TesterPresentFixture, HandleMessage_SubfunctionNotSupported)
{
    // Not supported subfunction
    const ByteVector payload{serviceId_, 0xFF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(TesterPresentFixture, HandleMessage_Good_ProgrammingSession)
{
    const ByteVector payload{serviceId_, 0x00};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{0x00};
    const auto& expected_message = request_message.CreatePositiveResponse(responsePayload);

    conversation_.ChangeSession(SessionType::kProgramming);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_TRUE(result.send_response);
    EXPECT_EQ(result.response_message, expected_message);

    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(TesterPresentFixture, HandleMessage_Good_ProgrammingSession_SuppresPosResponse)
{
    // SuppresPosResponse
    const ByteVector payload{serviceId_, 0x80};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};

    conversation_.ChangeSession(SessionType::kProgramming);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_FALSE(result.send_response);

    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(TesterPresentFixture, HandleMessage_Good_DefaultSession_SuppresPosResponse)
{
    // SuppresPosResponse
    const ByteVector payload{serviceId_, 0x80};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};

    conversation_.ChangeSession(SessionType::kDefault);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_FALSE(result.send_response);
}

TEST_F(TesterPresentFixture, HandleMessage_Good_ExtendedDiagnosticSession_SuppresPosResponse)
{
    // SuppresPosResponse
    const ByteVector payload{serviceId_, 0x80};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};

    conversation_.ChangeSession(SessionType::kExtendedDiagnostic);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_FALSE(result.send_response);

    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(TesterPresentFixture, HandleMessage_Good_SafetySystemDiagnosticSession_SuppresPosResponse)
{
    // SuppresPosResponse
    const ByteVector payload{serviceId_, 0x80};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};

    conversation_.ChangeSession(SessionType::kSafetySystemDiagnostic);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_NO_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_));
    EXPECT_FALSE(result.send_response);

    conversation_.ChangeSession(SessionType::kDefault);
}

TEST_F(TesterPresentFixture, HandleMessage_WrongSID)
{
    const ByteVector payload{UdsServices::kReadMemoryByAddress};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};
    EXPECT_THROW(result = service_processor_.CheckAndHandleMessage(request_message, conversation_), std::runtime_error);
}

TEST_F(TesterPresentFixture, GetName)
{
    EXPECT_EQ("TesterPresent", service_processor_.GetName());
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
