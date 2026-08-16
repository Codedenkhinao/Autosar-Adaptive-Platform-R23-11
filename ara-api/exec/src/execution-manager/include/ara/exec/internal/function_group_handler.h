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

#ifndef ARA_EXEC_INTERNAL_FUNCTION_GROUP_HANDLER_H_
#define ARA_EXEC_INTERNAL_FUNCTION_GROUP_HANDLER_H_

#include "ara/exec/internal/config/machine_manifest.h"
#include "ara/exec/internal/function_group.h"
#include "ara/exec/internal/processed_set_state_request.h"

#include "ara/core/vector.h"

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief A class to manage all FunctionGroups.
class FunctionGroupHandler
{
public:
    /// @brief Constructor of an EM-internal FunctionGroup instance
    FunctionGroupHandler() = default;

    /// @brief Deleted copy constructor, no copying foreseen.
    FunctionGroupHandler(const FunctionGroupHandler&) = delete;

    /// @brief Deleted copy assignment operator, no copying foreseen.
    FunctionGroupHandler& operator=(const FunctionGroupHandler&) = delete;

    /// @brief Move constructor.
    FunctionGroupHandler(FunctionGroupHandler&&) = default;

    /// @brief Move assignment operator.
    FunctionGroupHandler& operator=(FunctionGroupHandler&&) = default;

    /// @brief Destructor.
    ~FunctionGroupHandler() = default;

    /// @brief Initializes the FunctionGroups from configuration.
    /// @param[in] groups The configuration of FunctionGroups.
    /// @param[in] machineStates The configuration of all Machine States.
    void InitializeFunctionGroups(const ara::core::Vector<config::FunctionGroup>& groups,
        const ara::core::Vector<config::State>& machineStates);

    /// @brief Checks if a FunctionGroup is in a specific state.
    /// @param functionGroup The FunctionGroup to check.
    /// @param state The FunctionGroupState to check.
    /// @return True if the FunctionGroup is in the given FunctionGroupState.
    bool IsInState(const ara::core::String& functionGroup, const ara::core::String& state) const;

    /// @brief Checks for unexpected termination of processes and refreshes the state of affected FunctionGroups.
    /// @param[in] processedRequests All requests (FunctionGroup Transitions) that are handled by EM right now.
    /// @return All new FunctionGroups in Undefined State.
    ara::core::Vector<ara::core::String> LookForUnexpectedTerminations(
        const ara::core::Vector<ProcessedSetStateRequest>& processedRequests);

    /// @brief Gets all FunctionGroups.
    /// @return A map of all FunctionGroups.
    ara::core::Map<ara::core::String, FunctionGroup>& GetFunctionGroups();

private:
    /// @brief List of available FunctionGroups.
    ara::core::Map<ara::core::String, FunctionGroup> functionGroups_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara
#endif  // ARA_EXEC_INTERNAL_FUNCTION_GROUP_HANDLER_H_
