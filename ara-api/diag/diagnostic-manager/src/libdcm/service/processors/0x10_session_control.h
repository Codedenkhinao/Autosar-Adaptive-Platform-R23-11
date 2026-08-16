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

#ifndef SOURCE_DCM_SERVICE_PROCESSORS_0X10_SESSION_CONTROL_H_
#define SOURCE_DCM_SERVICE_PROCESSORS_0X10_SESSION_CONTROL_H_

#include "boost/property_tree/ptree.hpp"

#include "uds_transport/uds_message_ext.h"
#include "dcm/conversation/conversation.h"
#include "common/service_processor_with_sid.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

/**
 * \brief This is the supported payload size for SessionControl service.
 */
static const uint8_t kSessionControlPayloadSize = 2;

/**
 * \brief Enumerator with supported negative response codes.
 * ISO14229-1:2013 Table-30
 */
enum SessionControlNegativeResponseCode : uint8_t
{
    kSubfunctionNotSupported = 0x12,
    kIncorrectMessageLengthOrInvalidFormat = 0x13,
    kConditionsNotCorrect = 0x22
};

/**
 * \brief The DiagnosticSessionControl service is used to enable different diagnostic
 * sessions in the diagnostic server.
 *
 * \uptrace{SWS_DM_00226}
 **/
class SessionControl : public ara::diag::ServiceProcessorWithSid
{
public:
    /**
     * \brief Constructor for the SessionControl ServiceProcessor.
     *
     * \param sid The UDS Service ID that this ServiceProcessorWithSid shall handle.
     * \param config The configuration subtree for this service processor.
     */
    explicit SessionControl(const boost::property_tree::ptree& config);
    virtual ~SessionControl() = default;

    inline bool HasSubFunctions() const override
    {
        return true;
    }

    /**
     * \brief The handler for session control.
     *
     * \param message The request message of the service.
     * \param conversation The conversation context in which the service will be handled.
     *
     * \uptrace{SWS_DM_00096}
     * \uptrace{SWS_DM_00097}
     * \uptrace{SWS_DM_00098}
     * \uptrace{SWS_DM_00100}
     * \uptrace{SWS_DM_00111}
     * \uptrace{SWS_DM_00227}
     * \uptrace{SWS_DM_00228}
     */
    ServiceProcessor::Response HandleMessage(const ara::diag::uds_transport::UdsMessageExt& message,
        conversation::Conversation& conversation) override;

private:
    /**
     *  \brief Function to create positive response in session control
     *
     *  \param requested_session SessionType the response should contain
     *  \param message reference of the message
     *  \param conversation pointer of the conversation
     *
     *  \return constructed response
     */
    static ServiceProcessor::Response CreatePositiveSessionControlResponse(
        const ara::diag::uds_transport::UdsMessageExt& message,
        const conversation::Conversation& conversation);
};

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif /* SOURCE_DCM_SERVICE_PROCESSORS_0X10_SESSION_CONTROL_H_ */
