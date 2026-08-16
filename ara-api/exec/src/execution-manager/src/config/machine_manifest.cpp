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

#include "ara/exec/internal/config/machine_manifest.h"
#include "ara/exec/internal/logger.h"

#include "apd/manifestreader/manifest_reader.h"

#include <algorithm>  ///< std::copy
#include <iterator>  ///< std::back_inserter

MR_HEADER(ara::exec::internal::config::FunctionGroup)
    MR_FIELD("name", name_)
    MR_FIELD("states", states_)
MR_FOOTER

MR_HEADER(ara::exec::internal::config::ResourceGroup)
    MR_FIELD("name", name_)
    MR_FIELD("cpu_usage", cpuUsage_)
    MR_FIELD("mem_usage", memUsage_)
MR_FOOTER

namespace ara
{
namespace exec
{
namespace internal
{
namespace config
{

namespace
{
ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("MAMN", "Machine Manifest", ara::exec::internal::kLogLevel);
    return logger;
}
}  // namespace

const char kStateOff[] = "Off";
const char kStateMachineStartup[] = "Startup";
const char kStateMachineShutdown[] = "Shutdown";
const char kStateMachineRestart[] = "Restart";
const char kStateMachineVerify[] = "Verify";

MachineManifest::MachineManifest(ara::core::StringView manifestPath)
{
    constexpr auto kMachineStatesKey = "states";
    constexpr auto kFunctionGroupsKey = "function_groups";
    constexpr auto kResourceGroupsKey = "resource_groups";
    constexpr auto kDefaultApplicationTimeout = "default_application_timeout";
    constexpr auto kEnvironmentVariables = "environment";

    auto manifestRes = apd::manifestreader::OpenManifest(manifestPath);

    if (!manifestRes) {
        GetLogger().LogError() << "Error opening manifest" << manifestPath;
        return;
    }
    auto manifest = std::move(manifestRes).Value();

    auto defaultProcessTimeoutRes = manifest->GetValue<EnterExitTimeout>(kDefaultApplicationTimeout);
    defaultProcessTimeout_ = defaultProcessTimeoutRes.ValueOr(EnterExitTimeout());

    auto environmentVariablesRes = manifest->GetArray<ara::core::String>(kEnvironmentVariables);
    environmentVariables_ = environmentVariablesRes.ValueOr(ara::core::Vector<ara::core::String>());

    auto statesRes = manifest->GetArray<State>(kMachineStatesKey);
    if (statesRes) {
        machineStates_.reserve(
            statesRes.Value().size() + 4U);  /// reserve additional space for the four mandatory Machine States
        std::copy(statesRes.Value().begin(), statesRes.Value().end(), std::back_inserter(machineStates_));

        if (std::find_if(
                machineStates_.begin(), machineStates_.end(), [](State& s) { return s.GetName() == "Startup"; })
            == machineStates_.end()) {
            GetLogger().LogInfo() << "Add missing Startup Machine State";
            machineStates_.emplace_back(kStateMachineStartup);
        }
        if (std::find_if(
                machineStates_.begin(), machineStates_.end(), [](State& s) { return s.GetName() == "Shutdown"; })
            == machineStates_.end()) {
            GetLogger().LogInfo() << "Add missing Shutdown Machine State";
            machineStates_.emplace_back(kStateMachineShutdown);
        }
        if (std::find_if(
                machineStates_.begin(), machineStates_.end(), [](State& s) { return s.GetName() == "Restart"; })
            == machineStates_.end()) {
            GetLogger().LogInfo() << "Add missing Restart Machine State";
            machineStates_.emplace_back(kStateMachineRestart);
        }
        if (std::find_if(machineStates_.begin(), machineStates_.end(), [](State& s) { return s.GetName() == "Verify"; })
            == machineStates_.end()) {
            GetLogger().LogInfo() << "Add missing Verify Machine State";
            machineStates_.emplace_back(kStateMachineVerify);
        }
    } else {
        GetLogger().LogError() << "Error in Machine State Extraction. Adding mandatory Machine States Startup, "
                                  "Shutdown, Restart and Verify.";
        machineStates_.emplace_back(kStateMachineStartup);
        machineStates_.emplace_back(kStateMachineShutdown);
        machineStates_.emplace_back(kStateMachineRestart);
        machineStates_.emplace_back(kStateMachineVerify);
    }

    auto functionGroupsRes = manifest->GetArray<FunctionGroup>(kFunctionGroupsKey);
    if (functionGroupsRes) {
        functionGroups_ = std::move(functionGroupsRes).Value();
    }

    auto resourceGroupsRes = manifest->GetArray<ResourceGroup>(kResourceGroupsKey);
    if (resourceGroupsRes) {
        resourceGroups_ = std::move(resourceGroupsRes).Value();
    }
}

}  // namespace config
}  // namespace internal
}  // namespace exec
}  // namespace ara
