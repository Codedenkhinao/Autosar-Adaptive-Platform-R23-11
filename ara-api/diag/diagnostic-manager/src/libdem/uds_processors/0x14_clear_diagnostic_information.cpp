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

#include "0x14_clear_diagnostic_information.h"

#include <memory>

#include "boost/property_tree/ptree.hpp"

#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "common/service_processor_with_sid.h"
using ara::diag::ServiceProcessorWithSid;
#include "common/multi_byte_type.h"
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "dcm/conversation/conversation_manager.h"
#include "dem/diagnostic_event_manager_interface.h"
#include "runtime_dm.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace service
{

ClearDiagnosticInformation::ClearDiagnosticInformation(const boost::property_tree::ptree& config,
    dem::DEMInterface& dem)
    : ServiceProcessorWithSid("ClearDiagnosticInformation", UdsServices::kClearDiagnosticInformation, config, true)
    , dem_(dem)
{ }

// Fully implemented sequence from ISO14229-1:2013, Page 177 (Figure 23)
ServiceProcessor::Response ClearDiagnosticInformation::HandleMessage(const UdsMessageExt& message,
    Conversation& conversation)
{
    auto code = CheckPreconditions(message, conversation.GetCurrentSession());
    if (IsValid(code)) {
        uint32_t groupOfDTCs = ExtractGroupOfDTCs(message);
        code = ClearDTC(groupOfDTCs);
    }

    if (!IsValid(code)) {
        return {true, message.CreateNack(code)};
    };

    return {true, message.CreatePositiveResponse()};
}

UdsNegativeResponseCode ClearDiagnosticInformation::CheckPreconditions(const UdsMessageExt& message,
    const SessionType session) const
{
    auto code = UdsNegativeResponseCode::kPositiveResponse;

    if (!HasCorrectPayloadSize(message)) {
        code = UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat;
    } else if (!IsServiceSupportedInActiveSession(session)) {
        code = UdsNegativeResponseCode::kRequestOutOfRange;
    }
    return code;
}

UdsNegativeResponseCode ClearDiagnosticInformation::ClearDTC(uint32_t groupOfDTCs) const
{
    ClearDtcErrorCode error = dem_.ClearDTC(groupOfDTCs);
    return GetUdsErrorCode(error);
}

// SWS_DM_00091
uint32_t ClearDiagnosticInformation::ExtractGroupOfDTCs(const UdsMessageExt& msg) const
{
    uint32_t result = 0x000000;
    for (int32_t i = 1; i < 1 + kClearDiagnosticInformationPayloadSize; i++) {
        result += (msg.GetPayload()[i] << ((kClearDiagnosticInformationPayloadSize - i) * 8));
    }
    return result;
}

// helper functions
bool ClearDiagnosticInformation::IsValid(const UdsNegativeResponseCode code) const noexcept
{
    return (code == UdsNegativeResponseCode::kPositiveResponse);
}

bool ClearDiagnosticInformation::HasCorrectPayloadSize(const UdsMessageExt& msg) const
{
    int32_t expected_size = kServiceIdentifierLength + kClearDiagnosticInformationPayloadSize;
    int32_t actual_size = msg.GetPayload().size();
    return (expected_size == actual_size);
}

UdsNegativeResponseCode ClearDiagnosticInformation::GetUdsErrorCode(ClearDtcErrorCode error) const noexcept
{
    UdsNegativeResponseCode code = UdsNegativeResponseCode::kGeneralProgrammingFailure;

    switch (error) {
    case ClearDtcErrorCode::kMemoryError:
    case ClearDtcErrorCode::kFailed:
        code = UdsNegativeResponseCode::kGeneralProgrammingFailure;
        break;
    case ClearDtcErrorCode::kWrongDtc:
    case ClearDtcErrorCode::kWrongDtcOrigin:
        code = UdsNegativeResponseCode::kRequestOutOfRange;
        break;
    case ClearDtcErrorCode::kBusy:
    case ClearDtcErrorCode::kClearNotAllowed:
        code = UdsNegativeResponseCode::kConditionsNotCorrect;
        break;
    case ClearDtcErrorCode::kSuccessful:
        code = UdsNegativeResponseCode::kPositiveResponse;
        break;
    default:
        break;
    }

    return code;
}

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara
