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

#ifndef ARA_DIAG_DEM_EVENTS_DEM_DTC_MANAGER_H_
#define ARA_DIAG_DEM_EVENTS_DEM_DTC_MANAGER_H_

#include <cstdint>
#include <mutex>

#include "common/dtc_error_code.h"
#include "dem/dem_runtime_context.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief The DemDtcManager is the DEM interface for clearing dtcs.
class DemDtcManager
{
public:
    /// @brief Initializes the dtc manager with the given runtime context
    ///
    /// @param context The Runtime context is used for accesing configurated dtc and dtc groups
    explicit DemDtcManager(runtime::DemRuntimeContext& context);
    virtual ~DemDtcManager() = default;

    /// @brief Clears the DTC specified by the provided id. If the parameter refers to
    /// a DTC Group, all DTCs within this group are cleared.
    ///
    /// @param groupOfDtc The identifier of a single dtc or a dtc group.
    ///
    /// @return The result of clearing the dtc/dtcs
    ///
    /// @uptrace{SWS_DM_00114}
    /// @uptrace{SWS_DM_00060}
    /// @uptrace{SWS_DM_00116}
    /// @uptrace{SWS_DM_00125}
    /// @uptrace{SWS_DM_00262}
    /// @uptrace{SWS_DM_00060}
    virtual ClearDtcErrorCode ClearDTC(const uint32_t groupOfDtc);

protected:
    /// @brief Checks if the dtc/dtcGroup is configured (i.e. defined in config)
    ///
    /// @param groupOfDtc The identifier for a dtc/dtcGroup that is checked
    ///
    /// @return true if a dtc/dtcGroup with the provided identifier has been configured, else false
    virtual bool IsDTCConfigured(const uint32_t groupOfDtc) const;

    /// @brief Checks whether the ClearDTC operation is allowed based on common properties set in the DEXT
    ///
    /// @param groupOfDTCs The dtc/dtcGroup to check for clear allowance
    ///
    /// @return true if the dtc/dtcGroup with the provided id can be cleared according
    /// to the DiagnosticCommonProps configuration, else false
    ///
    /// @uptrace{SWS_DM_00159}
    virtual bool IsDTCClearAllowedByCommonProperties(const uint32_t groupOfDTCs) const;

    /// @brief mutex that prevents multiple clear operations at the same time
    static std::mutex clearDtcMutex_;

    /// @brief The context for retrieving configured dtcs
    runtime::DemRuntimeContext& context_;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIAG_DEM_EVENTS_DEM_DTC_MANAGER_H_
