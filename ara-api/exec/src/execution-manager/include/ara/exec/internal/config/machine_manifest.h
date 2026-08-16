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

#ifndef ARA_EXEC_INTERNAL_CONFIG_MACHINE_MANIFEST_H_
#define ARA_EXEC_INTERNAL_CONFIG_MACHINE_MANIFEST_H_

#include "ara/exec/internal/config/state.h"
#include "ara/exec/internal/config/enter_exit_timeout.h"
#include "ara/exec/internal/config/trusted_platform_executable_launch_behavior.h"
#include "ara/exec/internal/trusted_platform.h"

#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "ara/core/vector.h"

namespace ara
{
namespace exec
{
namespace internal
{
namespace config
{

extern const char kStateOff[];
extern const char kStateMachineStartup[];
extern const char kStateMachineShutdown[];
extern const char kStateMachineRestart[];

/// @brief FunctionGroup represents a Function Group configuration.
struct FunctionGroup final
{
    const ara::core::String& GetName() const noexcept
    {
        return name_;
    }
    const ara::core::Vector<State>& GetStates() const noexcept
    {
        return states_;
    }

    ara::core::String name_;
    ara::core::Vector<State> states_;
};

/// @brief ResourceGroup represents a ResourceG Group configuration.
///
/// @uptrace{SWS_EM_02106, 03fe7fa1f7298d7c21010acf0c02858c15d1d2eb}
struct ResourceGroup final
{
    const ara::core::String& GetName() const noexcept
    {
        return name_;
    }
    std::uint32_t GetCpuUsage() const noexcept
    {
        return cpuUsage_;
    }
    std::uint32_t GetMemUsage() const noexcept
    {
        return memUsage_;
    }

    ara::core::String name_;
    std::uint32_t cpuUsage_;
    std::uint32_t memUsage_;
};

/// @brief MachineManifest represents a Machine Manifest.
class MachineManifest final
{
public:
    explicit MachineManifest(ara::core::StringView manifestPath);

    const ara::core::Vector<State>& GetMachineStates() const
    {
        return machineStates_;
    }
    const ara::core::Vector<FunctionGroup>& GetFunctionGroups() const
    {
        return functionGroups_;
    }
    const ara::core::Vector<ResourceGroup>& GetResourceGroups() const
    {
        return resourceGroups_;
    }
    const EnterExitTimeout& GetDefaultProcessTimeout() const
    {
        return defaultProcessTimeout_;
    }

    const ara::core::Vector<ara::core::String> GetEnvironmentVariables() const
    {
        return environmentVariables_;
    }

    ara::exec::internal::LaunchBehavior GetTrustedPlatformExecutableLaunchBehavior() const
    {
        return launchBehavior_.GetEnumValue();
    }

private:
    ara::core::Vector<State> machineStates_;
    ara::core::Vector<FunctionGroup> functionGroups_;
    ara::core::Vector<ResourceGroup> resourceGroups_;
    EnterExitTimeout defaultProcessTimeout_;
    ara::core::Vector<ara::core::String> environmentVariables_;
    TrustedPlatformExecutableLaunchBehavior launchBehavior_;
};

}  // namespace config
}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_CONFIG_MACHINE_MANIFEST_H_
