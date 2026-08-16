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

#ifndef SOURCE_DEM_UDS_PROCESSORS_0x14_CLEAR_DIAGNOSITC_INFORMATION_H_
#define SOURCE_DEM_UDS_PROCESSORS_0x14_CLEAR_DIAGNOSITC_INFORMATION_H_

#include "boost/property_tree/ptree_fwd.hpp"

#include "uds_transport/uds_message_ext.h"
#include "uds/session_type.h"
#include "uds/uds_error_code.h"
#include "dcm/conversation/conversation.h"
#include "common/service_processor_with_sid.h"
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

/// @brief The payload size for a 0x14 UDS request as defined in the UDS standard
static const uint8_t kClearDiagnosticInformationPayloadSize = 3;

/// @brief Class which provides the 0x14 ClearDiagnosticinformation service.
///
/// @uptrace{SWS_DM_00090}
class ClearDiagnosticInformation : public ara::diag::ServiceProcessorWithSid
{
public:
    /// @brief Creates the service processor for the UDS 0x14 ClearDiagnosticInformation service
    ///
    /// @param sid The SID for this service processor
    /// @param config The extract of dext which can contain configuration information
    /// @param dem Instance of the DEMInterface which is used to invoke the DEM to clear a DTC
    ClearDiagnosticInformation(const boost::property_tree::ptree& config,
        ara::diag::dem::DEMInterface& dem = ara::diag::RuntimeDM::GetInstance().GetDEMInterface());

    virtual ~ClearDiagnosticInformation() = default;

    /// @brief Evaluation of parameters and forwarding the UDS request to DEM to clear DTCs
    ///
    /// @param message The request message of the service.
    /// @param session The session in which the service will be handled.
    ///
    /// @return Result of processing this UDS request is provided as a UDS response code which can
    /// be obtained from the Response struct
    ///
    /// @uptrace{SWS_DM_00091}
    /// @uptrace{SWS_DM_00092}
    /// @uptrace{SWS_DM_00113}
    /// @uptrace{SWS_DM_00114}
    /// @uptrace{SWS_DM_00115}
    /// @uptrace{SWS_DM_00122}
    /// @uptrace{SWS_DM_00159}
    /// @uptrace{SWS_DM_00160}
    /// @uptrace{SWS_DM_00161}
    /// @uptrace{SWS_DM_00162}
    /// @uptrace{SWS_DM_00163}
    /// @uptrace{SWS_DM_00164}
    /// @uptrace{SWS_DM_00147}
    ServiceProcessor::Response HandleMessage(const ara::diag::uds_transport::UdsMessageExt& message,
        ara::diag::dcm::conversation::Conversation& conversation) override;

private:
    /// @brief Checks whether the provided UDS message has the correct payload size and whether this
    /// UDS request is supported in the active diagnostic session
    ///
    /// @param message The received UDS request message
    /// @param session The active diagnostic session
    ///
    /// @return True if payload size is correct and the active session supports this UDS request,
    /// otherwise false
    ara::diag::uds::UdsNegativeResponseCode CheckPreconditions(const ara::diag::uds_transport::UdsMessageExt& message,
        const ara::diag::uds::SessionType session) const;

    /// @brief Invokes the DEM to clear the provided dtcs
    ///
    /// @param groupOfDTCs The dtc identifier that was provided in a UDS request message
    ///
    /// @return The resulting error code as received from DEM for clearing the provided DTC
    ara::diag::uds::UdsNegativeResponseCode ClearDTC(uint32_t groupOfDTCs) const;

    /// @brief Calculates the DTC identifier from the provided msg payload
    /// by shifting the bytes of the message payload into a single 32bit integer
    ///
    /// @param msg The UdsMessage which should contain the DTC identifier in its payload
    ///
    /// @return The DTC identifier as a single 32bit value
    uint32_t ExtractGroupOfDTCs(const ara::diag::uds_transport::UdsMessageExt& msg) const;

    /// @brief Checks whether the provided UDS error code is of type kPositiveResponse
    ///
    /// @param code The response code to check
    ///
    /// @return true if (code == kPositiveResponse) else false
    bool IsValid(const ara::diag::uds::UdsNegativeResponseCode code) const noexcept;

    /// @brief Helper method for checking whether the provided message has the correct payload size
    ///
    /// @param msg The msg whose payload size is checked
    ///
    /// @return True, if the payload size of msg conforms to the UDS standard
    bool HasCorrectPayloadSize(const ara::diag::uds_transport::UdsMessageExt& msg) const;

    /// @brief Converts the ClearDtcErrorCode received from DEM into the UDS error code
    /// Since the DEM also has a ClearDTC service which supports different error conditions,
    /// we need a additional ClearDtcErrorCode that supports every error condition to map this
    /// to the UDS and ClearDTC (DEM service) error code.
    ///
    /// @param error The error code to convert into UDS error code
    ///
    /// @return The UDS error code that maps to the provided DEM error code
    ara::diag::uds::UdsNegativeResponseCode GetUdsErrorCode(ClearDtcErrorCode error) const noexcept;

    /// @brief Interface to DEM for forwarding a ClearDTC request
    dem::DEMInterface& dem_;
};

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // SOURCE_DEM_UDS_PROCESSORS_0x14_CLEAR_DIAGNOSITC_INFORMATION_H_
