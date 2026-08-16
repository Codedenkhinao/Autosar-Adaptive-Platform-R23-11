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

#include "dem/events/event_status_handler.h"
#include "dem/events/dem_event.h"
using ara::diag::dem::types::EventStatus;
using ara::diag::dem::types::EventStatusBit;
#include "ara/diag/impl_type_monitoractiontype.h"
using ara::diag::MonitorActionType;

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

EventStatusHandler::EventStatusHandler(std::function<void(EventStatus)> notifier)
    : eventStatus_()
    , notifier_(notifier)
{ }

const EventStatus& EventStatusHandler::GetStatus() const noexcept
{
    return eventStatus_;
}

void EventStatusHandler::SetStatus(MonitorActionType status, bool failureCycleCountReached) noexcept
{
    (void)failureCycleCountReached;

    if (status == MonitorActionType::kFailed) {
        // Update test failed bit
        eventStatus_.Set(EventStatusBit::kTestFailed);
        eventStatus_.Set(EventStatusBit::kTestFailedThisOperationCycle);

        eventStatus_.Reset(EventStatusBit::kTestNotCompletedThisOperationCycle);

    } else if (status == MonitorActionType::kPassed) {
        // If test has passed we reset kTestFailed bit
        eventStatus_.Reset(EventStatusBit::kTestFailed);
        eventStatus_.Reset(EventStatusBit::kTestFailedThisOperationCycle);
        eventStatus_.Reset(EventStatusBit::kTestNotCompletedThisOperationCycle);
    }

    notifier_(eventStatus_);
}

void EventStatusHandler::Reset() noexcept
{
    eventStatus_.Reset(EventStatusBit::kTestFailed);

    notifier_(eventStatus_);
}

void EventStatusHandler::Clear() noexcept
{
    eventStatus_.Clear();

    notifier_(eventStatus_);
}

void EventStatusHandler::OpCycleStartedStatusChange() noexcept
{
    /* ToDo Check if each operation cycle kTestFailed needs reset */
    eventStatus_.Clear();

    notifier_(eventStatus_);
}

void EventStatusHandler::OpCycleStoppedStatusChange() noexcept
{
    notifier_(eventStatus_);
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
