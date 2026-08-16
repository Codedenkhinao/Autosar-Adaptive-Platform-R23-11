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

#ifndef PLUGINS_DUMMYMIDDLEWARE_EXAMPLEAPPLICATION_CALCULATOR_ROUTINE_HANDLER_H_
#define PLUGINS_DUMMYMIDDLEWARE_EXAMPLEAPPLICATION_CALCULATOR_ROUTINE_HANDLER_H_

#include "ara/diag/uds_transport/protocol_types.h"
#include "dcm/service/processors/routine_handler.h"
#include "middleware/skeleton_stub.h"
#include "uds/session_type.h"

namespace ara
{
namespace diag
{
namespace plugins
{
namespace dummy_middleware
{
namespace example_application
{

/**
 * \brief Example implementation of an application which provides RoutineService.
 */
class CalculatorRoutineHandler
    : public dcm::service::RoutineHandler
    , public plugins::dummy_middleware::middleware::SkeletonStub
{
public:
    /**
     * \brief Typedef for routine function with request.
     */
    typedef std::function<RoutineResult(const uds_transport::ByteVector&)> routineFct;

    RoutineResult HandleStart(const uds_transport::ByteVector& request)
    {
        RoutineResult result = {dcm::service::kERoutineUndefined};
        if (this->routine_start_ != nullptr) {
            result = routine_start_(request);
        }
        return result;
    }

    RoutineResult HandleStop(const uds_transport::ByteVector& request)
    {
        RoutineResult result = {dcm::service::kERoutineUndefined};
        if (routine_stop_ != nullptr) {
            result = routine_stop_(request);
        }
        return result;
    }

    RoutineResult HandleRequestResult(const uds_transport::ByteVector& request)
    {
        RoutineResult result = {dcm::service::kERoutineUndefined};
        if (routine_request_result_ != nullptr) {
            result = routine_request_result_(request);
        }
        return result;
    }

    RoutineResult ChkStartRoutineServiceRequestValid(const uds_transport::ByteVector& request)
    {
        RoutineResult result = {dcm::service::kERoutineUndefined};
        if (routine_chk_start_request_ != nullptr) {
            result = routine_chk_start_request_(request);
        }
        return result;
    }

    RoutineResult ChkStopRoutineServiceRequestValid(const uds_transport::ByteVector& request)
    {
        RoutineResult result = {dcm::service::kERoutineUndefined};
        if (routine_chk_stop_request_ != nullptr) {
            result = routine_chk_stop_request_(request);
        }
        return result;
    }

    bool IsRoutineSupportedInSession(const ara::diag::uds::SessionType session)
    {
        switch (session) {
        case ara::diag::uds::SessionType::kExtendedDiagnostic:
        case ara::diag::uds::SessionType::kProgramming: {
            return true;
        } break;

        default: {
            return false;
        }
        }
    }

    bool IsSubFunctionSupported(dcm::service::RoutineServiceSubFunction sub_function)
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

    /**
     * \brief Constructor for CalculatorRoutineHandler.
     *
     * \param routine_id The routine id the handler is for.
     * \param routine_start The function to call to start the routine.
     * \param routine_stop The function to call to stop the routine.
     * \param routine_request_result The function to call to request routine results.
     * \param routine_chk_start_request The function to call to check the request for start routine.
     * \param routine_chk_stop_request The function to call to check the request for stop routine.
     */
    CalculatorRoutineHandler(uint16_t routine_id,
        routineFct routine_start,
        routineFct routine_stop,
        routineFct routine_request_result,
        routineFct routine_chk_start_request,
        routineFct routine_chk_stop_request)
        : RoutineHandler(routine_id)
        , routine_start_(routine_start)
        , routine_stop_(routine_stop)
        , routine_request_result_(routine_request_result)
        , routine_chk_start_request_(routine_chk_start_request)
        , routine_chk_stop_request_(routine_chk_start_request)
    { }

private:
    /**
     * \brief function pointer to the start function.
     */
    routineFct routine_start_;

    /**
     * \brief function pointer to the stop function.
     */
    routineFct routine_stop_;

    /**
     * \brief function pointer to the request_result function.
     */
    routineFct routine_request_result_;

    /**
     * \brief function pointer to the start routine request validation function.
     */
    routineFct routine_chk_start_request_;

    /**
     * \brief function pointer to the stop routine request validation function.
     */
    routineFct routine_chk_stop_request_;
};

} /* namespace example_application */
} /* namespace dummy_middleware */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */

#endif  // PLUGINS_DUMMYMIDDLEWARE_EXAMPLEAPPLICATION_CALCULATOR_ROUTINE_HANDLER_H_
