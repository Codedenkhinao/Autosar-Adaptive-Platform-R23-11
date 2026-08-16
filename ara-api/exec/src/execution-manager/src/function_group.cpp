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

#include "ara/exec/internal/function_group.h"
#include "ara/exec/internal/logger.h"

#include "ara/core/string.h"

#include <algorithm>

namespace ara
{
namespace exec
{
namespace internal
{

namespace config
{
extern const char kStateOff[];
}  // namespace config

namespace
{
ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger = ara::log::CreateLogger("FG", "FunctionGroup", ara::exec::internal::kLogLevel);
    return logger;
}
}  // namespace

const config::State FunctionGroup::kOffState("Off");
const config::State FunctionGroup::kUndefinedState("Undefined");

/// @uptrace{SWS_EM_01110, b453e4bd213079682f3abdd5f3235d0d9ca0a7e1}
FunctionGroup::FunctionGroup(const ara::core::String& name, const ara::core::Vector<config::State>& states)
    : name_(name)
    , allStates_(states)
    , currentState_(kOffState)
{ }

const ara::core::String& FunctionGroup::GetName() const
{
    return name_;
}

const ara::core::String& FunctionGroup::GetCurrentStateName() const
{
    return currentState_.GetName();
}

const ara::core::Vector<config::State>& FunctionGroup::GetAllStates() const
{
    return allStates_;
}

void FunctionGroup::SetCurrentState(const ara::core::String& stateName)
{
    ara::core::Optional<config::State> newState = FindState(stateName);

    if (!newState.has_value()) {
        GetLogger().LogError() << "Function group" << name_ << "does not have state" << stateName;
        return;
    }

    currentState_ = *newState;

    // reset warning flag.
    wasWarningIssuedBefore_ = false;

    if (executionError_) {
        // A configured state is never an undefined state
        executionError_.reset();
    }
}

void FunctionGroup::UpdateState()
{
    if (IsCurrentStateOffOrUndefined()) {
        // the state can be changed only by calling SetCurrentState()
        return;
    }

    // check if there are any failed processes
    ara::core::Optional<const std::shared_ptr<Process>> failedProcess = FindFailedProcess();

    if (failedProcess) {
        ///< @uptrace{SWS_EM_01309, f1bb666bf94ab6086a1239174bbecab3caa74d52}
        GetLogger().LogError() << "Function Group" << name_ + "." + GetCurrentStateName()
                               << "is failed because of process" << (*failedProcess)->GetName();
        executionError_ = (*failedProcess)->GetExecutionError();
        currentState_ = kUndefinedState;
    }
}

bool FunctionGroup::IsTransitionFinished() const
{
    if (IsCurrentStateOffOrUndefined()) {
        return true;
    }

    const ara::core::String& currentState = GetCurrentStateName();

    const auto it = processes_.find(currentState);
    if (it == processes_.cend()) {
        GetLogger().LogWarn() << "Empty Function Group State" << name_ + "." + currentState;
        return true;
    }

    bool isTransitionFinished = true;

    for (const auto& process : it->second) {
        const ProcessState processState = process->GetState();

        if (!(processState == ProcessState::kRunning || processState == ProcessState::kTerminated
                || processState == ProcessState::kTerminating)) {

            isTransitionFinished = false;
            break;
        }
    }

    return isTransitionFinished;
}

bool FunctionGroup::IsCurrentStateFailed() const
{
    return (kUndefinedState.GetName() == currentState_.GetName());
}

ara::core::Vector<std::shared_ptr<Process>> FunctionGroup::GetProcesses(const ara::core::String& stateName) const
{
    ara::core::Vector<std::shared_ptr<Process>> result;

    if (!HasState(stateName)) {
        GetLogger().LogError() << "Function Group" << name_ << "does not have state" << stateName;
        return result;
    }

    const auto it = processes_.find(stateName);
    if (it != processes_.cend()) {

        result.reserve(it->second.size());
        result.insert(result.end(), it->second.cbegin(), it->second.cend());
    }

    return result;
}

void FunctionGroup::AddProcess(const ara::core::String& stateName, std::shared_ptr<Process> process)
{
    if (!HasState(stateName)) {
        GetLogger().LogError() << "Function Group" << name_ << "does not have state" << stateName;
        return;
    }

    auto& processesInState = processes_[stateName];

    if (processesInState.count(process) != 0) {
        GetLogger().LogWarn() << "Process" << process->GetName() << "is already added to FunctionGroupState"
                              << name_ + "." + stateName;
        return;
    }

    processesInState.insert(process);
}

bool FunctionGroup::IsProcessRequiredNow(std::shared_ptr<Process> const process) const
{
    if (IsCurrentStateOffOrUndefined()) {
        return false;
    }

    const ara::core::String& currentState = GetCurrentStateName();

    const auto processIt = processes_.find(currentState);
    if (processIt == processes_.cend()) {
        GetLogger().LogWarn() << "Empty Function Group State" << name_ + "." + currentState;
        return false;
    }

    const std::set<std::shared_ptr<Process>>& requiredProcesses = processIt->second;

    return requiredProcesses.count(process) != 0;
}

ara::core::Optional<ara::exec::ExecutionError> FunctionGroup::GetExecutionError() const
{
    return executionError_;
}

void FunctionGroup::SetUndefinedFunctionGroupState(const ara::exec::ExecutionError& error)
{
    unhandledStateFail_ = true;
    currentState_ = kUndefinedState;
    executionError_ = error;
}

void FunctionGroup::RemoveProcessFromGroup(const ara::core::String& processName)
{
    for (auto& stateMapInstance : processes_) {
        std::set<std::shared_ptr<Process>>& setOfProcessesPerState = stateMapInstance.second;
        auto it = std::find_if(setOfProcessesPerState.begin(),
            setOfProcessesPerState.end(),
            [processName](std::shared_ptr<Process> process) { return processName == process->GetName(); });
        if (it != setOfProcessesPerState.end()) {
            GetLogger().LogInfo() << "Process" << processName << "deleted from FunctionGroup" << name_
                                  << "and its state" << stateMapInstance.first;
            setOfProcessesPerState.erase(it);
        }
    }
}

bool FunctionGroup::IsProcessPartOfGroup(const ara::core::String& processName)
{
    for (const auto& stateMapElement : processes_) {
        auto& processesInState = stateMapElement.second;
        auto it = std::find_if(processesInState.begin(),
            processesInState.end(),
            [&processName](std::shared_ptr<Process> process) { return process->GetName() == processName; });
        if (it != processesInState.end()) {
            return true;
        }
    }
    return false;
}

bool FunctionGroup::HasUnhandledStateFailedEvent()
{
    if (unhandledStateFail_) {
        unhandledStateFail_ = false;
        return true;
    }

    return false;
}

ara::core::Optional<config::State> FunctionGroup::FindState(const ara::core::String& stateName) const
{
    auto isSameName = [stateName](const config::State& state) { return stateName == state.GetName(); };
    auto stateIt = std::find_if(allStates_.cbegin(), allStates_.cend(), isSameName);

    return stateIt != allStates_.cend() ? (*stateIt) : ara::core::Optional<config::State>{};
}

bool FunctionGroup::HasState(const ara::core::String& stateName) const
{
    return stateName == kOffState.GetName() || FindState(stateName).has_value();
}

ara::core::Optional<const std::shared_ptr<Process>> FunctionGroup::FindFailedProcess()
{
    const ara::core::String& currentState = GetCurrentStateName();

    const auto it = processes_.find(currentState);
    if ((it == processes_.cend())) {
        if (!wasWarningIssuedBefore_) {
            GetLogger().LogWarn() << "Empty Function Group State" << name_ + "." + currentState;
            wasWarningIssuedBefore_ = true;
        }

        return {};
    }

    for (const auto& item : it->second) {
        const std::shared_ptr<Process> process = item;

        const ProcessState processState = process->GetState();
        const TerminationCause terminationCause = process->GetTerminationCause();

        if ((processState == ProcessState::kTerminated) && (terminationCause == TerminationCause::kAbnormalExit)) {
            return process;
        }
    }

    return {};
}

bool FunctionGroup::IsCurrentStateOffOrUndefined() const
{
    const ara::core::String& currentStateName = currentState_.GetName();
    return ((kOffState.GetName() == currentStateName) || (kUndefinedState.GetName() == currentStateName));
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
