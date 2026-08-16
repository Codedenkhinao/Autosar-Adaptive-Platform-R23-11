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

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "diag_base_test.h"

#include "boost/property_tree/ptree.hpp"

#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "ara/core/optional.h"
#include "ara/core/vector.h"

#include "uds_processors/0x14_clear_diagnostic_information.h"
using ara::diag::dem::service::ClearDiagnosticInformation;

#include "common/dtc_error_code.h"
using ara::diag::ClearDtcErrorCode;
#include "dcm/connection/connection.h"
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "ara/diag/uds_transport/uds_message.h"
using ara::diag::uds_transport::UdsMessage;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "dem/diagnostic_event_manager_interface.h"
using ara::diag::dem::DEMInterface;
#include "dem/events/dem_dtc.h"
using ara::diag::dem::event::DemDtc;
#include "dem/types/dtc_status.h"
using ara::diag::dem::types::DTCStatus;

using ::testing::_;
using ::testing::Eq;
using ::testing::Return;

boost::property_tree::ptree default_config = StringToPropertyTree(R"..({
 "DiagnosticCommonProps": {
  "clearDtcLimitation":"allSupportedDtcs"
 },
 "DTC": [
  {
   "groupNumber": 1,
   "dtc": [
    {
     "id": 0,
     "udsDtcValue": 123
    },
    {
     "id": 1,
     "udsDtcValue": 255
    }
   ]
  }
 ]
})..");

class DEMStub : public DEMInterface
{
public:
    DEMStub()
    {
        response_ = ClearDtcErrorCode::kSuccessful;
    }

    void SetResponseCode(ClearDtcErrorCode code)
    {
        response_ = code;
    }

    ara::core::Vector<DemDtc::Ptr> GetDTCsFilteredBy(uint8_t /*dtcStatusMask*/,
        uint8_t /*dtcStatusAvailabilityMask*/) override
    {
        return ara::core::Vector<DemDtc::Ptr>();
    }

    const ara::core::Optional<DemDtc::Ptr> GetDTCBy(uint32_t /*dtcValue*/) override
    {
        return ara::core::Optional<DemDtc::Ptr>();
    }

    ClearDtcErrorCode ClearDTC(uint32_t /*groupOfDtc*/) override
    {
        return response_;
    }

    void EnableDTCSetting() override
    { }
    void DisableDTCSetting() override
    { }

private:
    ClearDtcErrorCode response_;
};

struct ClearDTCFixture : ara::diag::internal::test::DiagBaseTest
{
    explicit ClearDTCFixture()
        : conversation_(ConversationManager::Ptr(), nullptr, 0, 0, 0)
        , config_(default_config)
        , service_processor_(new ClearDiagnosticInformation(config_, demStub_))
    { }

    const UdsMessage::Address sourceAddress_ = 0xAFFE;
    const UdsMessage::Address targetAddress_ = 0xCAFE;
    const uint8_t serviceId_ = UdsServices::kClearDiagnosticInformation;

    DEMStub demStub_;
    Conversation conversation_;
    boost::property_tree::ptree config_;
    std::unique_ptr<ClearDiagnosticInformation> service_processor_;
};

class ClearDTCMock_GODTC_NotSupported : public ClearDiagnosticInformation
{
public:
    explicit ClearDTCMock_GODTC_NotSupported(const boost::property_tree::ptree& config)
        : ClearDiagnosticInformation(config, stub)
    {
        ON_CALL(*this, IsServiceSupportedInActiveSession(_)).WillByDefault(Return(false));
    }

    virtual ~ClearDTCMock_GODTC_NotSupported()
    { }
    MOCK_CONST_METHOD1(IsServiceSupportedInActiveSession, bool(const SessionType&));

    DEMStub stub;
};

TEST_F(ClearDTCFixture, InsufficientPayloadSize)
{
    const ByteVector payload{serviceId_, 0x00, 0x00};
    const UdsMessageExt requestMsg{sourceAddress_, targetAddress_, payload};
    const auto& expectedMsg = requestMsg.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    const auto& result = service_processor_->HandleMessage(requestMsg, conversation_);

    ASSERT_EQ(result.response_message, expectedMsg);
}

TEST_F(ClearDTCFixture, TooMuchPayloadSize)
{
    const ByteVector payload{serviceId_, 0x00, 0x00, 0x00, 0x00};
    const UdsMessageExt requestMsg{sourceAddress_, targetAddress_, payload};
    const auto& expectedMsg = requestMsg.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat);

    const auto& result = service_processor_->HandleMessage(requestMsg, conversation_);

    ASSERT_EQ(result.response_message, expectedMsg);
}

