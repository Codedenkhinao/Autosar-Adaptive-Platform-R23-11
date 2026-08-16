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

#ifndef SOURCE_DEM_EVENTS_EVENT_STATUS_HANDLER_H_
#define SOURCE_DEM_EVENTS_EVENT_STATUS_HANDLER_H_

#include "dem/events/status_handler.h"

#include <functional>

#include "ara/diag/impl_type_monitoractiontype.h"

#include "dem/types/dtc_status.h"
#include "dem/types/event_status.h"
#include "dem/types/std_types.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief EventStatusHandler class with which one can handle the event status.
///
/// @uptrace{SWS_DM_00214}
/// @uptrace{SWS_DM_00216}
class EventStatusHandler : public StatusHandler<ara::diag::dem::types::EventStatus>
{
public:
    explicit EventStatusHandler(std::function<void(ara::diag::dem::types::EventStatus)> notifier);

    /// @copydoc StatusHandler::GetStatus()
    const ara::diag::dem::types::EventStatus& GetStatus() const noexcept override;

    /// @copydoc StatusHandler::SetStatus(ara::diag::MonitorActionType actionType)
    void SetStatus(ara::diag::MonitorActionType actionType, bool failureCycleCountReached = false) noexcept override;

    /// @copydoc StatusHandler::Reset()
    void Reset() noexcept override;

    /// @copydoc StatusHandler::Clear()
    void Clear() noexcept override;

    /// @copydoc StatusHandler::OpCycleStartedStatusChange()
    void OpCycleStartedStatusChange() noexcept override;

    /// @copydoc StatusHandler::OpCycleStoppedStatusChange()
    void OpCycleStoppedStatusChange() noexcept override;

private:
    /// @brief Keeps the current event status
    ara::diag::dem::types::EventStatus eventStatus_;

    /// @brief The function to call to notify subscribers that the event status changed
    ///
    /// @uptrace{SWS_DM_00219}
    /// @uptrace{SWS_DM_00220}
    std::function<void(ara::diag::dem::types::EventStatus)> notifier_;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // SOURCE_DEM_EVENTS_EVENT_STATUS_HANDLER_H_
