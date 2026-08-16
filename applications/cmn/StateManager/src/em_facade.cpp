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

#include "em_facade.h"
#include "constants.h"
#include "ara/exec/function_group_state.h"
#include "state_request_buffer.h"
#include <mutex>

namespace apd
{
namespace sm
{

ara::core::Map<ara::core::String, ara::core::String> EmFacade::currentStates_;
std::mutex EmFacade::currentStatesMutex_;

EmFacade::EmFacade()
    : stateClient_([](const ara::exec::ExecutionErrorEvent&) {})
    , triggerOut_(nullptr)
{ }

EmFacade::EmFacade(ErrorHandler& errorHandler)
    : stateClient_([&errorHandler](const ara::exec::ExecutionErrorEvent& event) {
        ara::core::String functionGroupName;
        {
            std::lock_guard<std::mutex> guard(currentStatesMutex_);
            for (auto& entry : currentStates_) {
                if (entry.first == event.functionGroup) {
                    functionGroupName = entry.first;
                    entry.second = kUndefined;
                    break;
                }
            }
        }
        errorHandler.HandleUndefinedFunctionGroupState(functionGroupName);
    })
    , triggerOut_(nullptr)
{ }

ara::core::Result<void> EmFacade::WaitForStartup() const
{
    ara::core::Result<void> initialTransitionResult = stateClient_.GetInitialMachineStateTransitionResult().GetResult();

    if (initialTransitionResult) {
        std::lock_guard<std::mutex> guard(currentStatesMutex_);
        currentStates_[kMachineFG] = kStartup;
    }

    return initialTransitionResult;
}

ara::core::Result<void> EmFacade::ChangeState(std::shared_ptr<StateRequest> stateRequest)
{
    AddOngoingStateTransition(stateRequest);

    ara::exec::FunctionGroupState state(stateRequest->functionGroup, stateRequest->newState);

    ara::core::Future<void> setFuture = stateClient_.SetState(state);
    setFuture.wait();
    ara::core::Result<void> setStateResult = setFuture.GetResult();

    if (setStateResult) {
        if (routineService_ != nullptr && stateRequest->functionGroup == kMachineFG) {
            routineService_->SetCurrentMachineFGState(stateRequest->newState);
        }

        if (triggerOut_ != nullptr) {
            const ara::core::String stateChangeMessage
                = ara::core::String(stateRequest->functionGroup) + "." + ara::core::String(stateRequest->newState);
            triggerOut_->Notifier.Update(stateChangeMessage);
        }

        if (triggerInOut_ != nullptr && stateRequest->requestedByTriggerInOut) {
            const ara::core::String stateChangeMessage
                = ara::core::String(stateRequest->functionGroup) + "." + ara::core::String(stateRequest->newState);
            triggerInOut_->Notifier.Update(stateChangeMessage);
        }

        std::lock_guard<std::mutex> guard(currentStatesMutex_);
        currentStates_[ara::core::String(stateRequest->functionGroup)] = stateRequest->newState;
    }

    RemoveCurrentStateTransition(stateRequest);

    return setStateResult;
}

void EmFacade::StartStateChange(std::shared_ptr<StateRequest> stateRequest)
{
    AddOngoingStateTransition(stateRequest);

    ara::exec::FunctionGroupState state(stateRequest->functionGroup, stateRequest->newState);
    std::pair<std::shared_ptr<StateRequest>, ara::core::Future<void>> futurePair
        = std::pair<std::shared_ptr<StateRequest>, ara::core::Future<void>>(stateRequest, stateClient_.SetState(state));
    setFutures_.emplace_back(std::move(futurePair));
}

std::shared_ptr<StateRequest> EmFacade::GetCompletedStateChange()
{
    auto it = setFutures_.begin();
    while (it != setFutures_.end()) {
        if (it->second.wait_for(std::chrono::seconds(0)) == ara::core::future_status::ready) {
            ara::core::Result<void> setStateResult = it->second.GetResult();

            if (setStateResult) {
                it->first->status = StateRequestStatus::kPerformed;
                if (routineService_ != nullptr && it->first->functionGroup == kMachineFG) {
                    routineService_->SetCurrentMachineFGState(it->first->newState);
                }

                if (triggerOut_ != nullptr) {
                    const ara::core::String stateChangeMessage
                        = ara::core::String(it->first->functionGroup) + "." + ara::core::String(it->first->newState);
                    triggerOut_->Notifier.Update(stateChangeMessage);
                }

                if (triggerInOut_ != nullptr && it->first->requestedByTriggerInOut) {
                    const ara::core::String stateChangeMessage
                        = ara::core::String(it->first->functionGroup) + "." + ara::core::String(it->first->newState);
                    triggerInOut_->Notifier.Update(stateChangeMessage);
                }

                std::lock_guard<std::mutex> guard(currentStatesMutex_);
                currentStates_[ara::core::String(it->first->functionGroup)] = it->first->newState;
            } else {
                it->first->status = StateRequestStatus::kFailed;
            }

            std::shared_ptr<StateRequest> finishedStateRequest = it->first;

            RemoveCurrentStateTransition(it->first);
            setFutures_.erase(it);

            return finishedStateRequest;
        }
        it++;
    }

    return nullptr;
}

ara::core::String EmFacade::GetState(ara::core::StringView functionGroup)
{
    if (functionGroup.empty()) {
        return "";
    }

    // ara::core::Result<ara::exec::ExecutionErrorEvent> executionErrorResult
    //     = stateClient_.GetExecutionError(ara::exec::FunctionGroupState(functionGroup, kUndefined));
    // if (executionErrorResult) {
    //     return kUndefined;
    // }

    // check if a state of the FG has been set with SetState
    std::lock_guard<std::mutex> guard(currentStatesMutex_);
    const auto& currentStateIt = currentStates_.find(ara::core::String(functionGroup));
    if (currentStateIt != currentStates_.cend()) {
        return currentStateIt->second;
    }

    currentStates_[ara::core::String(functionGroup)] = kDefaultInitialState;
    return kDefaultInitialState;
}

void EmFacade::EnableTriggerOutService(std::shared_ptr<TriggerOutService> triggerOut)
{
    triggerOut_ = triggerOut;
}

void EmFacade::EnableDiagnosticRoutineService(std::shared_ptr<DiagnosticRoutineService> routineService)
{
    routineService_ = routineService;
}

ara::core::Vector<std::shared_ptr<StateRequest>> EmFacade::GetOngoingStateTransitions() noexcept
{
    std::lock_guard<std::mutex> guard(ongoingStateTransitionMutex_);

    return ongoingStateTransitions_;
}

void EmFacade::AddOngoingStateTransition(std::shared_ptr<StateRequest> transition) noexcept
{
    std::lock_guard<std::mutex> guard(ongoingStateTransitionMutex_);

    ongoingStateTransitions_.emplace_back(transition);
}

void EmFacade::RemoveCurrentStateTransition(std::shared_ptr<StateRequest> transition)
{
    std::lock_guard<std::mutex> guard(ongoingStateTransitionMutex_);

    auto it = std::find(ongoingStateTransitions_.begin(), ongoingStateTransitions_.end(), transition);
    if (it != ongoingStateTransitions_.end()) {
        ongoingStateTransitions_.erase(it);
    }
}

ara::core::Vector<ara::core::StringView> EmFacade::GetAllActiveFunctionGroups()
{
    ara::core::Vector<ara::core::StringView> activeFunctionGroups;
    for (auto const& functionGroup : currentStates_) {
        if (functionGroup.second != kOff) {
            activeFunctionGroups.emplace_back(functionGroup.first);
        }
    }

    return activeFunctionGroups;
}

}  // namespace sm
}  // namespace apd
