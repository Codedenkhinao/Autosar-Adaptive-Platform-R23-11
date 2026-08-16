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

#ifndef PLUGINS_DUMMYMIDDLEWARE_EXAMPLEAPPLICATION_CALCULATOR_H_
#define PLUGINS_DUMMYMIDDLEWARE_EXAMPLEAPPLICATION_CALCULATOR_H_

#include <functional>

#include "ara/diag/uds_transport/protocol_types.h"
#include "example_application/calculator_did_handler.h"
#include "example_application/calculator_routine_handler.h"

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

enum ExampleDids : uint16_t
{
    kDid1 = 0x0001,
    kDid2,
    kDid3
};

enum ExampleMiddlewareInstances : uint8_t
{
    kInstanceId = 1,
    kInstanceId2,
    kInstanceId3,
    kRoutine1InstanceId,
    kRoutine2InstanceId,
    kInput1InstanceId = 10,
    kInput2InstanceId = 20,
    kOutputInstanceId = 30
};

enum ExampleRoutineIds : uint16_t
{
    kRoutineId1 = 0x0200,
    kRoutineId2
};

/**
 * \brief An example application class.
 *
 * The objects instance methods are provided via DidHandler and RoutineHandler implementations to
 * the DiagnosticCommunicationManager.
 */
class Calculator
{
public:
    /**
     * \brief Datatype for the IO data identifier
     */
    typedef int32_t Calculator_IO_Datatype;

    Calculator();
    virtual ~Calculator();

    /**
     * \brief Executes addition of input_1_ and input_2_.
     *
     * \param request Not used.
     */
    dcm::service::RoutineHandler::RoutineResult Add(const uds_transport::ByteVector& request);

    /**
     * \brief Executes addition of input_1_ and input_2_ and the argument of request.
     *
     * \param request ByteVector with argument to add.
     */
    dcm::service::RoutineHandler::RoutineResult AddArg(const uds_transport::ByteVector& request);

    /**
     * \brief Checks the request validity for Add.
     *
     * \param request The request.
     */
    dcm::service::RoutineHandler::RoutineResult ChkAddStartRequest(const uds_transport::ByteVector& request);

    /**
     * \brief Checks the requestdata validity for AddArg.
     *
     * \param requestdata The request.
     */
    dcm::service::RoutineHandler::RoutineResult ChkAddArgStartRequest(const uds_transport::ByteVector& requestdata);

    /**
     * \brief Returns input_1_.
     */
    Calculator_IO_Datatype GetInput1()
    {
        return input_1_;
    }

    /**
     * \brief Returns input_2_.
     */
    Calculator_IO_Datatype GetInput2()
    {
        return input_2_;
    }

    /**
     * \brief Returns output.
     */
    Calculator_IO_Datatype GetOutput()
    {
        return output_;
    }

    /**
     * \brief Set input_1 value.
     *
     * \param input The input value.
     */
    void SetInput1(Calculator_IO_Datatype input)
    {
        input_1_ = input;
    }

    /**
     * \brief Set input_2 value.
     *
     * \param input The input value.
     */
    void SetInput2(Calculator_IO_Datatype input)
    {
        input_2_ = input;
    }

    /**
     * \brief Set output value.
     *
     * \param output The output value.
     */
    void SetOutput(Calculator_IO_Datatype output)
    {
        output_ = output;
    }

private:
    Calculator_IO_Datatype input_1_;
    Calculator_IO_Datatype input_2_;
    Calculator_IO_Datatype output_;
};

} /* namespace example_application */
} /* namespace dummy_middleware */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */

#endif /* PLUGINS_DUMMYMIDDLEWARE_EXAMPLEAPPLICATION_CALCULATOR_H_ */
