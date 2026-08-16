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

#ifndef SOURCE_DCM_SERVICE_PROCESSORS_0X2E_WRITE_DID_H_
#define SOURCE_DCM_SERVICE_PROCESSORS_0X2E_WRITE_DID_H_

#include "boost/property_tree/ptree.hpp"

#include "ara/log/logger.h"

#include "common/i_diagnostic_manager_plugin_factory.h"
#include "uds_transport/uds_message_ext.h"
#include "dcm/conversation/conversation.h"
#include "multiplexed_processor.h"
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
 * \brief Definition of data record minimal mandatory byte length
 */
static const uint8_t kDataRecordMinLength = 1;

/**
 * \brief ServiceProcessor for the WriteDataByIdentifier service.
 */
class WriteDid
    : public ara::diag::ServiceProcessorWithSid
    , public MultiplexedDidProcessor
{
public:
    /**
     * \brief Constructor of WriteDid.
     *
     * \param sid The UDS Service ID that this ServiceProcessorWithSid shall handle.
     * \param plugin_factory The IDiagnosticManagerPluginFactory used to obtain additional DidHandler instances (calls
     * IDiagnosticManagerPluginFactory::GetDidHandler()).
     * \param config The config object.
     */
    WriteDid(common::IDiagnosticManagerPluginFactory& plugin_factory, const boost::property_tree::ptree& config);
    virtual ~WriteDid() = default;

    /**
     * \brief The message handler for write data by identifier service.
     *
     * \param message The request message of the service.
     * \param conversation The conversation context in which the service will be handled.
     *
     * \uptrace{SWS_DM_00096}
     * \uptrace{SWS_DM_00097}
     * \uptrace{SWS_DM_00098}
     * \uptrace{SWS_DM_00111}
     * \uptrace{SWS_DM_00186}
     * \uptrace{SWS_DM_00187}
     * \uptrace{SWS_DM_00188}
     * \uptrace{SWS_DM_00191}
     * \uptrace{SWS_DM_00364}: Negative response processing.
     *
     */
    ServiceProcessor::Response HandleMessage(const ara::diag::uds_transport::UdsMessageExt& message,
        conversation::Conversation& conversation) override;

private:
    /*
     * logging context instance
     */
    ara::log::Logger& log_;
};

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif /* SOURCE_DCM_SERVICE_PROCESSORS_0X2E_WRITE_DID_H_ */
