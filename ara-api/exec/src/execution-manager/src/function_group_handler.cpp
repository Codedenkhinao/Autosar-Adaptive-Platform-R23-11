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

#include "ara/exec/internal/function_group_handler.h"
#include "ara/exec/internal/constant.h"

namespace ara
{
namespace exec
{
namespace internal
{

namespace
{

bool IsInTransition(const ara::core::String& functionGroup, const ara::core::Vector<ProcessedSetStateRequest>& requests)
{
    auto it = std::find_if(requests.begin(), requests.end(), [&functionGroup](const ProcessedSetStateRequest& request) {
        if (request.functionGroup == nullptr) {
            return false;
        }
        return functionGroup == request.functionGroup->GetName();
    });

    return it != requests.end();
}

}  // namespace

void FunctionGroupHandler::InitializeFunctionGroups(const ara::core::Vector<config::FunctionGroup>& groups,
    const ara::core::Vector<config::State>& machineStates)
{
    functionGroups_.emplace(kMachineFunctionGroupName, FunctionGroup(kMachineFunctionGroupName, machineStates));

    for (const auto& group : groups) {
        functionGroups_.emplace(group.GetName(), FunctionGroup(group.GetName(), group.GetStates()));
    }
}

bool FunctionGroupHandler::IsInState(const ara::core::String& functionGroup, const ara::core::String& state) const
{
    const auto it = functionGroups_.find(functionGroup);
    return (it != functionGroups_.end()) && (it->second.GetCurrentStateName() == state);
}

ara::core::Vector<ara::core::String> FunctionGroupHandler::LookForUnexpectedTerminations(
    const ara::core::Vector<ProcessedSetStateRequest>& processedRequests)
{
    ara::core::Vector<ara::core::String> failedFunctionGroups;
    std::for_each(
        functionGroups_.begin(), functionGroups_.end(), [this, &failedFunctionGroups, &processedRequests](auto& group) {
            // don't update FunctionGroups that are in a transition controlled by EM.
            if (IsInTransition(group.second.GetName(), processedRequests)) {
                return;
            }

            // check if an undefined state occured during a state transition or since the last check.
            const bool unhandledUndefinedState = group.second.HasUnhandledStateFailedEvent();
            const bool wasUndefinedState = group.second.IsCurrentStateFailed();
            group.second.UpdateState();
            if (unhandledUndefinedState || (!wasUndefinedState && group.second.IsCurrentStateFailed())) {
                failedFunctionGroups.emplace_back(group.first);
            }
        });
    return failedFunctionGroups;
}

ara::core::Map<ara::core::String, FunctionGroup>& FunctionGroupHandler::GetFunctionGroups()
{
    return functionGroups_;
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
