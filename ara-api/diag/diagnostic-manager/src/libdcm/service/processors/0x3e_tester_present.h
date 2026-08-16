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

#ifndef SOURCE_DCM_SERVICE_PROCESSORS_0X3E_TESTER_PRESENT_H_
#define SOURCE_DCM_SERVICE_PROCESSORS_0X3E_TESTER_PRESENT_H_

#include "boost/property_tree/ptree.hpp"

#include "dcm/conversation/conversation.h"
#include "common/service_processor_with_sid.h"
#include "uds_transport/uds_message_ext.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

/**
 * \brief This is the supported payload size for TesterPresent service.
 */
static const uint8_t kTesterPresentPayloadSize = 2;

/**
 * \brief This is the support tested present subfunction.
 */
static const uint8_t kTesterPresentZeroSubfunction = 0x00;

/**
 * \brief class which provides tester present handling.
 *
 * \uptrace{SWS_DM_00126}
 */
class TesterPresent : public ara::diag::ServiceProcessorWithSid
{
public:
    /**
     * \brief Constructor for the TesterPresent ServiceProcessor.
     *
     * \param sid The UDS Service ID that this ServiceProcessorWithSid shall handle.
     * \param config The configuration subtree for this service processor.
     */
    explicit TesterPresent(const boost::property_tree::ptree& config);
    virtual ~TesterPresent() = default;

    /**
     * \brief The handler for tester present.
     *
     * \param message The request message of the service.
     * \param conversation The conversation context in which the service will be handled.
     *
     * \uptrace{SWS_DM_00096}
     * \uptrace{SWS_DM_00097}
     * \uptrace{SWS_DM_00098}
     */
    ServiceProcessor::Response HandleMessage(const ara::diag::uds_transport::UdsMessageExt& message,
        conversation::Conversation& conversation) override;

    /**
     * \brief Is the requested subfunction supported?
     *
     * \param message The message with the requested subfunction.
     */
    inline bool IsSubfunctionSupported(const ara::diag::uds_transport::UdsMessageExt& message)
    {
        switch (message.GetSubFunction().value_or(0xFF)) {
        case 0x00:  // zeroSubFunction
        case 0x80:  // SuppressPositiveResponse
            return true;
        default:
            return false;
        }
    }
};

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_SERVICE_PROCESSORS_0X3E_TESTER_PRESENT_H_
