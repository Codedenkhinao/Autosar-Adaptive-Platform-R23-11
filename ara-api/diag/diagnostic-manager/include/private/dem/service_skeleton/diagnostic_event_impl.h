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

#ifndef ARA_DIA_DEM_SERVICE_SKELETON_DIAGNOSTIC_EVENT_IMPL_H
#define ARA_DIA_DEM_SERVICE_SKELETON_DIAGNOSTIC_EVENT_IMPL_H

#include "ara/diag/diagnostic_manager/diagnosticevent_skeleton.h"

#include <memory>

#include "ara/com/instance_identifier.h"

#include "dem/types/event_status.h"

namespace ara
{
namespace diag
{
namespace dem
{

namespace event
{
class DemEvent;  // forward declaration
}  // namespace event

namespace service
{

/// @brief Implementation of DiagnosticEvent Interface skeleton.
///
/// @uptrace{SWS_DM_00008}
/// @uptrace{SWS_DM_00168}
/// @uptrace{SWS_DM_00219}
/// @uptrace{SWS_DM_00220}
class DiagnosticEventImpl : public ara::diag::diagnostic_manager::skeleton::DiagnosticEventSkeleton
{
    using Skeleton = ara::diag::diagnostic_manager::skeleton::DiagnosticEventSkeleton;

public:
    /// @brief Constructor of DiagnosticEventImpl.
    ///
    /// @param instanceId the ServiceInstance Id
    /// @param demEvent the Dem Event related to the newly created service instance
    DiagnosticEventImpl(const ara::com::InstanceIdentifier& instanceId, dem::event::DemEvent* demEvent);

    /// @brief Access the current value of fault detection counter of this event.
    ///
    /// @returns a future associated to the FaultDetectionCounterOutput
    auto FaultDetectionCounter() -> decltype(Skeleton::FaultDetectionCounter()) override;

    /// @brief Gets the debouncing status of an event
    ///
    /// @returns A future associated to the GetDebouncingOfEventOutput
    auto GetDebouncingOfEvent() -> decltype(Skeleton::GetDebouncingOfEvent()) override;

    /// @brief Access the DTC associated to the Diagnostic Event, which is represented by the given ServiceInterface.
    ///
    /// This also applies formatting of the returned value.
    ///
    /// @param DTCFormat the format to apply before returning
    /// @returns the DTC assigned to this event, formatted by DTCFormat
    /// @note: Right now, DTCFormat is ignored!
    auto GetDTCOfEvent(const ara::diag::DTCFormatType& DTCFormat)
        -> decltype(Skeleton::GetDTCOfEvent(DTCFormat)) override;

    /// @brief Set the clear allowance flag for the event.
    ///
    /// @param IsClearAllowed
    /// @returns
    auto SetClearAllowed(const bool& IsClearAllowed) -> decltype(Skeleton::SetClearAllowed(IsClearAllowed)) override;

    /// @brief Sets the field value of EventStatus to the new value and notifies subscribers about the change
    ///
    /// @param newEventStatus the new event status about which subscribers shall be informed
    ///
    /// @uptrace{SWS_DM_00219}
    /// @uptrace{SWS_DM_00220}
    void Notify(const ara::diag::dem::types::EventStatus newEventStatus);

private:
    /// @brief The associated DEM Event object
    dem::event::DemEvent* demEvent_;

    /// @brief The internally managed buffer of parent's EventStatus field
    ara::diag::dem::types::EventStatus eventStatus_;

    /// @brief Mutex to guard against concurrent modifications of eventStatus_.
    std::mutex eventStatusMutex_;
};

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIA_DEM_SERVICE_SKELETON_DIAGNOSTIC_EVENT_IMPL_H
