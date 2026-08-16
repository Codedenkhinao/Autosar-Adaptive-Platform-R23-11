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

#include "example_application/calculator.h"

#include <arpa/inet.h>

#include <algorithm>
#include <functional>
#include <iostream>
#include <memory>

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "common/multi_byte_type.h"
#include "dcm/service/processors/did_handler.h"
#include "dcm/service/processors/routine_handler.h"
#include "middleware/middleware_stub.h"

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

Calculator::Calculator()
    : input_1_(0)
    , input_2_(0)
    , output_(0)
{
    plugins::dummy_middleware::middleware::MiddlewareStub::Ptr middleware{
        plugins::dummy_middleware::middleware::MiddlewareStub::GetRuntime()};
    // Offer services with "known" InstanceIds
    middleware->OfferService(
        std::make_shared<CalculatorDidHandler<Calculator_IO_Datatype>>(kDid1, input_1_), kInput1InstanceId);
    middleware->OfferService(
        std::make_shared<CalculatorDidHandler<Calculator_IO_Datatype>>(kDid2, input_2_), kInput2InstanceId);
    middleware->OfferService(
        std::make_shared<CalculatorDidHandler<Calculator_IO_Datatype>>(kDid3, output_), kOutputInstanceId);
    middleware->OfferService(std::make_shared<CalculatorRoutineHandler>(
                                 kRoutineId1,
                                 [this](const ByteVector& request) { Add(request); },
                                 CalculatorRoutineHandler::routineFct(),
                                 CalculatorRoutineHandler::routineFct(),
                                 [this](const ByteVector& request) { ChkAddStartRequest(request); },
                                 CalculatorRoutineHandler::routineFct()),
        kRoutine1InstanceId);
    middleware->OfferService(std::make_shared<CalculatorRoutineHandler>(
                                 kRoutineId2,
                                 [this](const ByteVector& request) { AddArg(request); },
                                 CalculatorRoutineHandler::routineFct(),
                                 CalculatorRoutineHandler::routineFct(),
                                 [this](const ByteVector& request) { ChkAddArgStartRequest(request); },
                                 CalculatorRoutineHandler::routineFct()),
        kRoutine2InstanceId);
}

Calculator::~Calculator()
{
    plugins::dummy_middleware::middleware::MiddlewareStub::Ptr middleware{
        plugins::dummy_middleware::middleware::MiddlewareStub::GetRuntime()};
    middleware->StopOfferService(kInput1InstanceId);
    middleware->StopOfferService(kInput2InstanceId);
    middleware->StopOfferService(kOutputInstanceId);
    middleware->StopOfferService(kRoutine1InstanceId);
    middleware->StopOfferService(kRoutine2InstanceId);
}

dcm::service::RoutineHandler::RoutineResult Calculator::Add(const ByteVector& request)
{
    ByteVector b;
    b.resize(sizeof(Calculator_IO_Datatype), 0);
    dcm::service::RoutineHandler::RoutineResult res = AddArg(b);
    res.status_record.clear();
    return res;
}

dcm::service::RoutineHandler::RoutineResult Calculator::AddArg(const ByteVector& request)
{
    dcm::service::RoutineHandler::RoutineResult result = {dcm::service::kERoutineNoError};
    Calculator_IO_Datatype arg = 0, output;
    for (size_t index(0); index < std::min(request.size(), sizeof(Calculator_IO_Datatype)); ++index) {
        SetByte(arg, request[index], sizeof(Calculator_IO_Datatype) - 1 - index);
    }

    output_ = input_1_ + input_2_ + arg;

    result.status_record.reserve(sizeof(Calculator_IO_Datatype));
    for (size_t index(0); index < sizeof(Calculator_IO_Datatype); ++index) {
        result.status_record.push_back(GetByte(output, sizeof(Calculator_IO_Datatype) - 1 - index));
    }

    return result;
}

dcm::service::RoutineHandler::RoutineResult Calculator::ChkAddArgStartRequest(const ByteVector& request)
{
    dcm::service::RoutineHandler::RoutineResult result = {dcm::service::kERoutineUndefined};

    if (request.size() == sizeof(Calculator_IO_Datatype)) {
        result.error_code = dcm::service::kERoutineNoError;
    }

    return result;
}

dcm::service::RoutineHandler::RoutineResult Calculator::ChkAddStartRequest(const ByteVector& request)
{
    dcm::service::RoutineHandler::RoutineResult result = {dcm::service::kERoutineUndefined};

    if (request.size() == 0) {
        result.error_code = dcm::service::kERoutineNoError;
    }

    return result;
}

} /* namespace example_application */
} /* namespace dummy_middleware */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */
