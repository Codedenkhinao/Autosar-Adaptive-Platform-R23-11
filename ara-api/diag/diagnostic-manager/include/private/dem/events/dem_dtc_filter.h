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

#ifndef ARA_DIAG_DEM_EVENTS_DEM_DTC_FILTER_H_
#define ARA_DIAG_DEM_EVENTS_DEM_DTC_FILTER_H_

#include "ara/core/optional.h"
#include "ara/core/vector.h"
#include "dem/dem_runtime_context.h"
#include "dem/events/dem_dtc_fwd.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief The class that can be used to filter DTCs that were configured in the DEXT.
///
/// @uptrace{SWS_DM_00245}
/// @uptrace{SWS_DM_00246}
class DemDtcFilter
{

public:
    /// @brief Initialize the DTC filter with a given runtime context
    ///
    /// @param context The Runtime context is used for accesing configurated dtc and dtc groups
    explicit DemDtcFilter(runtime::DemRuntimeContext& context);

    /// @copydoc DEMInterface::GetDTCsFilteredBy(uint8_t dtcStatusMask, uint8_t dtcStatusAvailabilityMask)
    ///
    /// @uptrace{SWS_DM_00245}
    ara::core::Vector<std::shared_ptr<event::DemDtc>> GetDTCsFilteredBy(uint8_t dtcStatusMask,
        uint8_t dtcStatusAvailabilityMask) const;

    /// @copydoc DEMInterface::GetDTCBy(uint32_t)
    ///
    /// @uptrace{SWS_DM_00246}
    const ara::core::Optional<std::shared_ptr<event::DemDtc>> GetDTCBy(uint32_t dtcValue);

private:
    /// @brief The context of the DEM for retrieving configured dtcs
    runtime::DemRuntimeContext& context_;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIAG_DEM_EVENTS_DEM_DTC_FILTER_H_
