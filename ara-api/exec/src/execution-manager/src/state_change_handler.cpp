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

#include "ara/exec/internal/state_change_handler.h"
#include "ara/exec/internal/modelled_process.h"
#include "ara/exec/internal/logger.h"

namespace ara
{
namespace exec
{
namespace internal
{

namespace
{

ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("EMSH", "StateChangeHandler", ara::exec::internal::kLogLevel);
    return logger;
}

// map ProcessState enum to printable String.
ara::core::Map<ProcessState, ara::core::String> processStateString{{ProcessState::kIdle, "Idle"},
    {ProcessState::kStarting, "Starting"},
    {ProcessState::kRunning, "Running"},
    {ProcessState::kTerminating, "Terminating"},
    {ProcessState::kTerminated, "Terminated"}};

}  // namespace

StateChangeHandler::StateChangeHandler(FunctionGroupHandler& functionGroupHandler,
    std::set<std::shared_ptr<Process>>& executedProcesses,
    ProcessCommunicator& processCommunicator)
    : executedProcesses_(executedProcesses)
    , functionGroupHandler_(functionGroupHandler)
    , processCommunicator_(processCommunicator)
{ }

ara::core::Optional<StateClientImpl::SetStateResponse> StateChangeHandler::SetState(
    ProcessedSetStateRequest& processedRequest)
{
    StateClientImpl::SetStateResponse result;

    if (!processedRequest.ongoingSetState) {
        const StateClientImpl::StateChange& stateChange = processedRequest.request.change;

        processedRequest.state = stateChange.newStateName;
        processedRequest.stateFailureOccured = false;
        processedRequest.unexpectedTerminationOnEnterOccured = false;
        processedRequest.timeoutOccured = false;
        processedRequest.failureInformation = {};

        GetLogger().LogInfo() << "Activating" << stateChange.functionGroupName + "." + stateChange.newStateName;

        // Specified function group state are changed immediately but real transition is done later.
        // Note: flags FunctionGroup::IsTransitionFinished() and FunctionGroup::IsCurrentStateFailed()
        // represent actual state of a function group.
        bool foundConfigurationError = false;

        ara::core::Map<ara::core::String, FunctionGroup>& functionGroups = functionGroupHandler_.GetFunctionGroups();
        const auto& groupIt = functionGroups.find(stateChange.functionGroupName);
        if (functionGroups.cend() == groupIt) {
            GetLogger().LogError() << "SetState called with an invalid Function Group name"
                                   << stateChange.functionGroupName;
            foundConfigurationError = true;
        } else if (!groupIt->second.HasState(processedRequest.state)) {
            GetLogger().LogError() << "SetState called with an invalid Function Group State name:"
                                   << stateChange.functionGroupName + "." + stateChange.newStateName;
            foundConfigurationError = true;
        }

        if (foundConfigurationError) {
            result.status = StateClientImpl::SetStateResponse::Status::kIgnored;
            GetLogger().LogInfo() << "Cancelling state transition because of a configuration error.";
            return result;
        }

        processedRequest.functionGroup = &(groupIt->second);
        processedRequest.functionGroup->SetCurrentState(processedRequest.state);
        processedRequest.transitionChanges
            = CalculateTransitions(processedRequest.functionGroup, processedRequest.state);

        processedRequest.ongoingSetState = true;
    }

    StateClientImpl::StateChangeStatus changeStatus = StateClientImpl::StateChangeStatus::kSuccess;

    /// @uptrace{SWS_EM_01060, ef3b50c9bb9ddff5ca66ddd7da26a11c59b03402}
    /// @uptrace{SWS_EM_02251, 4cace98c3a1d2d35f860ae00206317c89ef1d688}
    bool terminateComplete = Terminate(processedRequest.transitionChanges.toTerminate_, processedRequest);
    if (!terminateComplete) {
        return {};
    }

    /// @uptrace{SWS_EM_01066, 7fe6ff0f1c82fcc2d5bbe49de79b00786df4eb08}
    bool completed = Execute(processedRequest.transitionChanges.toStart_, processedRequest);
    if (!completed) {
        return {};
    }

    if (processedRequest.failureInformation) {
        const std::shared_ptr<Process> failedProcess = processedRequest.failureInformation->first;
        SetStateFailureCause cause = processedRequest.failureInformation->second;
        switch (cause) {
        case SetStateFailureCause::kEnterTimeout:
            GetLogger().LogError() << "State transition of FunctionGroup" << processedRequest.functionGroup->GetName()
                                   << "to state" << processedRequest.state << "failed due to enter timeout in process"
                                   << failedProcess->GetName();
            changeStatus = StateClientImpl::StateChangeStatus::kFailed;
            processedRequest.stateFailureOccured = true;
            break;

        case SetStateFailureCause::kConfigurationError:
            GetLogger().LogError() << "State transition of FunctionGroup" << processedRequest.functionGroup->GetName()
                                   << "to state" << processedRequest.state
                                   << "failed due to misconfiguration in process" << failedProcess->GetName();
            changeStatus = StateClientImpl::StateChangeStatus::kFailed;
            processedRequest.stateFailureOccured = true;
            break;

        case SetStateFailureCause::kUnexpectedTerminationOnEnter:
            GetLogger().LogError() << "State transition of FunctionGroup" << processedRequest.functionGroup->GetName()
                                   << "to state" << processedRequest.state
                                   << "failed due to unexpected termination of process" << failedProcess->GetName();
            changeStatus = StateClientImpl::StateChangeStatus::kUnexpectedTerminationOnEnter;
            processedRequest.unexpectedTerminationOnEnterOccured = true;
            break;

        default:
            GetLogger().LogError() << "Unknown failure during start of process" << failedProcess->GetName();
            changeStatus = StateClientImpl::StateChangeStatus::kFailed;
            processedRequest.stateFailureOccured = true;
            break;
        }
        processedRequest.functionGroup->SetUndefinedFunctionGroupState(failedProcess->GetExecutionError());
        GetLogger().LogError() << "FunctionGroup" << processedRequest.functionGroup->GetName()
                               << "set to Undefined Function Group state due to process" << failedProcess->GetName();
    }

    if (changeStatus == StateClientImpl::StateChangeStatus::kSuccess) {
        ara::core::String logString(
            "State " + processedRequest.functionGroup->GetName() + "." + processedRequest.state + " ");

        if (!processedRequest.functionGroup->IsTransitionFinished()) {
            changeStatus = StateClientImpl::StateChangeStatus::kTimeout;
            processedRequest.timeoutOccured = true;
            logString += "failed because of timeout";
            GetLogger().LogError() << logString;
        } else {
            processedRequest.functionGroup->UpdateState();

            if (processedRequest.functionGroup->IsCurrentStateFailed()) {
                changeStatus = StateClientImpl::StateChangeStatus::kFailed;
                processedRequest.stateFailureOccured = true;
                logString += "failed because of occured errors.";
                GetLogger().LogError() << logString;
            } else {
                logString += "successfully activated.";
                GetLogger().LogInfo() << logString;
            }
        }
    }

    result.requestResult = changeStatus;
    RemoveTerminatedProcesses();

    /// @uptrace{SWS_EM_01067, b77fba0b292ca01cdefa6edabf1cc5fcc96a7e3d}
    if (!processedRequest.stateFailureOccured && !processedRequest.timeoutOccured
        && !processedRequest.unexpectedTerminationOnEnterOccured) {
        result.status = StateClientImpl::SetStateResponse::Status::kSuccess;
    } else if (processedRequest.stateFailureOccured) {
        result.status = StateClientImpl::SetStateResponse::Status::kFailed;
    } else if (processedRequest.timeoutOccured) {
        result.status = StateClientImpl::SetStateResponse::Status::kTimeout;
    } else if (processedRequest.unexpectedTerminationOnEnterOccured) {
        result.status = StateClientImpl::SetStateResponse::Status::kUnexpectedTerminationOnEnter;
    }

    processedRequest.ongoingSetState = false;
    return result;
}

StateClientImpl::SetStateResponse::Status StateChangeHandler::SetCompleteState(
    ProcessedSetStateRequest& processedRequest)
{
    ara::core::Optional<StateClientImpl::SetStateResponse> responseOptional = {};
    while (!responseOptional.has_value()) {
        responseOptional = SetState(processedRequest);
        processCommunicator_.ProcessExecutionStateReports();
    }

    return responseOptional->status;
}

bool StateChangeHandler::Execute(ara::core::Vector<std::shared_ptr<Process>>& processes,
    ProcessedSetStateRequest& processedRequest)
{
    // set up variables if this is the first Execute Call during a SetState operation.
    if (!processedRequest.ongoingExecute) {
        processedRequest.ongoingExecute = true;

        // Print processes
        for (const auto process : processes) {
            GetLogger().LogInfo() << "Starting Process" << process->GetName();
        }

        processedRequest.startupCheckResults.clear();
        processedRequest.maxNumberOfRetries.clear();
        processedRequest.numberOfAttempts.clear();
        processedRequest.startedAndTerminated.clear();

        for (const auto process : processes) {
            processedRequest.startupCheckResults.insert({process->GetName(), StartupStatus::kReady});
            processedRequest.maxNumberOfRetries.insert({process->GetName(), process->GetNumberOfRestartAttempts()});
            processedRequest.numberOfAttempts.insert({process->GetName(), 0});
            processedRequest.startedAndTerminated.insert({process->GetName(), false});
        }
    }

    bool allProcessesStarted = !(std::any_of(processedRequest.startupCheckResults.cbegin(),
        processedRequest.startupCheckResults.cend(),
        [](const auto& p) { return p.second >= StartupStatus::kReady; }));
    if (allProcessesStarted) {
        processedRequest.ongoingExecute = false;
        return true;
    }

    auto process = processes.begin();
    while (process != processes.end()) {
        const ara::core::String& processName = (*process)->GetName();
        auto& processStatus = processedRequest.startupCheckResults.at(processName);

        switch (processStatus) {
        case StartupStatus::kFailed:
            processedRequest.ongoingExecute = false;
            processedRequest.failureInformation = std::make_pair(*process, SetStateFailureCause::kNotStarted);
            return true;
        case StartupStatus::kRunning:
            break;
        case StartupStatus::kReady: {
            // Check if all required Processes reached their required state
            /// @uptrace{SWS_EM_02245, 0483514ac31495d6c3010e48756c73091682e798}
            Process::DependencyCollectionType dependencies((*process)->GetDependencies());
            while (!dependencies.empty()) {

                const ara::core::String& dependencyName = dependencies.cbegin()->first;
                const ProcessState requiredState = dependencies.cbegin()->second;

                GetLogger().LogDebug() << "Process" << processName << "depends on" << dependencyName << "."
                                       << processStateString[requiredState];

                bool dependencyIsOkButDoesNotExistAnymore
                    = processedRequest.startedAndTerminated.count(dependencyName) > 0
                    && processedRequest.startedAndTerminated.at(dependencyName)
                    && requiredState == ProcessState::kTerminated;
                if (dependencyIsOkButDoesNotExistAnymore) {
                    dependencies.erase(dependencies.cbegin());
                    continue;
                }

                const auto dependencyProcess = std::find_if(executedProcesses_.cbegin(),
                    executedProcesses_.cend(),
                    [dependencyName](const std::shared_ptr<Process> executedProcess) {
                        return executedProcess->GetName() == dependencyName;
                    });

                // If there is no such dependency, check for configuration error and wait for next loop.
                if (executedProcesses_.cend() == dependencyProcess) {
                    // If it doesn't exist in the processes, there is a configuration error.
                    /// @uptrace{SWS_EM_01001, e04db8fba68c4704f1b2811f0672da6bbe74b6cd}
                    if (processedRequest.startupCheckResults.count(dependencyName) == 0) {
                        GetLogger().LogError() << "Execution Dependency error: Process" << processName
                                               << "depends on absent Process" << dependencyName;
                        processedRequest.ongoingExecute = false;
                        processedRequest.failureInformation
                            = std::make_pair(*process, SetStateFailureCause::kConfigurationError);
                        return true;
                    }
                    GetLogger().LogDebug() << "Required process" << dependencyName << "is not started yet,"
                                           << "process" << processName << "depends on it.";
                    break;
                }

                // If the dependency reached the required state, then the dependency is satisfied.
                // The dependency can only be fullfilled by a process in the kRunning StartupStatus.
                /// @uptrace{SWS_EM_02280, 28ab471bbde699e1fda3c1aaedf201309246ac80}
                if ((*dependencyProcess)->GetState() == requiredState
                    && (processedRequest.startupCheckResults.count(dependencyName) == 0
                        || processedRequest.startupCheckResults.at(dependencyName) == StartupStatus::kRunning)) {
                    dependencies.erase(dependencies.cbegin());
                } else {
                    // Wait for the dependency
                    GetLogger().LogDebug() << "Process" << processName << "is deferred because process"
                                           << dependencyName << "with pid" << (*dependencyProcess)->GetPid()
                                           << "has not reached required state" << processStateString[requiredState];
                    break;
                }
            }

            if (!dependencies.empty()) {
                break;
            }

            // All dependencies satisfied
            bool successfulStart = (*process)->Start();
            if (!successfulStart) {
                if (processedRequest.numberOfAttempts.at(processName)
                    < processedRequest.maxNumberOfRetries.at(processName)) {
                    processedRequest.numberOfAttempts.at(processName)++;
                } else {
                    processStatus = StartupStatus::kFailed;
                    processedRequest.ongoingExecute = false;
                    processedRequest.failureInformation = std::make_pair((*process), SetStateFailureCause::kNotStarted);
                    return true;
                }
                GetLogger().LogError() << "Failed to start Process" << processName;
                break;
            }

            executedProcesses_.insert((*process));
            processStatus = StartupStatus::kStarting;

            GetLogger().LogInfo() << "Process" << processName << "was started.";

            break;
        }
        case StartupStatus::kStarting:
            // check whether process has reached state Running
            if ((*process)->GetState() < ProcessState::kRunning) {
                if ((*process)->IsEnterTimeoutOver()) {
                    GetLogger().LogError() << "Enter timeout is detected for Process" << processName;
                    /// @uptrace{SWS_EM_02259, 48d89a971336524c8bac960d73d0b537f7af9fe4}
                    if (processedRequest.maxNumberOfRetries.at(processName)
                        == processedRequest.numberOfAttempts.at(processName)) {
                        GetLogger().LogError() << "Failed to start Process" << processName << "due to enter timeout.";
                    }
                    // Kill the existing process
                    /// @uptrace{SWS_EM_02310, ad139de5ba9d6bcfdea052709e685c5026e0ffac}
                    /// @uptrace{SWS_EM_02312, ea9c6cec971139a114a3307eedfb8946bd361e93}
                    (*process)->Kill();
                    processStatus = StartupStatus::kTerminated;
                    GetLogger().LogInfo() << "Killing Process" << processName << "due to enter timeout.";
                    break;
                }

                GetLogger().LogDebug() << "Waiting for Process" << processName;

            } else if ((*process)->GetState() == ProcessState::kRunning) {
                GetLogger().LogDebug() << "Process" << processName << "had reached ProcessState Running.";
                processStatus = StartupStatus::kRunning;
                continue;
            } else if ((*process)->GetState() == ProcessState::kTerminated) {
                /// @uptrace{SWS_EM_02313, d036c395026641e6bfb1170c3189f1be07761d47}
                if ((*process)->GetTerminationCause() == TerminationCause::kAbnormalExit) {
                    GetLogger().LogError() << "Process" << processName << "terminated unexpectedly during Startup.";
                    processedRequest.ongoingExecute = false;
                    processedRequest.failureInformation
                        = std::make_pair((*process), SetStateFailureCause::kUnexpectedTerminationOnEnter);
                    return true;
                }

                processedRequest.startedAndTerminated.at(processName) = true;
                processStatus = StartupStatus::kRunning;
                continue;
            }
            break;
        case StartupStatus::kTerminated:
            // Restart terminated process
            /// @uptrace{SWS_EM_02260, 629ee87cb25a82cc9b7d6b872bcddbc9431879d3}
            if (processedRequest.maxNumberOfRetries.at(processName)
                > processedRequest.numberOfAttempts.at(processName)) {
                processedRequest.numberOfAttempts.at(processName)++;
                GetLogger().LogWarn() << "Attempt #" << processedRequest.numberOfAttempts.at(processName)
                                      << "as Process" << processName << "has not started in the specified time.";
                processStatus = StartupStatus::kReady;
                break;
            }

            processStatus = StartupStatus::kFailed;
            GetLogger().LogError() << "Process" << processName << "has been terminated because of enter-timeout.";

            processedRequest.ongoingExecute = false;
            processedRequest.failureInformation = std::make_pair((*process), SetStateFailureCause::kEnterTimeout);
            return true;
        default:
            GetLogger().LogError() << "Detected unexpected condition during restarting processes.";
            processedRequest.ongoingExecute = false;
            processedRequest.failureInformation = std::make_pair((*process), SetStateFailureCause::kNotStarted);
        }
        process++;
    }

    return false;
}

bool StateChangeHandler::Terminate(ara::core::Vector<std::shared_ptr<Process>>& processes,
    ProcessedSetStateRequest& processedRequest)
{
    if (!processedRequest.ongoingTerminate) {
        processedRequest.ongoingTerminate = true;

        // Print processes
        for (const auto process : processes) {
            GetLogger().LogInfo() << "Terminating Process" << process->GetName() << "with pid" << process->GetPid();
        }
    }

    std::size_t iterations = 0;
    constexpr std::size_t maxIterations = 5;

    // This is logic is straightforward and can be improved
    auto it = processes.begin();
    while (it != processes.end()) {
        if (iterations >= maxIterations) {
            return false;
        }

        (*it)->Term();

        std::size_t waitLoopCount = 0;
        while ((*it)->GetState() != ProcessState::kTerminated) {
            CheckProcessTerminations();

            if ((*it)->IsExitTimeoutOver()) {
                /// @uptrace{SWS_EM_02258, d2731e5915d79a25477033f1e93842e2cd2472c2}
                GetLogger().LogError() << "Process" << (*it)->GetName() << "will be killed because of exit timeout";

                /// @uptrace{SWS_EM_02255, 6df69395b1f4ec2594588d07f9f2ab20bd556eed}
                (*it)->Kill();
            }
            ++waitLoopCount;
        }

        GetLogger().LogInfo() << "Waited for termination of Process" << (*it)->GetName() << (*it)->GetPid()
                              << waitLoopCount << "iterations";

        auto executedIt = executedProcesses_.find(*it);
        executedProcesses_.erase(executedIt);
        it = processes.erase(it);
        iterations += waitLoopCount;
    }
    processedRequest.ongoingTerminate = false;
    return true;
}

TransitionChanges StateChangeHandler::CalculateTransitions(const FunctionGroup* functionGroup,
    const ara::core::String& state)
{
    RemoveTerminatedProcesses();
    DependencyCalculator dependencyCalculator;
    return dependencyCalculator.CalculateTransition(
        functionGroupHandler_.GetFunctionGroups(), executedProcesses_, functionGroup, state);
}

void StateChangeHandler::RemoveTerminatedProcesses()
{
    for (auto it = executedProcesses_.begin(); it != executedProcesses_.cend();) {

        std::shared_ptr<Process> process = *it;

        if (process->GetState() == ProcessState::kTerminated) {

            it = executedProcesses_.erase(it);

            GetLogger().LogInfo() << "Process" << process->GetName() << "with pid" << process->GetPid()
                                  << "was removed from the list of executed processes";
        } else {
            ++it;
        }
    }
}

void StateChangeHandler::CheckProcessTerminations()
{
    if (!executedProcesses_.empty()) {
        processCommunicator_.CheckForTerminatedProcesses();
    }
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
