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

#include "common/dtc_error_code.h"
using ara::diag::ClearDtcErrorCode;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "ara/diag/uds_transport/uds_message.h"
using ara::diag::uds_transport::UdsMessage;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dem/diagnostic_event_manager_interface.h"
using ara::diag::dem::DEMInterface;
#include "dem/events/dem_dtc.h"
using ara::diag::dem::event::DemDtc;

#include "uds_processors/0x85_control_dtc_setting.h"
using ara::diag::dem::service::ControlDTCSetting;

namespace
{
class DemInterfaceMock : public DEMInterface
{
public:
    DemInterfaceMock() = default;

    MOCK_METHOD0(EnableDTCSetting, void(void));
    MOCK_METHOD0(DisableDTCSetting, void(void));

    ClearDtcErrorCode ClearDTC(uint32_t /*groupOfDtc*/) override
    {
        return ClearDtcErrorCode::kSuccessful;
    }

    ara::core::Vector<DemDtc::Ptr> GetDTCsFilteredBy(uint8_t /*dtcStatusMask*/,
        uint8_t /*dtcStatusAvailabilityMask*/) override
    {
        return {};
    }

    const ara::core::Optional<DemDtc::Ptr> GetDTCBy(uint32_t /*dtcValue*/) override
    {
        return {};
    }
};

struct ControlDTCSettingFixture : ara::diag::internal::test::DiagBaseTest
{
    ControlDTCSettingFixture()
        : conversation_manager_(new ConversationManager(
            StringToPropertyTree(R"..({ "WorkerThreads": 0, "cmwDiagStatusSvcInstId": 100, "p2Timings": [] })..")))
        , config_(StringToPropertyTree(R"..({ "multiplexer": [], "allowedSessions": [3,4] }).."))
        , conversation_(conversation_manager_, nullptr, sourceAddress_, targetAddress_, 0)
        , service_processor_(new ControlDTCSetting(config_, dem_interface_))
    { }

    const UdsMessage::Address sourceAddress_{0xAFFE};
    const UdsMessage::Address targetAddress_{0xCAFE};
    const uint8_t serviceId_ = UdsServices::kControlDTCSetting;

    std::shared_ptr<ConversationManager> conversation_manager_;
    DemInterfaceMock dem_interface_;

    boost::property_tree::ptree config_;

    Conversation conversation_;

    std::unique_ptr<ControlDTCSetting> service_processor_;
};
}  // namespace

TEST_F(ControlDTCSettingFixture, HandleMessage_ControlDTCNotAllowedInDefaultSession)
{
    const ByteVector payload{serviceId_, 0xFF, 0xFF, 0xFF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kServiceNotSupportedInActiveSession);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kDefault));
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kDefault);

    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ControlDTCSettingFixture, HandleMessage_DisableDTCSetting)
{
    // first we test that it's disabled
    const ByteVector payload{serviceId_, 0x02, 0xFF, 0xFF, 0xFF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_message = request_message.CreatePositiveResponse();

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kExtendedDiagnostic));
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kExtendedDiagnostic);

    EXPECT_CALL(dem_interface_, DisableDTCSetting()).Times(1);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);

    // then we disable again and assert no calls to DisableDTCSetting
    EXPECT_CALL(dem_interface_, DisableDTCSetting()).Times(0);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ControlDTCSettingFixture, HandleMessage_ReenableDTCSetting)
{
    const ByteVector payloadDisable{serviceId_, 0x02, 0xFF, 0xFF, 0xFF};
    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    // first we test that it's disabled
    {
        const UdsMessageExt request_message{sourceAddress_, targetAddress_, payloadDisable};
        const auto& expected_message = request_message.CreatePositiveResponse();

        EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kExtendedDiagnostic));
        EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kExtendedDiagnostic);

        EXPECT_CALL(dem_interface_, DisableDTCSetting()).Times(1);
        EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
        EXPECT_EQ(result.response_message, expected_message);
    }

    // then we reenable
    {
        const ByteVector payloadEnable{serviceId_, 0x01, 0xFF, 0xFF, 0xFF};
        const UdsMessageExt request_message{sourceAddress_, targetAddress_, payloadEnable};
        const auto& expected_message = request_message.CreatePositiveResponse();
        EXPECT_CALL(dem_interface_, EnableDTCSetting()).Times(1);
        EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
        EXPECT_EQ(result.response_message, expected_message);
        // enable once more and expect no calls to EnableDTCSetting
        EXPECT_CALL(dem_interface_, EnableDTCSetting()).Times(0);
        EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
        EXPECT_EQ(result.response_message, expected_message);
    }

    // finally disable again and expect disable
    {
        const UdsMessageExt request_message{sourceAddress_, targetAddress_, payloadDisable};
        const auto& expected_message = request_message.CreatePositiveResponse();
        EXPECT_CALL(dem_interface_, DisableDTCSetting()).Times(1);
        EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
        EXPECT_EQ(result.response_message, expected_message);
    }
}

TEST_F(ControlDTCSettingFixture, HandleMessage_EnableByRevertingToDefaultSession)
{
    // first we test that it's disabled
    const ByteVector payloadDisable{serviceId_, 0x02, 0xFF, 0xFF, 0xFF};
    const UdsMessageExt& request_message{sourceAddress_, targetAddress_, payloadDisable};
    const auto& expected_message = request_message.CreatePositiveResponse();

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kExtendedDiagnostic));
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kExtendedDiagnostic);

    EXPECT_CALL(dem_interface_, DisableDTCSetting()).Times(1);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);

    // then we revert to default session
    EXPECT_CALL(dem_interface_, EnableDTCSetting()).Times(1);
    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kDefault));
}

TEST_F(ControlDTCSettingFixture, HandleMessage_EnableByRevertingToNotAllowedSession)
{
    // first we test that it's disabled
    const ByteVector payloadDisable{serviceId_, 0x02, 0xFF, 0xFF, 0xFF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payloadDisable};
    const auto& expected_message = request_message.CreatePositiveResponse();

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kExtendedDiagnostic));
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kExtendedDiagnostic);

    EXPECT_CALL(dem_interface_, DisableDTCSetting()).Times(1);
    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);

    // then we change to not allowed session
    EXPECT_CALL(dem_interface_, EnableDTCSetting()).Times(1);
    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kProgramming));
}

TEST_F(ControlDTCSettingFixture, HandleMessage_TooLong)
{
    const ByteVector payloadDisable{serviceId_, 0x02, 0xFF, 0xFF, 0xFF, 0xFF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payloadDisable};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kExtendedDiagnostic));
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kExtendedDiagnostic);

    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ControlDTCSettingFixture, HandleMessage_TooShort)
{
    const ByteVector payloadDisable{serviceId_, 0x02, 0xFF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payloadDisable};
    const auto& expected_message
        = request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kExtendedDiagnostic));
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kExtendedDiagnostic);

    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ControlDTCSettingFixture, HandleMessage_SubfunctionNotSupported)
{
    const ByteVector payloadDisable{serviceId_, 0x05, 0xFF, 0xFF, 0xFF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payloadDisable};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kExtendedDiagnostic));
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kExtendedDiagnostic);

    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ControlDTCSettingFixture, HandleMessage_UnsupportedDTCGroup)
{
    const ByteVector payloadDisable{serviceId_, 0x02, 0xFE, 0xFF, 0xFF};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payloadDisable};
    const auto& expected_message = request_message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    EXPECT_NO_THROW(conversation_.ChangeSession(SessionType::kExtendedDiagnostic));
    EXPECT_EQ(conversation_.GetCurrentSession(), SessionType::kExtendedDiagnostic);

    EXPECT_NO_THROW(result = service_processor_->CheckAndHandleMessage(request_message, conversation_));
    EXPECT_EQ(result.response_message, expected_message);
}

TEST_F(ControlDTCSettingFixture, GetName)
{
    EXPECT_EQ(service_processor_->GetName(), "ControlDTCSetting");
}
