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

#ifndef LIB_LIBDMCOMMON_INCLUDE_DCM_SERVICE_I_SERVICE_VALIDATION_H_
#define LIB_LIBDMCOMMON_INCLUDE_DCM_SERVICE_I_SERVICE_VALIDATION_H_

#include <memory>
#include "ara/core/string.h"

#include "uds_transport/uds_message_ext.h"
#include "uds/uds_error_code.h"
#include "uds/session_type.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

/**
 * \brief Interface class for ServiceValidation.
 */
class ServiceValidation
{
public:
    /**
     * \brief A enum representing the ConfirmationStatusTypes
     */
    enum ConfirmationStatusType
    {
        positiveResponseOK = 0x00,
        positiveResponseNotOK = 0x01,
        negativeResponseOK = 0x02,
        negativeResponseNotOK = 0x03
    };

    /**
     * \brief A shared pointer to a ServiceValidation object.
     */
    typedef std::shared_ptr<ServiceValidation> Ptr;

    /**
     * \brief The return type of CheckMessage
     */
    typedef struct
    {
        /// Flag to indicate whether processing of a diagnostic request shall continue.
        bool continue_processing_;
        /// UDS error code to send to the tester in case continue_processing_ == false.
        ara::diag::uds::UdsNegativeResponseCode negative_response_code_;
    } Response;

    /**
     * \brief Constructor for ServiceProcessor.
     */
    explicit ServiceValidation(const ara::core::String& manufacturer_validation_proccessor_name);

    virtual ~ServiceValidation() = default;

    /**
     * \brief Perform generic parameter checks on the message and process the message in case the check succeeds.
     *
     * \param message The UDS message specifying the request to be executed.
     * \param session The session context in which the service will be handled.
     * \param request_handle The request handle of the current request
     * \return A response containing a flag if the message has to be processed and a negative response code .
     */
    virtual Response Validate(const ara::diag::uds_transport::UdsMessageExt& /*message*/,
        const ara::diag::uds::SessionType /*session*/,
        const uint16_t /*request_handle*/)
    {
        return {true, ara::diag::uds::UdsNegativeResponseCode::kPositiveResponse};
    }

    /**
     * \brief Confirmation Callout function
     *
     * \param session The session context in which the service will be handled.
     * \param confirmation_status_type The status type of the transmitted message.
     * \param request_handle The request handle of the current request
     */
    virtual void Confirmation(const ara::diag::uds::SessionType /*session*/,
        const ConfirmationStatusType& /*confirmation_status_type*/,
        const uint16_t /*request_handle*/)
    { }

    /**
     * \brief Returns a descriptive name for this service processor.
     */
    const ara::core::String& GetName() const
    {
        return name_;
    }

private:
    /**
     * \brief Name of the service processor
     */
    ara::core::String name_;
};

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // LIB_LIBDMCOMMON_INCLUDE_DCM_SERVICE_I_SERVICE_VALIDATION_H_
