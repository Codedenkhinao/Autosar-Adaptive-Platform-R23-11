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

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{

struct UdsMessageExtTest : ara::diag::internal::test::DiagBaseTest
{ };

TEST_F(UdsMessageExtTest, CreateResponsePending)
{
    const ByteVector payload{0xAA, 0xBB, 0xCC, 0xDD};
    const UdsMessageExt original_message{0xAFFE, 0xBEEF, payload};

    const auto& actual_response_pending = original_message.CreateResponsePending();

    const UdsMessageExt expected_message{0xBEEF, 0xAFFE, {0x7F, 0xAA, 0x78}};

    EXPECT_EQ(expected_message, actual_response_pending);
}

TEST_F(UdsMessageExtTest, CheckIsNegativeResponse)
{
    const ByteVector payload{0xAA, 0xBB, 0xCC, 0xDD};
    const UdsMessageExt original_message{0xAFFE, 0xBEEF, payload};

    EXPECT_EQ(original_message.IsNegativeResponseMessage(), false);
    const auto& negative_response_mesage = original_message.CreateNack(UdsNegativeResponseCode::kBusyRepeatRequest);
    EXPECT_EQ(negative_response_mesage.IsNegativeResponseMessage(), true);
}

TEST_F(UdsMessageExtTest, GetRequestSid)
{
    ara::core::Optional<uint8_t> sid;
    // should not throw, if message is too short
    {
        const ByteVector messageData{};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(sid = msg.GetRequestSid());
        ASSERT_FALSE(sid.has_value());
    }
    // same for negative response
    {
        const ByteVector messageData{0x7F};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(sid = msg.GetRequestSid());
        ASSERT_FALSE(sid.has_value());
    }
    // should pass for request
    {
        const ByteVector messageData{0x27, 0x01};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(sid = msg.GetRequestSid());
        ASSERT_TRUE(sid.has_value());
        ASSERT_EQ(*sid, 0x27);
    }
    // should pass for negative response
    {
        const ByteVector messageData{0x7F, 0x27, 0x7F};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(sid = msg.GetRequestSid());
        ASSERT_TRUE(sid.has_value());
        ASSERT_EQ(*sid, 0x27);
    }
    // should pass for positive response
    {
        const ByteVector messageData{0x67, 0x01, 't', 'e', 's', 't'};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(sid = msg.GetRequestSid());
        ASSERT_TRUE(sid.has_value());
        ASSERT_EQ(*sid, 0x27);
    }
}

TEST_F(UdsMessageExtTest, GetNrc)
{
    ara::core::Optional<uint8_t> nrc;
    // should return nothing for request
    {
        const ByteVector messageData{0x27, 0x01};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(nrc = msg.GetNrc());
        ASSERT_FALSE(nrc.has_value());
    }
    // should return nothing for positive response
    {
        const ByteVector messageData{0x67, 0x01, 't', 'e', 's', 't'};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(nrc = msg.GetNrc());
        ASSERT_FALSE(nrc.has_value());
    }
    // should return nothing, if message is too short
    {
        const ByteVector messageData{0x7F, 0x27};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(nrc = msg.GetNrc());
        ASSERT_FALSE(nrc.has_value());
    }
    // should pass for negative response
    {
        const ByteVector messageData{0x7F, 0x27, 0x7F};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(nrc = msg.GetNrc());
        ASSERT_TRUE(nrc.has_value());
        ASSERT_EQ(*nrc, 0x7F);
    }
}

TEST_F(UdsMessageExtTest, ShouldSuppressPositiveResponse)
{
    bool suppress = true;
    // should return false, if message is too short
    {
        const ByteVector messageData{0x27};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(suppress = msg.ShouldSuppressPositiveResponse());
        ASSERT_FALSE(suppress);
    }
    // should return false, if suppression is not requested (regular sub-function request)
    {
        const ByteVector messageData{0x27, 0x01};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(suppress = msg.ShouldSuppressPositiveResponse());
        ASSERT_FALSE(suppress);
    }
    // should return true, if suppresion is requested
    {
        const ByteVector messageData{0x27, 0x81};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(suppress = msg.ShouldSuppressPositiveResponse());
        ASSERT_TRUE(suppress);
    }
    // should return false for service without sub-function field
    {
        const ByteVector messageData{0x22, 0x80, 0x00};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(suppress = msg.ShouldSuppressPositiveResponse());
        ASSERT_FALSE(suppress);
    }
    // should return true for negative response
    {
        const ByteVector messageData{0x7F, 0x27, 0x7F};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(suppress = msg.ShouldSuppressPositiveResponse());
        ASSERT_TRUE(suppress);
    }
    // should return true for positive response
    {
        const ByteVector messageData{0x67, 0x01, 't', 'e', 's', 't'};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(suppress = msg.ShouldSuppressPositiveResponse());
        ASSERT_TRUE(suppress);
    }
}

struct UdsMessageNoSubFunctionFixture
    : ara::diag::internal::test::DiagBaseTest
    , ::testing::WithParamInterface<unsigned char>
{ };

TEST_P(UdsMessageNoSubFunctionFixture, PositiveResponse)
{
    const auto sid{GetParam()};
    const ByteVector payload{sid, 0x01};
    const UdsMessageExt request{0xAFFE, 0xBEEF, payload};
    const ByteVector responsePayload{0x02};
    const auto& response = request.CreatePositiveResponse(responsePayload);

    const unsigned char prc = 0x40 + sid;
    const ByteVector expectedPayload{prc, 0x02};
    const UdsMessageExt expected{0xBEEF, 0xAFFE, expectedPayload};

    ASSERT_EQ(response, expected);
}

TEST_P(UdsMessageNoSubFunctionFixture, GetSubFunctionForNonSubfunctionSid)
{
    const auto sid{GetParam()};
    ara::core::Optional<uint8_t> subFunction;
    // should return nothing for service request without sub-function field
    {
        const ByteVector messageData{sid, 0x00, 0x00};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(subFunction = msg.GetSubFunction());
        ASSERT_FALSE(subFunction.has_value());
    }
    // should return nothing for negative response
    {
        const ByteVector messageData{0x7F, sid, 0x7F};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(subFunction = msg.GetSubFunction());
        ASSERT_FALSE(subFunction.has_value());
    }
    // should return nothing for positive response
    {
        const unsigned char prc = 0x40 + sid;
        const ByteVector messageData{prc, 0x01, 't', 'e', 's', 't'};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(subFunction = msg.GetSubFunction());
        ASSERT_FALSE(subFunction.has_value());
    }
}

struct UdsMessageWithSubFunctionFixture
    : ara::diag::internal::test::DiagBaseTest
    , ::testing::WithParamInterface<unsigned char>
{ };

TEST_P(UdsMessageWithSubFunctionFixture, PositiveResponse)
{
    const auto sid{GetParam()};
    const ByteVector payload{sid, 0x01};
    const UdsMessageExt request{0xAFFE, 0xBEEF, payload};
    const ByteVector responsePayload{0x02};
    const auto& response = request.CreatePositiveResponse(responsePayload);

    const unsigned char prc = 0x40 + sid;
    const ByteVector expectedPayload{prc, 0x01, 0x02};
    const UdsMessageExt expected{0xBEEF, 0xAFFE, expectedPayload};

    ASSERT_EQ(response, expected);
}

TEST_P(UdsMessageWithSubFunctionFixture, GetSubFunctionForSubfunctionSid)
{
    const auto sid{GetParam()};
    ara::core::Optional<uint8_t> subFunction;
    // should return nothing, if message is too short
    {
        const ByteVector messageData{sid};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(subFunction = msg.GetSubFunction());
        ASSERT_FALSE(subFunction.has_value());
    }
    // should pass for request
    {
        const ByteVector messageData{sid, 0x01};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(subFunction = msg.GetSubFunction());
        ASSERT_TRUE(subFunction.has_value());
        ASSERT_EQ(*subFunction, 1);
    }
    // should return nothing for negative response
    {
        const ByteVector messageData{0x7F, sid, 0x7F};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(subFunction = msg.GetSubFunction());
        ASSERT_FALSE(subFunction.has_value());
    }
    // should pass for positive response
    {
        const unsigned char prc = 0x40 + sid;
        const ByteVector messageData{prc, 0x01, 't', 'e', 's', 't'};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(subFunction = msg.GetSubFunction());
        ASSERT_TRUE(subFunction.has_value());
        ASSERT_EQ(*subFunction, 1);
    }
    // suppressPosRspMsgIndicationBit should be excluded from return value
    {
        const ByteVector messageData{sid, 0x81};
        const UdsMessageExt msg{0xAFFE, 0xBEEF, messageData};
        ASSERT_NO_THROW(subFunction = msg.GetSubFunction());
        ASSERT_TRUE(subFunction.has_value());
        ASSERT_EQ(*subFunction, 1);
    }
}

const unsigned char g_sidWithSubFunction[] = {
    0x10,  // SessionControl
    0x11,  // EcuReset
    0x27,  // SecurityAccess
    0x28,  // CommunicationControl
    0x3E,  // TesterPresent
    0x83,  // AccessTimingParameter
    0x85,  // ControlDtcSetting
    0x86,  // ResponseOnEvent
    0x87,  // LinkControl
    0x2C,  // DynamicallyDefineDataIdentifier
    0x19,  // ReadDtcInformation
    0x31  // RoutineControl
};
const unsigned char g_sidNoSubFunction[] = {
    0x84,  // SecuredDataTransmission
    0x22,  // ReadDataByIdentifier
    0x23,  // ReadMemoryByAddress
    0x24,  // ReadScalingDataByIdentifier
    0x2A,  // ReadDataByPeriodicIdentifier
    0x2E,  // WriteDataByIdentifier
    0x3D,  // WriteMemoryByAddress
    0x14,  // ClearDiagnosticInformation
    0x2F,  // InputOutputControlByIdentifier
    0x34,  // RequestDownload
    0x35,  // RequestUpload
    0x36,  // TransferData
    0x37,  // RequestTransferExit
    0x38  // RequestFileTransfer
};

INSTANTIATE_TEST_CASE_P(SidWithSubFunction,
    UdsMessageWithSubFunctionFixture,
    ::testing::ValuesIn(g_sidWithSubFunction));

INSTANTIATE_TEST_CASE_P(SidNoSubFunction, UdsMessageNoSubFunctionFixture, ::testing::ValuesIn(g_sidNoSubFunction));

} /* namespace connection */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
