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

#ifndef PLUGINS_DCMCALCULATORPLUGINTYPED_HANDLER_DCM_CALCULATOR_SERVICE_VALIDATION_H_
#define PLUGINS_DCMCALCULATORPLUGINTYPED_HANDLER_DCM_CALCULATOR_SERVICE_VALIDATION_H_

#include <memory>
#include "ara/core/string.h"

#include "ara/log/logger.h"
#include "uds_transport/uds_message_ext.h"
#include "uds/session_type.h"
#include "dcm/service/i_service_validation.h"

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

/**
 * \brief Example implementation for ServiceValidation.
 */
class DcmCalculatorServiceValidation : public dcm::service::ServiceValidation
{
public:
    /// @brief Constructor for DcmCalculatorServiceValidation.
    explicit DcmCalculatorServiceValidation(const ara::core::String& manufacturer_inidcation_proccessor_name);

    virtual ~DcmCalculatorServiceValidation() = default;

    /**
     * \brief Perform generic parameter checks on the message and process the message in case the check succeeds.
     *
     * \param message The Uds message specifying the request to be executed.
     * \param conversation The conversation context in which the service will be handled.
     * \param request_handle The request handle of the current request
     * \return A response containing a flag if the message has to be processed and a negative response code .
     */
    Response Validate(const ara::diag::uds_transport::UdsMessageExt& message,
        const ara::diag::uds::SessionType session,
        const uint16_t request_handle) override;

    /**
     * \brief Confirmation Callout function
     *
     * \param conversation The conversation context in which the service will be handled.
     * \param confirmation_status_type The status type of the transmitted message.
     * \param request_handle The request handle of the current request
     */
    void Confirmation(const ara::diag::uds::SessionType session,
        const dcm::service::ServiceValidation::ConfirmationStatusType& confirmation_status_type,
        const uint16_t request_handle) override;

private:
    /*
     * \brief Logging context instance
     */
    ara::log::Logger& log_;
};

} /* namespace processors */
} /* namespace dcm_calculator_plugin_typed */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */

#endif  // PLUGINS_DCMCALCULATORPLUGINTYPED_HANDLER_DCM_CALCULATOR_SERVICE_VALIDATION_PROCESSOR_H_
