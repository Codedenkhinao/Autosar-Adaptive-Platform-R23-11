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

#include "ara/exec/internal/dependency_calculator.h"

#include <algorithm>
#include <list>

namespace ara
{
namespace exec
{
namespace internal
{

TransitionChanges DependencyCalculator::CalculateTransition(
    const ara::core::Map<ara::core::String, FunctionGroup>& listOfFunctionGroups,
    const std::set<std::shared_ptr<Process>> executedProcesses,
    const FunctionGroup* functionGroup,
    const ara::core::String& state)
{
    // Create a complete list of required processes/startup configurations for the specified functionGroupStates
    std::set<std::shared_ptr<Process>> allRequiredProcesses;

    core::Vector<std::shared_ptr<Process>> groupProcesses = functionGroup->GetProcesses(state);

    allRequiredProcesses.insert(groupProcesses.cbegin(), groupProcesses.cend());

    // Create a list of processes to terminate.
    core::Vector<std::shared_ptr<Process>> toTerminate;
    for (std::shared_ptr<Process> process : executedProcesses) {
        bool isProcessRequired
            = std::find_if(listOfFunctionGroups.cbegin(),
                  listOfFunctionGroups.cend(),
                  [&process](const auto& fGPair) { return fGPair.second.IsProcessRequiredNow(process); })
            != listOfFunctionGroups.cend();

        if (!isProcessRequired) {
            toTerminate.push_back(process);
        }
    }

    // Create a list of processes to start.
    core::Vector<std::shared_ptr<Process>> toStart;
    for (std::shared_ptr<Process> process : allRequiredProcesses) {
        if (executedProcesses.find(process) == executedProcesses.cend()) {
            toStart.push_back(process);
        }
    }

    // Prepare the result
    TransitionChanges result;

    result.toStart_.reserve(toStart.size());
    result.toStart_.insert(result.toStart_.cend(), toStart.cbegin(), toStart.cend());
    SortByDependency(result.toStart_);

    result.toTerminate_.reserve(toTerminate.size());
    result.toTerminate_.insert(result.toTerminate_.cend(), toTerminate.cbegin(), toTerminate.cend());
    SortByDependency(result.toTerminate_);
    /// @uptrace{SWS_EM_01051, 1530d12f2413a082e942bb0dca3e86f5a8b32538}
    std::reverse(result.toTerminate_.begin(), result.toTerminate_.end());

    return result;
}

void DependencyCalculator::SortByDependency(ara::core::Vector<std::shared_ptr<Process>>& listOfApplications)
{
    dependencySummary_.clear();
    for (const auto& application : listOfApplications) {
        const auto result
            = dependencySummary_.insert({application->GetName(), {0, false, application->GetDependencies()}});
        assert(result.second);
    }

    for (const auto& application : listOfApplications) {
        CalcDependencyLength(application->GetName());
    }

    /// @uptrace{SWS_EM_01050, fe701f135a3053cf98df51c79922032388a617cc}
    /// @uptrace{SWS_EM_01051, 1530d12f2413a082e942bb0dca3e86f5a8b32538}
    std::sort(listOfApplications.begin(),
        listOfApplications.end(),
        [&](const std::shared_ptr<Process> app1, const std::shared_ptr<Process> app2) {
            return dependencySummary_.at(app1->GetName()).length < dependencySummary_.at(app2->GetName()).length;
        });
}

std::uint32_t DependencyCalculator::CalcDependencyLength(const ara::core::String& processName)
{
    auto summaryIt = dependencySummary_.find(processName);

    // If there is no such dependency then the dependency process is already running or terminated
    if (dependencySummary_.end() == summaryIt) {
        return 0U;
    }

    if (!summaryIt->second.isCalculationFinished) {

        std::uint32_t maxLevel = 0;
        for (const auto& dependencyIt : summaryIt->second.dependencies) {
            const auto l = CalcDependencyLength(dependencyIt.first);
            maxLevel = std::max(maxLevel, l);
        }

        summaryIt->second.isCalculationFinished = true;
        summaryIt->second.length = maxLevel + 1U;
    }

    return summaryIt->second.length;
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
