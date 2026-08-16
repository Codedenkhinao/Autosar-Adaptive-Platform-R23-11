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

#include "handler/dcm_calculator_routine_handler_add_arg.h"

#include <algorithm>
#include <exception>
#include <iomanip>
#include <memory>

#include "ara/com/exception.h"
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "common/multi_byte_type.h"
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "definitions.h"
#include "dcm/service/processors/routine_handler.h"
using ara::diag::dcm::service::RoutineHandler;
using ara::diag::dcm::service::RoutineStatus;

namespace ara
{
namespace diag
{
namespace plugins
{
namespace dcm_calculator_plugin_typed
{
namespace handler
{

DcmCalculatorRoutineHandler_AddArg::DcmCalculatorRoutineHandler_AddArg(uint16_t routine_id,
    std::shared_ptr<ProxyOwner<Proxy>> proxy_owner)
    : RoutineHandler(routine_id)
    , proxy_owner_(proxy_owner)
{ }

RoutineHandler::RoutineResult DcmCalculatorRoutineHandler_AddArg::HandleStart(const ByteVector& request)
{
    RoutineHandler::RoutineResult service_result{RoutineStatus::kERoutineUndefined, {}};
    ara::log::Logger& logger = ara::log::CreateLogger("DIAG", "Dcm Calculator Routine Handler");
    auto proxy = proxy_owner_->GetProxy();
    if (proxy) {
        // Deserialize parameter
        Calculator_IO_Datatype incoming_value{0};
        for (size_t i(0); i < std::min(sizeof(Calculator_IO_Datatype), request.size()); ++i) {
            SetByte(incoming_value, request.at(request.size() - i - 1), i);
        }

        // Middleware interaction
        auto future = proxy->AddArgMethod_Start(incoming_value);
        future.wait();
        Proxy::AddArgMethod_StartOutput routine_result;

        try {
            routine_result = future.get();
        } catch (ara::com::ApplicationErrorException& e) {
            logger.LogError() << "Exception caught in Calculator-Plugin." << e.what() << ".";
            routine_result.responseValid = false;
        }

        // Serialize return value
        if (routine_result.responseValid) {
            service_result.error_code = RoutineStatus::kERoutineNoError;
            Calculator_IO_Datatype outgoing_value(routine_result.response);
            service_result.status_record.reserve(sizeof(Calculator_IO_Datatype));
            for (size_t i(0); i < sizeof(Calculator_IO_Datatype); ++i) {
                service_result.status_record.push_back(GetByte(outgoing_value, sizeof(Calculator_IO_Datatype) - i - 1));
            }
        } else {
            service_result.error_code = RoutineStatus::kERoutineInternalError;
        }
    } else {
        service_result.error_code = RoutineStatus::kERoutineHandlerNotAvailable;
    }

    // Send response
    return service_result;
}

RoutineHandler::RoutineResult DcmCalculatorRoutineHandler_AddArg::HandleStop(const ByteVector& /*request*/)
{
    return {RoutineStatus::kERoutineInternalError, {}};
}

RoutineHandler::RoutineResult DcmCalculatorRoutineHandler_AddArg::HandleRequestResult(const ByteVector& /*request*/)
{
    return {RoutineStatus::kERoutineInternalError, {}};
}

RoutineHandler::RoutineResult DcmCalculatorRoutineHandler_AddArg::ChkStartRoutineServiceRequestValid(
    const ByteVector& request)
{
    RoutineHandler::RoutineResult result{RoutineStatus::kERoutineUndefined, {}};
    if (request.size() == sizeof(Calculator_IO_Datatype)) {
        result.error_code = dcm::service::RoutineStatus::kERoutineNoError;
    }
    return result;
}

RoutineHandler::RoutineResult DcmCalculatorRoutineHandler_AddArg::ChkStopRoutineServiceRequestValid(
    const ByteVector& request)
{
    RoutineHandler::RoutineResult result{RoutineStatus::kERoutineUndefined, {}};
    if (request.size() == 0) {
        result.error_code = dcm::service::RoutineStatus::kERoutineNoError;
    } else {
        result.error_code = dcm::service::RoutineStatus::kERoutineRequestInvalid;
    }
    return result;
}

bool DcmCalculatorRoutineHandler_AddArg::IsRoutineSupportedInSession(const SessionType session)
{
    switch (session) {
    case SessionType::kExtendedDiagnostic:
    case SessionType::kProgramming: {
        return true;
    } break;

    default: {
        return false;
    }
    }
}

bool DcmCalculatorRoutineHandler_AddArg::IsSubFunctionSupported(dcm::service::RoutineServiceSubFunction sub_function)
{
    switch (sub_function) {
    case dcm::service::kStartRoutine:
        return true;
    case dcm::service::kStopRoutine:
    case dcm::service::kRequestRoutineResults:
        return false;
    }
    return false;
}

} /* namespace handler */
} /* namespace dcm_calculator_plugin_typed */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */
