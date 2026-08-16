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

#ifndef SOURCE_DEM_DIAGNOSTIC_EVENT_MANAGER_INTERFACE_H_
#define SOURCE_DEM_DIAGNOSTIC_EVENT_MANAGER_INTERFACE_H_

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/

#include <memory>

#include "ara/core/optional.h"
#include "ara/core/vector.h"

#include "common/dtc_error_code.h"
#include "dem/events/dem_dtc_fwd.h"

namespace ara
{
namespace diag
{
namespace dem
{

/**
 * Internal Interface of DEM component to provide access to diagnostic features required by DCM.
 */
class DEMInterface
{
public:
    DEMInterface() = default;
    virtual ~DEMInterface() = default;

    /**
     * \brief Enable DTC Setting.
     */
    virtual void EnableDTCSetting() = 0;

    /**
     * \brief Disable DTC Setting.
     */
    virtual void DisableDTCSetting() = 0;

    /// @brief Clear a DTC, identified by the given dtc/dtcGroup identifier
    ///
    /// @param groupOfDtc The identifier for a single dtc or a group of dtcs
    /// according to the UDS standard.
    ///
    /// @return The resulting error code for processing this request
    virtual ClearDtcErrorCode ClearDTC(uint32_t groupOfDtc) = 0;

    /// @brief Access a list of DTCs filtered by a given @a mask.
    ///
    /// Filtering works by (@a dtcStatusMask & @a dtcStatusAvailabilityMask & DemDtc::GetStatus()) != 0
    ///
    /// @param dtcStatusMask a mask which shall be used for filtering
    /// @param dtcStatusAvailabilityMask a DTCStatus which shall be used for filtering
    /// @returns a list of shared pointers to DTC objects
    ///
    /// @uptrace{SWS_DM_00245}
    virtual ara::core::Vector<std::shared_ptr<ara::diag::dem::event::DemDtc>> GetDTCsFilteredBy(uint8_t dtcStatusMask,
        uint8_t dtcStatusAvailabilityMask)
        = 0;

    /// @brief Access a single DTC by its @a dtcValue.
    ///
    /// @param dtcValue an ID of a single dtc
    /// @returns a single shared pointer to a DTC object, wrapped in an optional
    ///
    /// @uptrace{SWS_DM_00246}
    // TODO(AP-8003): the DID should be represented as 16bit value, not 4byte!
    virtual const ara::core::Optional<std::shared_ptr<ara::diag::dem::event::DemDtc>> GetDTCBy(uint32_t dtcValue) = 0;
};

} /* namespace dem */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DEM_DIAGNOSTIC_EVENT_MANAGER_INTERFACE_H_
