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

#include "dem/service_skeleton/diagnostic_event_impl.h"

#include <exception>
#include "boost/property_tree/ptree.hpp"

#include "ara/diag/impl_type_eventstatusbytetype.h"
using ara::diag::EventStatusByteType;
#include "ara/diag/impl_type_debouncingstatetype.h"
using ara::diag::DebouncingStateType;
#include "ara/diag/impl_type_faultdetectioncountertype.h"
using ara::diag::FaultDetectionCounterType;
#include "ara/diag/impl_type_dtcformattype.h"
using ara::diag::DTCFormatType;

#include "dem/events/dem_dtc.h"
#include "dem/events/dem_event.h"
#include "ara/core/abort.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace service
{

DiagnosticEventImpl::DiagnosticEventImpl(const ara::com::InstanceIdentifier& instanceId, dem::event::DemEvent* demEvent)
    : Skeleton(instanceId)
    , demEvent_(demEvent)
    , eventStatus_()
{
    EventStatus.Update(static_cast<EventStatusByteType>(eventStatus_.Get()));
}

auto DiagnosticEventImpl::FaultDetectionCounter() -> decltype(Skeleton::FaultDetectionCounter())
{
    auto debounceCounter = static_cast<FaultDetectionCounterType>(demEvent_->GetFaultDetectionCounter());

    decltype(Skeleton::FaultDetectionCounter())::PromiseType promise;
    Skeleton::FaultDetectionCounterOutput output;
    output.faultDetectionCounter = debounceCounter;
    promise.set_value(output);

    return promise.get_future();
}

auto DiagnosticEventImpl::GetDebouncingOfEvent() -> decltype(Skeleton::GetDebouncingOfEvent())
{
    auto debouncingState = static_cast<DebouncingStateType>(demEvent_->GetDebouncingOfEvent());

    decltype(Skeleton::GetDebouncingOfEvent())::PromiseType promise;
    Skeleton::GetDebouncingOfEventOutput output;
    output.debouncingState = debouncingState;
    promise.set_value(output);

    return promise.get_future();
}

auto DiagnosticEventImpl::GetDTCOfEvent(const DTCFormatType& DTCFormat) -> decltype(Skeleton::GetDTCOfEvent(DTCFormat))
{
    decltype(Skeleton::GetDTCOfEvent(DTCFormat))::PromiseType promise;
    Skeleton::GetDTCOfEventOutput output;

    if (demEvent_->GetDtc()) {
        output.DTCOfEvent = demEvent_->GetDtc()->GetValue();

        switch (DTCFormat) {
        case DTCFormatType::kDTCFormatOBD:
        case DTCFormatType::kDTCFormatUDS:
        case DTCFormatType::kDTCFormatJ1939:
            promise.set_value(output);
            break;
        default:
            ara::core::Abort("Invalid type");
            break;
        }
    } else {
        // No registered DTC => return exception.
        // TODO(xxx): Replace Exception by UnexpectedApplicationException when available.
        promise.set_exception(std::make_exception_ptr(std::runtime_error("No DTC registered for event.")));
    }

    return promise.get_future();
}

auto DiagnosticEventImpl::SetClearAllowed(const bool& IsClearAllowed)
    -> decltype(Skeleton::SetClearAllowed(IsClearAllowed))
{
    decltype(Skeleton::SetClearAllowed(IsClearAllowed))::PromiseType promise;
    demEvent_->SetClearAllowed(IsClearAllowed);
    promise.set_value();
    return promise.get_future();
}

void DiagnosticEventImpl::Notify(const ara::diag::dem::types::EventStatus newEventStatus)
{
    std::lock_guard<std::mutex> lock{eventStatusMutex_};

    eventStatus_ = newEventStatus;
    EventStatus.Update(static_cast<EventStatusByteType>(eventStatus_.Get()));
}

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara
