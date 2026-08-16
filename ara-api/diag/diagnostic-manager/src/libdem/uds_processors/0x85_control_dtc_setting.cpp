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

#include "0x85_control_dtc_setting.h"

#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "common/service_processor_with_sid.h"
using ara::diag::ServiceProcessorWithSid;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/service/registry/registry_collection.h"
using ara::diag::dcm::service::Registry;
using ara::diag::dcm::service::SessionRegistry;

namespace ara
{
namespace diag
{
namespace dem
{
namespace service
{

static const uint8_t kSubfunctionON = 0x01;
static const uint8_t kSubfunctionOFF = 0x02;
static const uint8_t kMinimumLength = 2;
static const uint8_t kMaximumLength = 5;
static const uint32_t kAllowedOptionalRecord = 0xFFFFFFU;

ControlDTCSetting::ControlDTCSetting(const boost::property_tree::ptree& config, diag::dem::DEMInterface& dem_if)
    : ServiceProcessorWithSid("ControlDTCSetting", UdsServices::kControlDTCSetting, config, true)
    , dtc_setting_enabled_(true)
    , dem_if_(dem_if)
{ }

ControlDTCSetting::~ControlDTCSetting()
{
    if (subscriber_id_.has_value()) {
        Registry::Instance().sessions.Unsubscribe(*subscriber_id_);
    }
}

ServiceProcessor::Response ControlDTCSetting::HandleMessage(const UdsMessageExt& message,
    Conversation& /*conversation*/)
{
    //  validate minimum length
    if (message.GetPayload().size() < kMinimumLength) {
        return {true, message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
    } else {
        const auto requested_subfunction = message.GetSubFunction().value_or(0);
        if (requested_subfunction == kSubfunctionON) {
            return VerifyLengthAndCallDem(
                message, [this]() { dem_if_.EnableDTCSetting(); }, true);
        } else if (requested_subfunction == kSubfunctionOFF) {
            return VerifyLengthAndCallDem(
                message, [this]() { dem_if_.DisableDTCSetting(); }, false);
        } else {
            return {true, message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported)};
        }
    }
    // negative responses are handled in place, if code reaches this point then it's a positive response
    return {!(message.ShouldSuppressPositiveResponse()), message.CreatePositiveResponse()};
}

ServiceProcessor::Response ControlDTCSetting::VerifyLengthAndCallDem(const UdsMessageExt& message,
    const std::function<void(void)>& demif_func,
    bool new_state)
{
    auto message_length = message.GetPayload().size();

    if (message_length == kMinimumLength) {
        return ExecutePositiveTransition(message, demif_func, new_state);
    } else if (message_length == kMaximumLength) {
        const auto& payload = message.GetPayload();
        uint32_t optional_record = (payload[2] << 16) + (payload[3] << 8) + payload[4];
        if (optional_record == kAllowedOptionalRecord) {
            return ExecutePositiveTransition(message, demif_func, new_state);
        } else {
            return {true, message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange)};
        }
    } else {
        return {true, message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
    }
}

ServiceProcessor::Response ControlDTCSetting::ExecutePositiveTransition(const UdsMessageExt& message,
    const std::function<void(void)>& demif_func,
    bool new_state)
{
    if (new_state != dtc_setting_enabled_) {
        auto currentSession = Registry::Instance().sessions.CurrentSession(message.GetSa());

        demif_func();
        dtc_setting_enabled_ = new_state;

        if (!dtc_setting_enabled_ && currentSession && *currentSession != SessionType::kDefault) {
            if (subscriber_id_.has_value()) {
                Registry::Instance().sessions.Unsubscribe(*subscriber_id_);
            }
            subscriber_id_ = Registry::Instance().sessions.Subscribe(
                [this, testerAddress = message.GetSa()](const SessionRegistry::ClientAddress addr,
                    const ara::core::Optional<const SessionType> newSession) {
                    if (addr == testerAddress)
                        OnSessionChange(newSession);
                });
        }
    }
    return {!(message.ShouldSuppressPositiveResponse()), message.CreatePositiveResponse()};
}

void ControlDTCSetting::OnSessionChange(const ara::core::Optional<const SessionType> newSession)
{
    if ((dtc_setting_enabled_ == false) && !IsServiceSupportedInActiveSession(*newSession)) {
        Registry::Instance().sessions.Unsubscribe(*subscriber_id_);
        subscriber_id_.reset();

        dem_if_.EnableDTCSetting();
        dtc_setting_enabled_ = true;
    } else if ((dtc_setting_enabled_ == true) || (*newSession == SessionType::kDefault)) {
        Registry::Instance().sessions.Unsubscribe(*subscriber_id_);
        subscriber_id_.reset();
    }
}

} /* namespace service */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */
