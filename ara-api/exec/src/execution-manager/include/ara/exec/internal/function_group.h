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

#ifndef ARA_EXEC_INTERNAL_FUNCTION_GROUP_H_
#define ARA_EXEC_INTERNAL_FUNCTION_GROUP_H_

#include "ara/exec/execution_error_event.h"
#include "ara/exec/internal/process.h"
#include "ara/exec/internal/config/state.h"

#include "ara/log/logger.h"
#include "ara/core/string.h"
#include "ara/core/optional.h"
#include "ara/core/vector.h"
#include "ara/core/string.h"
#include "ara/core/map.h"

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief The FunctionGroup class represents a particular Function Group
/// @note This class is for EM-internal purposes only and must not be confused with the specified FunctionGroup class.
class FunctionGroup final
{
public:
    /// @brief Constructor of an EM-internal FunctionGroup instance
    /// @param name name of the FunctionGroup
    /// @param states vector of states of the FunctionGroup
    FunctionGroup(const ara::core::String& name, const ara::core::Vector<config::State>& states);

    /// @brief Deleted copy constructor, no copying foreseen.
    FunctionGroup(const FunctionGroup&) = delete;

    /// @brief Deleted copy assignment operator, no copying foreseen.
    FunctionGroup& operator=(const FunctionGroup&) = delete;

    /// @brief Move constructor.
    FunctionGroup(FunctionGroup&&) = default;

    /// @brief Move assignment operator.
    FunctionGroup& operator=(FunctionGroup&&) = default;

    /// @brief Destructor.
    ~FunctionGroup() = default;

    /// @brief Return the name of the FunctionGroup.
    /// @returns Name of the FunctionGroup.
    const ara::core::String& GetName() const;

    /// @brief Return the name of the current state of the FunctionGroup.
    /// @returns Name of the current state.
    const ara::core::String& GetCurrentStateName() const;

    /// @brief Return a list of all states of the FunctionGroup.
    /// @returns Vector with all states.
    const ara::core::Vector<config::State>& GetAllStates() const;

    /// @brief Set the current state of the FunctionGroup.
    /// @param[in] stateName Name of the state.
    void SetCurrentState(const ara::core::String& stateName);

    /// @brief Update the state by checking for failed processes.
    void UpdateState();

    /// @brief Check whether a state transition is finished by checking the ProcessStates of all affected processes.
    /// @returns true if transition finished, false otherwise.
    bool IsTransitionFinished() const;

    /// @brief Check whether FunctionGroup is in Undefined FunctionGroupState.
    /// @returns true if FunctionGroup is in Undefined state, false otherwise.
    bool IsCurrentStateFailed() const;

    /// @brief Check whether FunctionGroup has a specific state identified by its name.
    /// @param[in] stateName Name of the FunctionGroupState.
    /// @returns true if FunctionGroup has such a state, false otherwise.
    bool HasState(const ara::core::String& stateName) const;

    /// @brief Get a list of Processes that are part of a specified state of the FunctionGroup.
    /// @param[in] stateName Name of the FunctionGroupState.
    /// @returns Vector with pointers to the Processes assigned to this state.
    ara::core::Vector<std::shared_ptr<Process>> GetProcesses(const ara::core::String& stateName) const;

    /// @brief Add a Process reference to a specified state.
    /// @param[in] stateName Name of the state to which the Process shall be assigned to.
    /// @param[in, out] process Shared pointer to the Process created by an external source.
    void AddProcess(const ara::core::String& stateName, std::shared_ptr<Process> process);

    /// @brief Check whether a Process is required to run in current state of the FunctionGroup.
    /// @param[in] process Process to check for.
    /// @returns true if process is required to run in current state, false otherwise.
    bool IsProcessRequiredNow(std::shared_ptr<Process> const process) const;

    /// @brief Get the ExecutionError via its Optional.
    /// @returns Optional of the ExecutionError.
    ara::core::Optional<ara::exec::ExecutionError> GetExecutionError() const;

    /// @brief Set the FunctionGroupState to UndefinedState after a failure occurred in a Process.
    /// @param[in] error ExecutionError of the faulty Process.
    void SetUndefinedFunctionGroupState(const ara::exec::ExecutionError& error);

    /// @brief Remove a Process from the FunctionGroup.
    /// @param processName Name of the Process instance.
    void RemoveProcessFromGroup(const ara::core::String& processName);

    /// @brief Checks whether a specific Process is configured to run in some state of the FG.
    /// @param[in] processName Name of the Process to be checked for.
    /// @returns true if the according Process is configured to run in some state of the FG, else false.
    bool IsProcessPartOfGroup(const ara::core::String& processName);

    /// @brief Checks if the FunctionGroup was set to UndefinedState during a transition.
    /// @return true the first time this function is called after the FunctionGroup was set to UndefinedState.
    bool HasUnhandledStateFailedEvent();

private:
    /// @brief Find a state by its name.
    /// @param[in] stateName Name of the state.
    /// @returns An optional with the state that has the given name.
    ara::core::Optional<config::State> FindState(const ara::core::String& stateName) const;

    /// @brief Finds a process that terminated abnormally
    /// @details This method returns a first failed process found and ignores all other failed processes if any exist.
    /// @returns first found failed process or empty object if there is no any failed process.
    ara::core::Optional<const std::shared_ptr<Process>> FindFailedProcess();

    /// @brief Checks whether the current state of the FunctionGroup is either Off or Undefined.
    /// @returns true if current state is either Off or Undefined, false otherwise.
    bool IsCurrentStateOffOrUndefined() const;

    /// @brief Off state.
    static const config::State kOffState;

    /// @brief Undefined state.
    static const config::State kUndefinedState;

    /// @brief Name of the FunctionGroup.
    const ara::core::String name_;

    /// @brief List of all states of this FunctionGroup.
    const ara::core::Vector<config::State> allStates_;

    /// @brief Pointer to the currentState of the FunctionGroup.
    config::State currentState_;

    /// @brief Map of all state names with the Processes assigned to the respective state.
    ara::core::Map<ara::core::String, std::set<std::shared_ptr<Process>>> processes_;

    /// @brief Optional containing the ExecutionError in case a process is failed.
    ara::core::Optional<ara::exec::ExecutionError> executionError_;

    /// @brief Check whether empty FunctionGroupState warning was issued before
    /// @note This is to prevent repeated emission of the same log message.
    bool wasWarningIssuedBefore_{false};

    /// @brief A flag indicating that the FunctionGroup changed to Undefined State during a failed state transition.
    bool unhandledStateFail_{false};
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_FUNCTION_GROUP_H_
