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

#ifndef SOURCE_DEM_UDS_PROCESSORS_0x19_READ_DTC_INFORMATION_H_
#define SOURCE_DEM_UDS_PROCESSORS_0x19_READ_DTC_INFORMATION_H_

#include "boost/property_tree/ptree_fwd.hpp"

#include "ara/log/logger.h"

#include "uds_transport/uds_message_ext.h"
#include "dcm/conversation/conversation.h"
#include "common/service_processor_with_sid.h"
#include "0x19_read_dtc_information_config.h"
#include "dem/diagnostic_event_manager_interface.h"
#include "runtime_dm.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace service
{

/// @brief Class which provides the 0x19 ReadDTCInformation service.
class ReadDTCInformation : public ara::diag::ServiceProcessorWithSid
{
public:
    /// @brief Construct a UDS service ReadDTCInformation object.
    ///
    /// @param sid the SID for this service processor
    /// @param config the extract of dext which can contain configuration information
    /// @param dem the DEM interface that shall be used, defaults to the one returned by the RuntimeDM
    ReadDTCInformation(const boost::property_tree::ptree& config,
        ara::diag::dem::DEMInterface& dem = ara::diag::RuntimeDM::GetInstance().GetDEMInterface());

    virtual ~ReadDTCInformation() = default;

    /// @brief Process the request to the ReadDTCInformation service.
    ///
    /// Parts of this handling include: Parsing the request, checking payload lengths, handle different sub-functions
    /// and generating the adequate response
    ///
    /// @param request The request message of the service.
    /// @param session The session in which the service will be handled.
    /// @returns the resulting UDS response message
    ///
    /// @uptrace{SWS_DM_00244}
    /// @uptrace{SWS_DM_00245}
    /// @uptrace{SWS_DM_00246}
    ServiceProcessor::Response HandleMessage(const ara::diag::uds_transport::UdsMessageExt& request,
        ara::diag::dcm::conversation::Conversation& conversation) override;

    inline bool HasSubFunctions() const override
    {
        return true;
    }

private:
    ReadDTCInformationConfiguration m_config;
    dem::DEMInterface& m_dem;
    ara::log::Logger& m_logger;

    /// @brief Handle subfunctions 0x01 and 0x02 according to Tables 256, 270, 271/272 of ISO 14220-1:2013.
    ///
    /// @param request the request passed from HandleMessage()
    /// @param subfunction the subfunction byte, either 0x01 or 0x02
    /// @returns the resulting UDS response message
    ///
    /// @uptrace{SWS_DM_00244}
    /// @uptrace{SWS_DM_00245}
    ServiceProcessor::Response HandleSubfunctionRNODTCBSMOrRDTCBSM(
        const ara::diag::uds_transport::UdsMessageExt& request,
        const uint8_t subfunction);

    /// @brief Handle subfunction 0x04 according to Tables 257, 270, 274 of ISO 14220-1:2013.
    ///
    /// @param request the request passed from HandleMessage()
    /// @returns the resulting UDS response message
    ///
    /// @uptrace{SWS_DM_00246}
    ServiceProcessor::Response HandleSubfunctionRDTCSSBDTC(const ara::diag::uds_transport::UdsMessageExt& request);
};

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // SOURCE_DEM_UDS_PROCESSORS_0x19_READ_DTC_INFORMATION_H_
