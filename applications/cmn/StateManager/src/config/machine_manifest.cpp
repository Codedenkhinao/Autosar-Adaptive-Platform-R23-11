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

#include "config/machine_manifest.h"
#include "constants.h"
#include "apd/manifestreader/manifest_reader.h"
#include "ara/core/result.h"
#include "ara/log/logger.h"

#include <algorithm>
#include <iterator>

MR_HEADER(apd::sm::config::FunctionGroup)
    MR_FIELD("name", name_)
    MR_FIELD("states", states_)
MR_FOOTER

MR_HEADER(apd::sm::config::State)
    MR_FIELD("name", name_)
MR_FOOTER

namespace apd
{
namespace sm
{
namespace config
{
static ara::log::Logger& Log()
{
    static ara::log::Logger& logger = ara::log::CreateLogger("SM", "SM Machine Manifest");
    return logger;
}

MachineManifest::MachineManifest(const ara::core::StringView machineManifestPath)
{
    Log().LogInfo() << "Opening Machine Manifest.";
    auto machineManifestFileRes = apd::manifestreader::OpenManifest(machineManifestPath);

    if (!machineManifestFileRes.HasValue()) {
        Log().LogError() << "Failed to open Machine Manifest under" << machineManifestPath;
        return;
    }

    machineManifestFile_ = std::move(machineManifestFileRes).Value();
    ExtractMachineStates();
    ExtractFunctionGroupStates();
}

void MachineManifest::CreateFunctionGroup(ara::core::StringView functionGroup,
    const ara::core::Vector<apd::sm::config::State>& stateList)
{
    if (stateList.empty()) {
        Log().LogError() << "Skipping FunctionGroupState creation due to empty list of states provided.";
        return;
    }

    ara::core::Vector<ara::exec::FunctionGroupState> stateVec;
    stateVec.reserve(stateList.size());
    CreateFunctionGroupStates(functionGroup, stateList, stateVec);

    allGroupsAndStates_.emplace_back(std::move(functionGroup), std::move(stateVec));
    return;
}

void MachineManifest::CreateFunctionGroupStates(ara::core::StringView functionGroup,
    const ara::core::Vector<apd::sm::config::State>& states,
    ara::core::Vector<ara::exec::FunctionGroupState>& stateVec)
{
    for (const auto state : states) {
        if (functionGroup.empty() || state.GetName().empty()) {
            Log().LogError() << "Failed to create FunctionGroupState due to empty identifier for group: "
                             << functionGroup << " and state: " << state.GetName() << " - skipping...";
            continue;
        }
        stateVec.emplace_back(ara::exec::FunctionGroupState{functionGroup, state.GetName()});
    }
    return;
}

void MachineManifest::ExtractFunctionGroupStates()
{
    Log().LogInfo() << "Extracting Function Groups and states from the Machine Manifest.";
    constexpr auto kFunctionGroupsKey = "function_groups";

    ara::core::Vector<ara::core::String> mandatoryFunctionGroupStates = {kVerify, kOff};

    auto functionGroupsRes = machineManifestFile_->GetArray<apd::sm::config::FunctionGroup>(kFunctionGroupsKey);

    if (!functionGroupsRes.HasValue()) {
        Log().LogInfo() << "Failed to extract further Function Groups from the Machine Manifest. Skipping.";
        return;
    }

    ara::core::Vector<apd::sm::config::FunctionGroup> functionGroupVector = functionGroupsRes.Value();

    for (auto group : functionGroupVector) {
        Log().LogDebug() << "Function Group" << group.GetName() << "was extracted.";

        if (std::find_if(allGroupsAndStates_.begin(),
                allGroupsAndStates_.end(),
                [&group](apd::sm::internal::GroupsAndStates& groupWithStates) {
                    return group.GetName() == groupWithStates.GetGroup();
                })
            != allGroupsAndStates_.end()) {
            Log().LogWarn() << "Already extracted Function Group " << group.GetName() << "and it states. Skipping it.";
            continue;
        }

        ara::core::Vector<apd::sm::config::State> groupStates = group.GetStates();

        for (auto state : mandatoryFunctionGroupStates) {
            if (std::find_if(
                    groupStates.begin(), groupStates.end(), [&state](State& s) { return s.GetName() == state; })
                == groupStates.end()) {
                Log().LogWarn() << "Add missing mandatory FunctionGroupState" << state << "in FunctionGroup"
                                << group.GetName();
                groupStates.emplace_back(state);
            }
        }

        CreateFunctionGroup(group.GetName(), groupStates);
    }
}

void MachineManifest::ExtractMachineStates()
{
    if (std::find_if(allGroupsAndStates_.begin(),
            allGroupsAndStates_.end(),
            [](apd::sm::internal::GroupsAndStates& groupWithStates) {
                return groupWithStates.GetGroup() == kMachineFG;
            })
        != allGroupsAndStates_.end()) {
        Log().LogWarn() << "MachineFG States have already been extracted. Skipping...";
        return;
    }

    Log().LogInfo() << "Extracting Machine States from the Machine Manifest.";

    ara::core::Vector<ara::core::String> mandatoryMachineStates = {kStartup, kRestart, kShutdown, kVerify, kOff};

    auto machineStatesRes = machineManifestFile_->GetArray<apd::sm::config::State>(kMachineStatesKey);
    if (!machineStatesRes.HasValue()) {
        Log().LogError() << "Failed to extract Machine States. Creating the mandatory ones.";
        ara::core::Vector<apd::sm::config::State> mandatoryStateVec;
        mandatoryStateVec.reserve(mandatoryMachineStates.size());
        for (const auto state : mandatoryMachineStates) {
            mandatoryStateVec.emplace_back(state);
        }
        CreateFunctionGroup(kMachineFG, mandatoryStateVec);
        return;
    }

    ara::core::Vector<apd::sm::config::State> machineStatesList = machineStatesRes.Value();

    for (auto state : mandatoryMachineStates) {
        if (std::find_if(
                machineStatesList.begin(), machineStatesList.end(), [&state](State& s) { return s.GetName() == state; })
            == machineStatesList.end()) {
            Log().LogInfo() << "Add missing mandatory Machine State" << state;
            machineStatesList.emplace_back(state);
        }
    }

    CreateFunctionGroup(kMachineFG, machineStatesList);
    return;
}

}  // namespace config
}  // namespace sm
}  // namespace apd
