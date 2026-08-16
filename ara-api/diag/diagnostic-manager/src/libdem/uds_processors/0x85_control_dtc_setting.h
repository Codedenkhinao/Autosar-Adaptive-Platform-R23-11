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

#ifndef SOURCE_DEM_UDS_PROCESSORS_0X85_CONTROL_DTC_SETTING_H_
#define SOURCE_DEM_UDS_PROCESSORS_0X85_CONTROL_DTC_SETTING_H_

#include <functional>

#include "boost/property_tree/ptree_fwd.hpp"

#include "ara/core/optional.h"

#include "runtime_dm.h"
#include "dcm/conversation/conversation.h"
#include "common/service_processor_with_sid.h"
#include "dcm/service/registry/session_registry.h"
#include "dem/diagnostic_event_manager_interface.h"
#include "uds_transport/uds_message_ext.h"
#include "uds/session_type.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace service
{

/**
 * \brief class which provides the ControlDTCSetting service
 */
class ControlDTCSetting : public ara::diag::ServiceProcessorWithSid
{
public:
    /**
     * \brief Constructor of ControlDTCSetting.
     *
     * \param sid The UDS Service ID that this ServiceProcessorWithSid shall handle.
     * \param config The config object.
     */
    ControlDTCSetting(const boost::property_tree::ptree& config,
        ara::diag::dem::DEMInterface& dem_if = ara::diag::RuntimeDM::GetInstance().GetDEMInterface());
    virtual ~ControlDTCSetting();

    /**
     * \brief The handler for Control DTC Setting.
     *
     * \param message The request message of the service.
     * \param session The session context in which the service will be handled, not used internally.
     *
     * \uptrace{SWS_DM_00229}
     * \uptrace{SWS_DM_00230}
     * \uptrace{SWS_DM_00231}
     * \uptrace{SWS_DM_00232}
     * \uptrace{SWS_DM_00233}
     */
    ServiceProcessor::Response HandleMessage(const ara::diag::uds_transport::UdsMessageExt& message,
        ara::diag::dcm::conversation::Conversation& conversation) override;

    void OnSessionChange(const ara::core::Optional<const ara::diag::uds::SessionType> newSession);

private:
    ServiceProcessor::Response VerifyLengthAndCallDem(const ara::diag::uds_transport::UdsMessageExt& message,
        const std::function<void(void)>& demif_func,
        bool new_state);
    ServiceProcessor::Response ExecutePositiveTransition(const ara::diag::uds_transport::UdsMessageExt& message,
        const std::function<void(void)>& demif_func,
        const bool new_state);

    bool dtc_setting_enabled_;
    diag::dem::DEMInterface& dem_if_;
    ara::core::Optional<ara::diag::dcm::service::SessionRegistry::SubscriberId> subscriber_id_;
};

} /* namespace service */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */

#endif  //  SOURCE_DEM_UDS_PROCESSORS_0X85_CONTROL_DTC_SETTING_H_
