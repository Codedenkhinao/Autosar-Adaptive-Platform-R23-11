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

/// @brief Implementation of the RoutineService skeleton, which provides diagnostic services used by the diagnostic
/// manager.
///
/// This implementation specifically handles queries for the current machine state
/// and requests to change the machine state.
///
/// @note Project: Adaptive Platform Test Applications
/// @ingroup MachineStateManager

#include "service_interfaces/diagnostic_routines.h"
#include "service_interfaces/conversion_utils.h"
#include "error_domain_diagnosticerrors.h"
#include "constants.h"
#include <cstdint>
#include <functional>

namespace apd
{
namespace sm
{

namespace
{
ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger{ara::log::CreateLogger("SMDR", "SM_APPL Diag Routine")};
    return logger;
}
}  // namespace

DiagnosticRoutineService::DiagnosticRoutineService(const ara::com::InstanceIdentifier& instanceId,
    std::shared_ptr<StateRequestBuffer> stateRequestBuffer)
    : Skeleton(instanceId)
    , stateRequestBuffer_(stateRequestBuffer)
    , currentMachineFGState_(kStartup)
{ }

DiagnosticRoutineService::~DiagnosticRoutineService()
{ }

auto DiagnosticRoutineService::Start(const ByteArray& request) -> decltype(Skeleton::Start(request))
{
    decltype(Skeleton::Start(request))::PromiseType promise;
    RoutineService::StartOutput response;
    promise.set_value(response);

    if (request.size() <= 0) {
        Log().LogError() << "Request empty. Please specify MachineFG state in UDS message.";
        promise.SetError(ara::diag::DiagnosticErrorsErrc::kIncorrectMessageLengthOrInvalidFormat);
        return promise.get_future();
    }

    ara::core::Vector<ara::core::String> splittedRequest = util::SplitStateTransitionByteArray(request);
    if (splittedRequest.size() == 0) {
        ara::core::String requestedMachineState(request.begin(), request.end());
        Log().LogInfo() << "Received request to change MachineFG state to" << requestedMachineState;

        std::shared_ptr<StateRequest> machineRequest
            = std::make_shared<StateRequest>(kMachineFG, requestedMachineState);
        machineRequest->maxNumberOfAttempts = kDefaultRetryAttempts;
        stateRequestBuffer_->Insert(machineRequest);
        return promise.get_future();
    }

    if (splittedRequest.size() != kExpectedLength) {
        Log().LogError() << "Invalid parameter for state transition.";
        promise.SetError(ara::diag::DiagnosticErrorsErrc::kIncorrectMessageLengthOrInvalidFormat);
        return promise.get_future();
    }

    Log().LogInfo() << "Received request to change" << splittedRequest[kFgNameIndex] << "state to"
                    << splittedRequest[kFgStateIndex];

    std::shared_ptr<StateRequest> stateRequest
        = std::make_shared<StateRequest>(splittedRequest[kFgNameIndex], splittedRequest[kFgStateIndex]);
    stateRequest->maxNumberOfAttempts = kDefaultRetryAttempts;
    stateRequestBuffer_->Insert(stateRequest);

    return promise.get_future();
}

auto DiagnosticRoutineService::RequestResults(const ByteArray& request) -> decltype(Skeleton::RequestResults(request))
{
    static_cast<void>(request);  // unused
    decltype(Skeleton::RequestResults(request))::PromiseType promise;

    RoutineService::RequestResultsOutput requestResultsOutput;
    requestResultsOutput.resp_DiagnosticDataElementName
        = ByteArray(currentMachineFGState_.begin(), currentMachineFGState_.end());
    promise.set_value(requestResultsOutput);

    return promise.get_future();
}

auto DiagnosticRoutineService::Stop(const ByteArray& request) -> decltype(Skeleton::Stop(request))
{
    static_cast<void>(request);  // unused
    decltype(Skeleton::Stop(request))::PromiseType promise;

    promise.SetError(ara::diag::DiagnosticErrorsErrc::kSubfunctionNotSupported);

    return promise.get_future();
}

void DiagnosticRoutineService::SetCurrentMachineFGState(const ara::core::String& state)
{
    currentMachineFGState_ = state;
}

}  // namespace sm
}  // namespace apd
