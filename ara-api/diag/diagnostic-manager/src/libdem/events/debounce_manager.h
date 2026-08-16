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

#ifndef SOURCE_DEM_EVENTS_DEBOUNCE_MANAGER_H_
#define SOURCE_DEM_EVENTS_DEBOUNCE_MANAGER_H_

#include <cstdint>
#include <memory>

#include "ara/core/optional.h"

#include "ara/diag/impl_type_monitoractiontype.h"

#include "dem/events/dem_event_fwd.h"
#include "dem/types/std_types.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

class DebounceManager
{
public:
    typedef std::shared_ptr<DebounceManager> Ptr;

    /// @brief Constructor of DebounceManager class
    ///
    /// @param event Associated event
    ///
    /// @uptrace{SWS_DM_00085}
    explicit DebounceManager(DemEvent* event);

    virtual ~DebounceManager() = default;

    /// @brief DemEvent calls IndicateReportedStatus when SetEventStatus is called and passes reported status
    virtual void IndicateReportedStatus(ara::diag::MonitorActionType actionType) = 0;

    /// @brief Returns current fault detection counter value
    ///
    /// @returns the current value of the internally stored FDC
    virtual int8_t GetFaultDetectionCounter() = 0;

    /// @brief Notification on Operation Cycle state transition
    virtual void ResetOnOperationCycleChange() = 0;

    /// @brief Resets debounce status
    virtual void ResetDebounceStatus() = 0;

    /// @brief Access the last reported monitor action.
    ///
    /// @returns the last reported monitor action
    ara::core::Optional<ara::diag::MonitorActionType> GetLastReportedMonitorAction() const noexcept;

protected:
    /// @brief Referenced event
    void NotifyEvent(ara::diag::MonitorActionType actionType);

    /// @brief Referenced event
    DemEvent* event_;

    /// @brief Caches the last reported monitor action
    ara::core::Optional<ara::diag::MonitorActionType> lastReportedMonitorAction_;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif /* SOURCE_DEM_EVENTS_DEBOUNCE_MANAGER_H_  */
