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

#include "raw_service_validation.h"

#include <utility>

#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;

namespace ara
{
namespace diag
{
namespace plugins
{
namespace raw_uds
{
namespace handler
{

RawServiceValidation::RawServiceValidation(const ara::core::String& service_validation_name,
    uint16_t cmw_service_instance_id)
    : dcm::service::ServiceValidation(service_validation_name)
    , proxy_owner_(std::make_shared<ProxyOwner<Proxy>>(cmw_service_instance_id))
{ }

dcm::service::ServiceValidation::Response RawServiceValidation::Validate(const UdsMessageExt& message,
    const SessionType /*session*/,
    const uint16_t request_handle)
{
    dcm::service::ServiceValidation::Response dcm_response{true, UdsNegativeResponseCode::kPositiveResponse};

    auto proxy = proxy_owner_->GetProxy();
    if (proxy) {
        /* Middleware interaction */
        auto future = proxy->Validate(message.GetPayload(), request_handle);

        /* Create the response */
        try {
            auto validation_output = future.get();
            dcm_response.continue_processing_ = validation_output.continueProcessing;
            dcm_response.negative_response_code_
                = static_cast<UdsNegativeResponseCode>(validation_output.negativeResponseCode);
        } catch (ara::com::ApplicationErrorException& e) {
            dcm_response = {false, UdsNegativeResponseCode::kGeneralReject};
        }
    } else {
        // No Proxy found, do not continue processing
        dcm_response = {false, UdsNegativeResponseCode::kConditionsNotCorrect};
    }
    return dcm_response;
}

void RawServiceValidation::Confirmation(const SessionType /*session*/,
    const dcm::service::ServiceValidation::ConfirmationStatusType& confirmation_status_type,
    const uint16_t request_handle)
{
    auto proxy = proxy_owner_->GetProxy();
    if (proxy) {
        /* Middleware interaction */
        proxy->Confirmation(request_handle, static_cast<uint8_t>(confirmation_status_type)).wait();
    }
}

} /* namespace handler */
} /* namespace raw_uds */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */
