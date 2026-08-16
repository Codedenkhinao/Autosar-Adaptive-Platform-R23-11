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

#ifndef ARA_DIAG_COMMON_SERVICE_PROCESSOR_H_
#define ARA_DIAG_COMMON_SERVICE_PROCESSOR_H_

#include <memory>
#include "ara/core/string.h"

#include "uds_transport/uds_message_ext.h"
#include "dcm/conversation/conversation.h"

namespace ara
{
namespace diag
{

/**
 * \brief base class for service processors.
 */
class ServiceProcessor
{
public:
    /**
     * \brief A shared pointer to a ServiceProcessor object.
     */
    typedef std::shared_ptr<ServiceProcessor> Ptr;

    /**
     * \brief Return Type for HandleMessage.
     *
     * The contents of response_message are only valid if send_response == true.
     */
    typedef struct
    {
        /**
         * \brief Should the response message be send?
         */
        bool send_response;
        /**
         * \brief The Uds response message.
         */
        ara::diag::uds_transport::UdsMessageExt response_message;
    } Response;

    /**
     * \brief Constructor for ServiceProcessor. Sets is_response_pending_handling_active_ to true.
     */
    ServiceProcessor(const ara::core::String& service_proccessor_name, bool is_response_pending_handling_active);

    virtual ~ServiceProcessor() = default;

    /**
     * \brief Perform generic parameter checks on the message and process the message in case the check succeeds.
     *
     * \param message The UDS message specifying the request to be executed.
     * \param session The session context in which the service will be handled.
     * \param request_handle The request handle in which the service will be handled.
     * \return A response containing either an error message or the response by HandleMessage().
     */
    virtual Response CheckAndHandleMessage(const ara::diag::uds_transport::UdsMessageExt& message,
        ara::diag::dcm::conversation::Conversation& conversation)
        = 0;

    /**
     * \brief Returns a descriptive name for this service processor.
     */
    ara::core::String GetName() const
    {
        return name_;
    }

    /**
     * \brief Getter for responsePendingHandlingIsActive_.
     */
    inline bool IsResponsePendingActive()
    {
        return is_response_pending_handling_active_;
    }

private:
    /**
     * \brief Name of the service processor
     */
    ara::core::String name_;

    /**
     * \brief is true when the response pending messages should be send while a request of this service processor is
     * handled.
     */
    bool is_response_pending_handling_active_;
};

} /* namespace diag */
} /* namespace ara */

#endif /* ARA_DIAG_COMMON_SERVICE_PROCESSOR_H_ */
