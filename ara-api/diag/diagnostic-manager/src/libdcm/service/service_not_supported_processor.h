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

#ifndef SOURCE_DCM_SERVICE_SERVICE_NOT_SUPPORTED_PROCESSOR_H_
#define SOURCE_DCM_SERVICE_SERVICE_NOT_SUPPORTED_PROCESSOR_H_

#include "common/service_processor.h"

#include "uds_transport/uds_message_ext.h"
#include "dcm/conversation/conversation.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

/**
 * \brief Class for all services which are not supported by the current implementation.
 */
class ServiceNotSupportedProcessor : public ServiceProcessor
{
public:
    ServiceNotSupportedProcessor();
    virtual ~ServiceNotSupportedProcessor() = default;

    /**
     * \brief Executes the checks specified by ISO-14229 and handles the request of the message.
     *
     * \param message The Uds message with the request.
     * \param conversation The conversation context in which the service will be handled.
     * \param request_handle The request handle of the current request
     */
    ServiceProcessor::Response CheckAndHandleMessage(const ara::diag::uds_transport::UdsMessageExt& message,
        conversation::Conversation& conversation) override;
};

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif /* SOURCE_DCM_SERVICE_SERVICE_NOT_SUPPORTED_PROCESSOR_H_ */
