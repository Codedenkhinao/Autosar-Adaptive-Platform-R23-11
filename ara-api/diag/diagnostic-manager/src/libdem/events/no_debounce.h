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

#ifndef SOURCE_DEM_EVENTS_NO_DEBOUNCE_H_
#define SOURCE_DEM_EVENTS_NO_DEBOUNCE_H_

#include "ara/diag/impl_type_monitoractiontype.h"

#include "debounce_manager.h"
#include "dem/events/dem_event.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/*
 * \uptrace{SWS_DM_00013}
 */
class NoDebounce : public DebounceManager
{
public:
    explicit NoDebounce(DemEvent* event);
    virtual ~NoDebounce() = default;

    /// @brief Reports a MonitorAction status to the debounce algorithm.
    ///
    /// Treats prefailed as failed and prepassed as passed.
    ///
    /// @param actionType the reported status
    ///
    /// @uptrace{SWS_DM_00089}
    void IndicateReportedStatus(ara::diag::MonitorActionType actionType) override;

    /**
     * \brief Returns current fault detection counter value
     */
    int8_t GetFaultDetectionCounter() override;

    /**
     * \brief Notification on Operation Cycle state transition
     */
    void ResetOnOperationCycleChange() override;

    /**
     * \brief Resets fault detection counter
     */
    void ResetDebounceStatus() override;

private:
    /**
     * The fault detection counter for which no debouncing is wanted
     */
    int8_t fault_detection_counter_;
};

} /* namespace event */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DEM_EVENTS_NO_DEBOUNCE_H_
