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

#ifndef SOURCE_DEM_EVENTS_STATUS_HANDLER_H_
#define SOURCE_DEM_EVENTS_STATUS_HANDLER_H_

#include <functional>

#include "ara/diag/impl_type_monitoractiontype.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief Common interface for different stati that need handling of some sort.
///
/// This interface can be used to set, update and retrieve a status.
///
/// @uptrace{SWS_DM_00214}
template <class Status>
class StatusHandler
{
public:
    virtual ~StatusHandler() = default;

    /// @brief Access the current status.
    ///
    /// @returns the status that is being handled by this object
    virtual const Status& GetStatus() const noexcept = 0;

    /// @brief Update the handled status according to reported actionType.
    ///
    /// @param actionType the reported monitor action that triggered the status change
    /// @param failureCycleCountReached whether the event has reached its failure cycle threshold
    virtual void SetStatus(ara::diag::MonitorActionType actionType, bool failureCycleCountReached) noexcept = 0;

    /// @brief Reset the status by only setting the kTestFailed bit to false.
    ///
    /// @uptrace{SWS_DM_00215}
    virtual void Reset() noexcept = 0;

    /// @brief Clears the handled status status and sets it to its default value.
    ///
    /// Clearing the handled status might also trigger a notification event to be sent.
    virtual void Clear() noexcept = 0;

    /// @brief Update the status when an OpCycle started
    virtual void OpCycleStartedStatusChange() noexcept = 0;

    /// @brief Update the status when an OpCycle stopped
    virtual void OpCycleStoppedStatusChange() noexcept = 0;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // SOURCE_DEM_EVENTS_STATUS_HANDLER_H_
