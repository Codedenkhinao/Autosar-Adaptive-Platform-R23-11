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

#ifndef LIB_LIBDMCOMMON_INCLUDE_DCM_SERVICE_PROCESSORS_ROUTINE_HANDLER_H_
#define LIB_LIBDMCOMMON_INCLUDE_DCM_SERVICE_PROCESSORS_ROUTINE_HANDLER_H_

#include <functional>
#include <iostream>
#include <memory>

#include "ara/diag/uds_transport/protocol_types.h"
#include "uds/session_type.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

enum RoutineStatus : uint8_t
{
    kERoutineNoError = 0x00,
    kERoutineUndefined = 0x01,
    kERoutineNotFound = 0x02,
    kERoutineRequestInvalid = 0x03,
    kERoutineInternalError = 0x04,
    kERoutineHandlerNotAvailable = 0x05
};

/**
 * \brief Enumerator with Subfunctions of the RoutineService service
 * ISO14229-1:2013 Table-379
 */
enum RoutineServiceSubFunction : uint8_t
{
    kStartRoutine = 0x01,
    kStopRoutine = 0x02,
    kRequestRoutineResults = 0x03,
};

/**
 * \brief Base class for for routine handler implementations.
 */
class RoutineHandler
{
public:
    /**
     * \brief A shared pointer to a RoutineHandler object.
     */
    typedef std::shared_ptr<RoutineHandler> Ptr;

    /**
     * \brief Result of a routine call
     */
    typedef struct
    {
        RoutineStatus error_code; /**< The error code of the RoutineResult. */
        uds_transport::ByteVector status_record; /**< The status_record of the RoutineResult. */
    } RoutineResult;

    /**
     * \brief Constructor of RoutineHandler.
     *
     * \param routine_id The routine id the handler is for.
     */
    explicit RoutineHandler(uint16_t routine_id)
        : routine_id_(routine_id)
    { }

    virtual ~RoutineHandler()
    { }

    /**
     * \brief Handler that gets called when starting a specific routine.
     *
     * \uptrace{SWS_DM_00210} Shall be satisfied by external implementation.
     */
    virtual RoutineResult HandleStart(const uds_transport::ByteVector& request) = 0;

    /**
     * \brief Handler that gets called when stopping a specific routine.
     *
     * \uptrace{SWS_DM_00212} Shall be satisfied by external implementation.
     */
    virtual RoutineResult HandleStop(const uds_transport::ByteVector& request) = 0;

    /**
     * \brief Handler that gets called when a result of a specific routine is requested.
     *
     * \uptrace{SWS_DM_00211} Shall be satisfied by external implementation.
     */
    virtual RoutineResult HandleRequestResult(const uds_transport::ByteVector& request) = 0;

    /**
     * \brief Handler that gets called to check if the routineServiceRequest contains valid data.
     */
    virtual RoutineResult ChkStartRoutineServiceRequestValid(const uds_transport::ByteVector& request) = 0;

    /**
     * \brief Handler that gets called to check if the routineServiceRequest contains valid data.
     */
    virtual RoutineResult ChkStopRoutineServiceRequestValid(const uds_transport::ByteVector& request) = 0;

    /**
     * \brief is the did supported to write in the current session?
     */
    virtual bool IsRoutineSupportedInSession(const ara::diag::uds::SessionType session) = 0;

    /**
     * \brief getter for the routine_id_ property.
     */
    uint16_t GetRoutineId()
    {
        return routine_id_;
    }

    /**
     * \brief is the routine sub function supported for this routine identifier?
     */
    virtual bool IsSubFunctionSupported(const RoutineServiceSubFunction sub_function) = 0;

protected:
    /**
     * \brief Id of the routine that this handler is responsible for.
     */
    uint16_t routine_id_;
};

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif /* LIB_LIBDMCOMMON_INCLUDE_DCM_SERVICE_PROCESSORS_ROUTINE_HANDLER_H_ */
