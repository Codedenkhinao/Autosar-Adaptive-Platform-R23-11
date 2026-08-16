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

#include "handler/dcm_calculator_service_validation.h"

#include <algorithm>
#include <iostream>
#include <utility>

#include "ara/log/logger.h"
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;

#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "dcm/service/i_service_validation.h"

using namespace ara::log;

namespace ara
{
namespace diag
{
namespace plugins
{
namespace dcm_calculator_plugin_typed
{
namespace processors
{

DcmCalculatorServiceValidation::DcmCalculatorServiceValidation(
    const ara::core::String& manufacturer_inidcation_proccessor_name)
    : ServiceValidation(manufacturer_inidcation_proccessor_name)
    , log_(CreateLogger("CALP", "calculator plugin logging context"))
{ }

dcm::service::ServiceValidation::Response DcmCalculatorServiceValidation::Validate(const UdsMessageExt& /*message*/,
    const SessionType /*session*/,
    const uint16_t request_handle)
{

    // TODO(PAASR-258) Extend the minimalistic function implementation to a reasonable example implementation.
    log_.LogVerbose() << "This is a test service validation processor for indication with name: " << GetName()
                      << " and RequestHandle " << request_handle;
    return {true, UdsNegativeResponseCode::kPositiveResponse};
}

void DcmCalculatorServiceValidation::Confirmation(const SessionType /*session*/,
    const dcm::service::ServiceValidation::ConfirmationStatusType& /*confirmation_status_type*/,
    const uint16_t request_handle)
{
    log_.LogVerbose() << "This is a test service validation for confirmation with name: " << GetName()
                      << " and RequestHandle " << request_handle;
}

} /* namespace processors */
} /* namespace dcm_calculator_plugin_typed */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */
