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

#include "raw_routine_handler.h"

#include <algorithm>
#include <memory>

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "dcm/service/processors/routine_handler.h"
using ara::diag::dcm::service::RoutineHandler;
using ara::diag::dcm::service::RoutineStatus;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;

namespace ara
{
namespace diag
{
namespace plugins
{
namespace raw_uds
{
namespace handler
{

RawRoutineHandler::RawRoutineHandler(uint16_t routine_id, uint16_t cmw_identifier_tuple)
    : RoutineHandler(routine_id)
    , proxy_owner_(std::make_shared<ProxyOwner<Proxy>>(cmw_identifier_tuple))
{ }

RoutineHandler::RoutineResult RawRoutineHandler::HandleStart(const ByteVector& request)
{
    RoutineHandler::RoutineResult service_result{RoutineStatus::kERoutineUndefined, {}};
    auto proxy = proxy_owner_->GetProxy();
    if (proxy) {
        // Middleware interaction
        auto future = proxy->Start(request);
        service_result.status_record = future.get().resp_DiagnosticDataElementName;
        /* TODO(x): error code should be transmitted as exception via ara::com */
        service_result.error_code = RoutineStatus::kERoutineNoError;
    } else {
        service_result.error_code = RoutineStatus::kERoutineHandlerNotAvailable;
    }
    return service_result;
}

RoutineHandler::RoutineResult RawRoutineHandler::HandleStop(const ByteVector& request)
{
    RoutineHandler::RoutineResult service_result{RoutineStatus::kERoutineUndefined, {}};
    auto proxy = proxy_owner_->GetProxy();
    if (proxy) {
        // Middleware interaction
        auto future = proxy->Stop(request);
        service_result.status_record = future.get().resp_DiagnosticDataElementName;
        /* TODO(x): error code should be transmitted as exception via ara::com */
        service_result.error_code = RoutineStatus::kERoutineNoError;
    } else {
        service_result.error_code = RoutineStatus::kERoutineHandlerNotAvailable;
    }
    return service_result;
}

RoutineHandler::RoutineResult RawRoutineHandler::HandleRequestResult(const ByteVector& request)
{
    RoutineHandler::RoutineResult service_result{RoutineStatus::kERoutineUndefined, {}};
    auto proxy = proxy_owner_->GetProxy();
    if (proxy) {
        // Middleware interaction
        auto future = proxy->RequestResults(request);
        service_result.status_record = future.get().resp_DiagnosticDataElementName;
        /* TODO(x): error code should be transmitted as exception via ara::com */
        service_result.error_code = RoutineStatus::kERoutineNoError;
    } else {
        service_result.error_code = RoutineStatus::kERoutineHandlerNotAvailable;
    }
    return service_result;
}

RoutineHandler::RoutineResult RawRoutineHandler::ChkStartRoutineServiceRequestValid(const ByteVector& /*request*/)
{
    // Check is handled in application
    return {RoutineStatus::kERoutineNoError, {}};
}

RoutineHandler::RoutineResult RawRoutineHandler::ChkStopRoutineServiceRequestValid(const ByteVector& /*request*/)
{
    // Check is handled in application
    return {RoutineStatus::kERoutineNoError, {}};
}

bool RawRoutineHandler::IsRoutineSupportedInSession(const SessionType /*session*/)
{
    // Routine is in all sessions supported
    return true;
}

bool RawRoutineHandler::IsSubFunctionSupported(dcm::service::RoutineServiceSubFunction sub_function)
{
    switch (sub_function) {
    case dcm::service::kStartRoutine:
    case dcm::service::kStopRoutine:
    case dcm::service::kRequestRoutineResults:
        return true;
    default:
        return false;
    }
}

} /* namespace handler */
} /* namespace raw_uds */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */
