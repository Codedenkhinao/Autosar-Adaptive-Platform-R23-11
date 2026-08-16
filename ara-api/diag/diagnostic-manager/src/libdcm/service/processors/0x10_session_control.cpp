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

#include "0x10_session_control.h"

#include <memory>

#include "boost/property_tree/ptree.hpp"

#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "common/service_processor_with_sid.h"
using ara::diag::ServiceProcessorWithSid;
#include "common/multi_byte_type.h"
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "dcm/conversation/conversation_manager.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

SessionControl::SessionControl(const boost::property_tree::ptree& config)
    : ServiceProcessorWithSid("SessionControl", UdsServices::kDiagnosticSessionControl, config, true)
{ }

ServiceProcessor::Response SessionControl::HandleMessage(const UdsMessageExt& message, Conversation& conversation)
{
    // Check message format
    if (message.GetPayload().size() != kSessionControlPayloadSize) {
        return {true, message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
    }

    SessionType requested_session = static_cast<SessionType>(message.GetSubFunction().value_or(0));
    if (conversation.IsSessionSupported(requested_session)) {
        if (requested_session == conversation.GetCurrentSession()) {
            return SessionControl::CreatePositiveSessionControlResponse(message, conversation);
        } else {
            std::lock_guard<std::recursive_mutex> lock{conversation.GetConversationManager()->session_change_mutex_};
            if (conversation.OtherElevatedSessionPresent()) {
                return {true, message.CreateNack(UdsNegativeResponseCode::kBusyRepeatRequest)};
            } else if (conversation.ChangeSession(requested_session)) {
                return SessionControl::CreatePositiveSessionControlResponse(message, conversation);
            } else {
                return {true, message.CreateNack(UdsNegativeResponseCode::kConditionsNotCorrect)};
            }
        }
    }

    // session is not supported
    return {true, message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported)};
}

ServiceProcessor::Response SessionControl::CreatePositiveSessionControlResponse(const UdsMessageExt& message,
    const Conversation& conversation)
{
    auto p2timings = conversation.GetP2TimingForSession();
    const uint16_t kP2_max = std::chrono::duration_cast<std::chrono::milliseconds>(p2timings.p2).count();  // P2 Max
    const uint16_t kP2_star_max
        = std::chrono::duration_cast<std::chrono::milliseconds>(p2timings.p2_star).count();  // P2* Max
    // ISO14229-1:2013 Table-26 positive response
    // Positive Response Code is added automatically
    ByteVector payload{// P2 Server_max
        GetByte(kP2_max, 1),
        // P2 Server_max
        GetByte(kP2_max, 0),
        // P2* Server_max
        GetByte(kP2_star_max, 1),
        // P2* Server_max
        GetByte(kP2_star_max, 0)};

    return {!message.ShouldSuppressPositiveResponse(), message.CreatePositiveResponse(payload)};
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
