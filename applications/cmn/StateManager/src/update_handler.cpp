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

#include "update_handler.h"
#include "constants.h"

#include <thread>

namespace apd
{
namespace sm
{

namespace
{

bool ContainsMachineFG(const ara::core::Vector<ara::core::StringView>& functionGroupList)
{
    auto it = std::find_if(functionGroupList.begin(), functionGroupList.end(), [](ara::core::StringView functionGroup) {
        return functionGroup == kMachineFG;
    });

    return it != functionGroupList.end();
}

ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger = ara::log::CreateLogger("SMUM", "StateManagement Update Handler");
    return logger;
}

}  // namespace

UpdateHandler::UpdateHandler(std::shared_ptr<StateRequestBuffer> stateRequestBuffer, EmFacade& emFacade)
    : stateRequestProcessor_(nullptr)
    , emFacade_(emFacade)
    , updateDecisionStrategy_(std::make_unique<APDUpdateDecisionStrategy>())
    , isUpdating_(false)
    , stateRequestBuffer_(stateRequestBuffer)
{ }

bool UpdateHandler::StartUpdate()
{
    if (stateRequestProcessor_ == nullptr) {
        Log().LogError() << "State Manager not sufficiently initialized to start an update.";
        return false;
    }

    stateRequestProcessor_->StopProcessingStateRequests();
    std::lock_guard<std::mutex> guard(isUpdatingMutex_);

    if (!IsInUpdatableState()) {
        Log().LogInfo() << "Not in required state for update.";
        stateRequestProcessor_->RestartProcessingStateRequests();
        return false;
    }

    isUpdating_ = true;
    updateStep_ = UpdateStep::Starting;

    Log().LogInfo() << "Started update session.";

    stateRequestProcessor_->RestartProcessingStateRequests();
    return true;
}

void UpdateHandler::StopUpdate()
{
    std::lock_guard<std::mutex> guard(isUpdatingMutex_);

    updatingFunctionGroups_.clear();
    updatingFunctionGroups_.emplace_back("UpdatableApplicationFG");
    SendSetStateRequests(kRunning);

    isUpdating_ = false;
}

bool UpdateHandler::IsStateTransitionAllowed(std::shared_ptr<StateRequest> stateRequest)
{
    std::lock_guard<std::mutex> guard(isUpdatingMutex_);

    if (!isUpdating_) {
        return true;
    }

    if (stateRequest->functionGroup == kMachineFG) {
        return false;
    }

    auto it = std::find_if(updatingFunctionGroups_.begin(),
        updatingFunctionGroups_.end(),
        [&stateRequest](ara::core::StringView functionGroup) { return stateRequest->functionGroup == functionGroup; });
    if (it != std::end(updatingFunctionGroups_)) {
        if (updateStep_ == UpdateStep::Preparing && stateRequest->newState != kOff) {
            return false;
        }
        if (updateStep_ == UpdateStep::Verifying && stateRequest->newState != kVerify) {
            return false;
        }
    }

    return true;
}

bool UpdateHandler::IsUpdating() const
{
    std::lock_guard<std::mutex> guard(isUpdatingMutex_);
    return isUpdating_;
}

bool UpdateHandler::IsInUpdatableState() const
{
    return updateDecisionStrategy_->IsInUpdatableState(emFacade_);
}

bool UpdateHandler::PrepareUpdate(const ara::core::Vector<ara::core::StringView>& functionGroupList)
{
    if (ContainsMachineFG(functionGroupList)) {
        Log().LogError() << "Updating MachineFG not supported.";
        return false;
    }

    updatingFunctionGroups_ = functionGroupList;
    updateStep_ = UpdateStep::Preparing;

    Log().LogInfo() << "Sending state requests.";
    SendSetStateRequests(kOff);
    return WaitUntilReachedStates(kOff, kTimeOut);
}

bool UpdateHandler::VerifyUpdate(const ara::core::Vector<ara::core::StringView>& functionGroupList)
{
    if (ContainsMachineFG(functionGroupList)) {
        Log().LogError() << "Verifying MachineFG not supported.";
        return false;
    }

    updatingFunctionGroups_ = functionGroupList;
    updateStep_ = UpdateStep::Verifying;

    SendSetStateRequests(kVerify);
    return WaitUntilReachedStates(kVerify, kTimeOut);
}

bool UpdateHandler::PrepareRollback(const ara::core::Vector<ara::core::StringView>& functionGroupList)
{
    if (ContainsMachineFG(functionGroupList)) {
        Log().LogError() << "Rollback of MachineFG not supported.";
        return false;
    }

    updatingFunctionGroups_ = functionGroupList;

    updateStep_ = UpdateStep::Rollback;

    Log().LogInfo() << "Sending state requests.";
    SendSetStateRequests(kOff);
    return WaitUntilReachedStates(kOff, kTimeOut);
}

void UpdateHandler::ResetMachine()
{
    Log().LogInfo() << "Sending request to set MachineFG to Restart state.";

    std::shared_ptr<StateRequest> resetRequest = std::make_shared<StateRequest>(kMachineFG, kRestart);
    resetRequest->maxNumberOfAttempts = kAdditionalAttempts;
    stateRequestBuffer_->Insert(resetRequest);
}

void UpdateHandler::AddStateRequestProcessor(std::shared_ptr<StateRequestProcessor> stateRequestProcessor)
{
    stateRequestProcessor_ = stateRequestProcessor;
}

void UpdateHandler::SendSetStateRequests(ara::core::StringView targetState)
{

    for (ara::core::StringView functionGroup : updatingFunctionGroups_) {
        ara::core::String currentState = emFacade_.GetState(functionGroup);

        Log().LogInfo() << "Function Group" << functionGroup << "is currently in" << currentState << "state.";

        if (currentState != "" && currentState != targetState) {
            std::shared_ptr<StateRequest> request = std::make_shared<StateRequest>(ara::core::String(functionGroup), ara::core::String(targetState));
            request->maxNumberOfAttempts = kAdditionalAttempts;
            stateRequestBuffer_->Insert(request);
        }
    }
}

bool UpdateHandler::WaitUntilReachedStates(ara::core::StringView targetState, const std::chrono::seconds timeout)
{
    std::chrono::milliseconds aggregatedSleepTime(0);

    do {
        if (AreFunctionGroupsInState(targetState)) {
            return true;
        }

        aggregatedSleepTime += kSleepStep;
        std::this_thread::sleep_for(kSleepStep);
    } while (aggregatedSleepTime + kSleepStep < timeout);

    Log().LogInfo() << "Function Groups are after timeout not in targeted state.";
    return false;
}

bool UpdateHandler::AreFunctionGroupsInState(ara::core::StringView targetState) noexcept
{
    for (ara::core::StringView functionGroup : updatingFunctionGroups_) {
        if (emFacade_.GetState(functionGroup) != targetState) {
            return false;
        }
    }
    Log().LogInfo() << "All FunctionGroups in targeted state.";
    return true;
}

}  // namespace sm
}  // namespace apd
