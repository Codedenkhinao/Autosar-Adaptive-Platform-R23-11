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

#include "state_request_processor.h"
#include "constants.h"
#include "ara/log/logger.h"

namespace apd
{
namespace sm
{

namespace
{

ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger = ara::log::CreateLogger("SRP", "State Request Processor");
    return logger;
}

bool IsRestartOrShutdownRequest(std::shared_ptr<StateRequest> stateRequest)
{
    return stateRequest->functionGroup == kMachineFG
        && (stateRequest->newState == kShutdown || stateRequest->newState == kRestart);
}

void FinishStateRequest(std::shared_ptr<StateRequest> request, StateRequestStatus status)
{
    request->status = status;
    request->finished = true;
}

}  // namespace

StateRequestProcessor::StateRequestProcessor(EmFacade& emFacade,
    std::shared_ptr<StateRequestBuffer> stateRequestBuffer,
    std::shared_ptr<UpdateHandler> updateHandler,
    ara::core::Vector<internal::GroupsAndStates>& listOfGroupsAndStates)
    : emFacade_(emFacade)
    , shutdownStrategy_(std::make_unique<APDShutdownStrategy>())
    , stateRequestBuffer_(stateRequestBuffer)
    , updateHandler_(updateHandler)
    , listOfGroupsAndStates_(listOfGroupsAndStates)
    , requestResultStrategy_(std::make_unique<APDRequestResultStrategy>())
    , requestStrategy_(std::make_unique<APDRequestStrategy>())
    , processStateRequests_(true)
{ }

void StateRequestProcessor::ProcessStateRequest()
{
    std::lock_guard<std::mutex> guard(processStateRequestsMutex_);

    if (!processStateRequests_) {
        return;
    }

    std::shared_ptr<StateRequest> finishedRequest = emFacade_.GetCompletedStateChange();

    if (finishedRequest != nullptr) {
        /// @uptrace{SWS_SM_00401, 747e93cc4e8ce1db9ed0c050c4a6972b7f261cc7}
        requestResultStrategy_->Evaluate(finishedRequest, stateRequestBuffer_);
        Log().LogInfo() << "Finished request for" << finishedRequest->functionGroup << "to change to"
                        << finishedRequest->newState << "state.";
    }

    std::shared_ptr<StateRequest> request = stateRequestBuffer_->Extract();

    if (request == nullptr) {
        return;
    }

    /// @uptrace{SWS_SM_00006, 0a8f3e3deee52a240c53951828ab04d18a7aadfa}
    if (IsRequestDeclined(request)) {
        Log().LogError() << "Requested state transition of FunctionGroup" << request->functionGroup << "is omitted.";
        FinishStateRequest(request, StateRequestStatus::kDeclined);
        return;
    }

    if (IsRestartOrShutdownRequest(request)) {
        shutdownStrategy_->Shutdown(request, emFacade_);
        return;
    }

    emFacade_.StartStateChange(request);
}

void StateRequestProcessor::StopProcessingStateRequests() noexcept
{
    Log().LogInfo() << "Stopping state request processing.";

    std::lock_guard<std::mutex> guard(processStateRequestsMutex_);
    processStateRequests_ = false;
}

void StateRequestProcessor::RestartProcessingStateRequests() noexcept
{
    Log().LogInfo() << "Restarting state request processing.";

    std::lock_guard<std::mutex> guard(processStateRequestsMutex_);
    processStateRequests_ = true;
}

bool StateRequestProcessor::IsRequestDeclined(std::shared_ptr<StateRequest> stateRequest) noexcept
{
    bool isDeclined = requestStrategy_->Evaluate(stateRequest, listOfGroupsAndStates_);
    if (isDeclined) {
        return true;
    }

    if (updateHandler_ != nullptr && !updateHandler_->IsStateTransitionAllowed(stateRequest)) {
        Log().LogInfo() << "Request declined because of ongoing update.";
        return true;
    }

    return false;
}

}  // namespace sm
}  // namespace apd
