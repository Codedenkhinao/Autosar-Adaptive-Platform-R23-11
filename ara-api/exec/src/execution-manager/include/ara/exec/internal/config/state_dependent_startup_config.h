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

#ifndef ARA_EXEC_INTERNAL_CONFIG_STATE_DEPENDENT_STARTUP_CONFIG_H_
#define ARA_EXEC_INTERNAL_CONFIG_STATE_DEPENDENT_STARTUP_CONFIG_H_

#include "ara/exec/internal/config/enter_exit_timeout.h"

#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/core/optional.h"

#include "apd/manifestreader/manifest_node.h"

#include <algorithm>
#include <cstdint>

namespace ara
{
namespace exec
{
namespace internal
{
namespace config
{

struct FunctionalGroupState
{
    ara::core::String name;
    ara::core::String state;
};

/// @brief This Startup Configuration represents one startup configuration of an Process.
///
/// @uptrace{SWS_EM_01033, 50a6bca704c5fe7fe076f2ef50a313f3d638d624}
struct StartupConfiguration final
{
    const ara::core::String GetConfigShortName() const
    {
        return configShortName_;
    }

    const ara::core::Vector<ara::core::String> GetExecutionDependencies() const
    {
        return executionDependencies_;
    }

    const ara::core::Vector<FunctionalGroupState>& GetFunctionGroupStates() const
    {
        return functionGroupStates_;
    }

    const ara::core::Optional<std::uint64_t> GetMemoryUsage() const
    {
        return memoryUsage_;
    }

    const ara::core::Vector<ara::core::String> GetMachineStates() const
    {
        return machineStates_;
    }

    const ara::core::String GetResourceGroup() const
    {
        return resourceGroup_;
    }

    const ara::core::String GetSchedulingPolicy() const
    {
        return schedulingPolicy_;
    }

    std::uint32_t GetSchedulingPriority() const
    {
        return schedulingPriority_;
    }

    const ara::core::Vector<std::uint32_t>& GetCoreAffinityShallRunOn() const
    {
        return coreAffinityShallRunOn_;
    }

    const ara::core::Vector<std::uint32_t>& GetCoreAffinityShallNotRunOn() const
    {
        return coreAffinityShallNotRunOn_;
    }

    const EnterExitTimeout& GetEnterExitTimeout() const
    {
        return *enter_exit_timeout_;
    }

    ///  @uptrace{SWS_EM_01012, 6bf1bfff8e530f84ad90b3c4c9374f35028a8f9e}
    const ara::core::Vector<ara::core::String> GetArguments() const
    {
        return arguments_;
    }

    /// @uptrace{SWS_EM_02246, ca680f411ae9785f611b551853be4ac08389f15b}
    const ara::core::Vector<ara::core::String> GetEnvironment() const
    {
        return environment_;
    }

    ara::core::String configShortName_;
    ara::core::Vector<ara::core::String> executionDependencies_;
    std::uint32_t executionError_ = 1;  ///< @uptrace{SWS_EM_02543, df173a49e72fe37a9218a0d54932a2dfbee1cf45}
    ara::core::Vector<FunctionalGroupState> functionGroupStates_;
    ara::core::Optional<std::uint64_t> memoryUsage_;
    ara::core::Vector<ara::core::String> machineStates_;
    ara::core::String resourceGroup_;
    ara::core::String schedulingPolicy_;
    std::uint32_t schedulingPriority_;
    ara::core::String terminationBehaviorString_;
    ara::core::Vector<std::uint32_t> coreAffinityShallRunOn_;
    ara::core::Vector<std::uint32_t> coreAffinityShallNotRunOn_;
    ara::core::Optional<EnterExitTimeout> enter_exit_timeout_;
    ara::core::Vector<ara::core::String> arguments_;
    ara::core::Vector<ara::core::String> environment_;
};

}  // namespace config
}  // namespace internal
}  // namespace exec
}  // namespace ara

MR_HEADER(ara::exec::internal::config::FunctionalGroupState)
    MR_FIELD("function_group_name", name)
    MR_FIELD("function_group_state", state)
MR_FOOTER

MR_HEADER(ara::exec::internal::config::StartupConfiguration)
    MR_FIELD("config_name_for_convenience", configShortName_)
    MR_FIELD("depends", executionDependencies_)
    MR_OPTIONAL_FIELD("execution_error", executionError_)
    MR_FIELD("function_group_states", functionGroupStates_)
    MR_OPTIONAL_FIELD("memory_usage", memoryUsage_)
    MR_FIELD("machine_states", machineStates_)
    MR_FIELD("resource_group", resourceGroup_)
    MR_FIELD("scheduling_policy", schedulingPolicy_)
    MR_FIELD("scheduling_priority", schedulingPriority_)
    MR_OPTIONAL_FIELD("termination_behavior", terminationBehaviorString_)
    MR_OPTIONAL_FIELD("shall_run_on", coreAffinityShallRunOn_)
    MR_OPTIONAL_FIELD("shall_not_run_on", coreAffinityShallNotRunOn_)
    MR_OPTIONAL_FIELD("enter_exit_timeout", enter_exit_timeout_)
    MR_FIELD("arguments", arguments_)
    MR_OPTIONAL_FIELD("environment", environment_)
MR_FOOTER

#endif  // ARA_EXEC_INTERNAL_CONFIG_STATE_DEPENDENT_STARTUP_CONFIG_H_