TEST_F(ClearDTCFixture, GODTC_NotSupportedInActiveSession)
{
    auto mock_processor = std::make_shared<ClearDTCMock_GODTC_NotSupported>(config_);
    EXPECT_CALL(*mock_processor, IsServiceSupportedInActiveSession(_)).Times(1);

    const ByteVector payload{serviceId_, 0x00, 0x00, 0x00};
    const UdsMessageExt requestMsg{sourceAddress_, targetAddress_, payload};
    const auto& expectedMsg = requestMsg.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    const auto& result = mock_processor->HandleMessage(requestMsg, conversation_);

    ASSERT_EQ(result.response_message, expectedMsg);
}

TEST_F(ClearDTCFixture, IsDTCConfigured_ExistingSingleDTC)
{
    const ByteVector payload{serviceId_, 0x00, 0x00, 0xFF};
    const UdsMessageExt requestMsg{sourceAddress_, targetAddress_, payload};

    const auto& result = service_processor_->HandleMessage(requestMsg, conversation_);

    ASSERT_EQ(*result.response_message.GetRequestSid(), serviceId_);
    ASSERT_TRUE(result.response_message.IsPositiveResponseMessage());
}

TEST_F(ClearDTCFixture, IsDTCConfigured_NonExistingDTC)
{
    demStub_.SetResponseCode(ClearDtcErrorCode::kWrongDtc);

    const ByteVector payload{serviceId_, 0x00, 0x00, 0x12};
    const UdsMessageExt requestMsg{sourceAddress_, targetAddress_, payload};
    const auto& expectedMsg = requestMsg.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange);

    const auto& result = service_processor_->HandleMessage(requestMsg, conversation_);

    ASSERT_EQ(result.response_message, expectedMsg);
}

TEST_F(ClearDTCFixture, IsDTCConfigured_ExistingDTCGroup)
{
    demStub_.SetResponseCode(ClearDtcErrorCode::kSuccessful);

    const ByteVector payload{serviceId_, 0x00, 0x00, 0x01};
    const UdsMessageExt requestMsg{sourceAddress_, targetAddress_, payload};

    const auto& result = service_processor_->HandleMessage(requestMsg, conversation_);

    ASSERT_EQ(*result.response_message.GetRequestSid(), serviceId_);
    ASSERT_TRUE(result.response_message.IsPositiveResponseMessage());
}

TEST_F(ClearDTCFixture, MemoryErrorWhileClearingDTC)
{
    demStub_.SetResponseCode(ClearDtcErrorCode::kMemoryError);

    const ByteVector payload{serviceId_, 0x00, 0x00, 0xFF};
    const UdsMessageExt requestMsg{sourceAddress_, targetAddress_, payload};
    const auto& expectedMsg = requestMsg.CreateNack(UdsNegativeResponseCode::kGeneralProgrammingFailure);

    const auto& result = service_processor_->HandleMessage(requestMsg, conversation_);

    ASSERT_EQ(result.response_message, expectedMsg);
}

TEST_F(ClearDTCFixture, ClearOperationAlreadyInProgress)
{
    demStub_.SetResponseCode(ClearDtcErrorCode::kBusy);

    const ByteVector payload{serviceId_, 0x00, 0x00, 0xFF};
    const UdsMessageExt requestMsg{sourceAddress_, targetAddress_, payload};
    const auto& expectedMsg = requestMsg.CreateNack(UdsNegativeResponseCode::kConditionsNotCorrect);

    const auto& result = service_processor_->HandleMessage(requestMsg, conversation_);

    ASSERT_EQ(result.response_message, expectedMsg);
}

TEST_F(ClearDTCFixture, ForbiddenClearAllowance)
{
    demStub_.SetResponseCode(ClearDtcErrorCode::kClearNotAllowed);

    const ByteVector payload{serviceId_, 0x00, 0x00, 0xFF};
    const UdsMessageExt requestMsg{sourceAddress_, targetAddress_, payload};
    const auto& expectedMsg = requestMsg.CreateNack(UdsNegativeResponseCode::kConditionsNotCorrect);

    const auto& result = service_processor_->HandleMessage(requestMsg, conversation_);

    ASSERT_EQ(result.response_message, expectedMsg);
}
