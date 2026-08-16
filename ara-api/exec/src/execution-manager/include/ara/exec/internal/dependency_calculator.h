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

#ifndef ARA_EXEC_INTERNAL_DEPENDENCY_CALCULATOR_H
#define ARA_EXEC_INTERNAL_DEPENDENCY_CALCULATOR_H

#include "ara/exec/internal/process.h"
#include "ara/exec/internal/function_group.h"

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief The TransitionChanges struct contains two lists,
/// one with processes to start, one with process to terminate.
struct TransitionChanges
{
    core::Vector<std::shared_ptr<Process>> toStart_;
    core::Vector<std::shared_ptr<Process>> toTerminate_;
};

/// @brief The DependencyCalculator
class DependencyCalculator final
{
public:
    /// @brief Constructor.
    DependencyCalculator() = default;

    /// @brief Deleted Copy Constructor.
    DependencyCalculator(const DependencyCalculator&) = delete;

    /// @brief Deleted copy assignment operator.
    DependencyCalculator& operator=(const DependencyCalculator&) = delete;

    /// @brief Deleted move constructor.
    DependencyCalculator(DependencyCalculator&&) = delete;

    /// @brief Deleted move assignment operator.
    DependencyCalculator& operator=(DependencyCalculator&&) = delete;

    /// @brief Defaulted destructor.
    ~DependencyCalculator() = default;

    /// @brief Creates lists of processes to start and to terminate during state transition respecting Execution
    /// Dependencies.
    /// @param[in] listOfFunctionGroups List of all available FunctionGroups
    /// @param[in] executedProcesses List of all currently executed Processes.
    /// @param[in] functionGroup The FunctionGroup of the transition.
    /// @param[in] state The new state of the FunctionGroup.
    /// @returns TransitionChanges -- list of processes to start and to terminate during state transition.
    TransitionChanges CalculateTransition(const ara::core::Map<ara::core::String, FunctionGroup>& listOfFunctionGroups,
        const std::set<std::shared_ptr<Process>> executedProcesses,
        const FunctionGroup* functionGroup,
        const ara::core::String& state);

private:
    /// @brief Helper struct for dependency calculation.
    struct DependencyInfo
    {
        std::uint32_t length = 0;
        bool isCalculationFinished = false;
        const Process::DependencyCollectionType& dependencies;
    };

    /// @brief Collection of applications (stringified name) and their Execution Dependency information.
    ara::core::Map<ara::core::String, DependencyInfo> dependencySummary_;

    /// @brief Sorts the list of Processes according to their Execution Dependencies.
    /// @param[in, out] listOfApplications List of processes to be sorted.
    void SortByDependency(ara::core::Vector<std::shared_ptr<Process>>& listOfApplications);

    /// @brief Helper method for ExecutionDependency calculation
    /// @param processName Name of the application
    /// @returns 32bit integer representing the dependency length
    std::uint32_t CalcDependencyLength(const ara::core::String& processName);
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_DEPENDENCY_CALCULATOR_H
