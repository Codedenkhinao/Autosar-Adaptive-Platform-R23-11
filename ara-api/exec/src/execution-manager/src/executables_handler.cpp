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

#include "ara/exec/internal/constant.h"
#include "ara/exec/internal/exception.h"
#include "ara/exec/internal/executables_handler.h"
#include "ara/exec/internal/modelled_process.h"
#include "ara/exec/internal/logger.h"

#include "ara/log/logger.h"

namespace
{
ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("ExHa", "Executables Handler", ara::exec::internal::kLogLevel);
    return logger;
}
}  // namespace

namespace ara
{
namespace exec
{
namespace internal
{

ExecutablesHandler::ExecutablesHandler(ara::core::Map<ara::core::String, FunctionGroup>& listOfFunctionGroups,
    ExecutablesParser&& executablesParser,
    ara::core::Vector<ara::core::String> machineSpecificEnvironmentVariables)
    : listOfFunctionGroups_(listOfFunctionGroups)
    , executablesParser_(std::move(executablesParser))
    , machineSpecificEnvironmentVariables_(machineSpecificEnvironmentVariables)
{ }

ara::core::Vector<Executable>& ExecutablesHandler::GetListOfExecutables() noexcept
{
    return listOfExecutables_;
}

ara::core::Result<void> ExecutablesHandler::ParseExecutionManifests()
{
    GetLogger().LogInfo() << "Parsing the Execution Manifests started.";

    ara::core::Result<ara::core::Vector<Executable>> listOfExecutablesResult
        = std::move(executablesParser_.ParseDirectories());
    if (!listOfExecutablesResult) {
        return ara::core::Result<void>{listOfExecutablesResult.Error()};
    }

    listOfExecutables_ = std::move(listOfExecutablesResult).Value();

    for (auto& executable : listOfExecutables_) {
        ExtractProcessesFromManifest(executable);
    }

    GetLogger().LogInfo() << "Parsing of Execution Manifests finished.";

    return ara::core::Result<void>{};
}

ara::core::Result<void> ExecutablesHandler::ReparseExecutionManifests()
{
    GetLogger().LogInfo() << "Reparsing Execution Manifests started.";

    ara::core::Result<ara::core::Vector<Executable>> listOfNewExecutablesResult
        = std::move(executablesParser_.ParseDirectories());
    if (!listOfNewExecutablesResult) {
        return ara::core::Result<void>{listOfNewExecutablesResult.Error()};
    }

    ara::core::Vector<Executable> listOfNewExecutables = std::move(listOfNewExecutablesResult).Value();

    ara::core::Result<void> reparsingResult = CheckForRemovedExecutables(listOfNewExecutables);
    if (!reparsingResult) {
        GetLogger().LogError() << "Reparsing Execution Manifests failed during Check for Removed Executables.";
    } else {
        CheckForNewInstallations(listOfNewExecutables);

        reparsingResult = CheckForUpdatedExecutables(listOfNewExecutables);

        if (!reparsingResult) {
            GetLogger().LogError() << "Reparsing Execution Manifests failed during Update of Executables.";
        } else {
            GetLogger().LogInfo() << "Reparsing Execution Manifests successfully finished..";
        }
    }

    return reparsingResult;
}

void ExecutablesHandler::AssignProcessToFunctionGroup(std::shared_ptr<Process> process,
    const config::StartupConfiguration& configInManifest)
{
    if (process->GetFunctionClusterAffiliation() == kStateManagementFunctionClusterAffiliation) {
        GetLogger().LogInfo() << "Process with FunctionClusterAffiliation" << kStateManagementFunctionClusterAffiliation
                              << "found";

        if (configInManifest.GetFunctionGroupStates().size() != 0) {
            GetLogger().LogError() << "Misconfigured State Management process. State Management must not run in other "
                                      "FunctionGroups than the MachineFG. Skipping this configuration.";
            return;
        }

        for (const auto& state : listOfFunctionGroups_.at(kMachineFunctionGroupName).GetAllStates()) {
            if (state.GetName() == kStateOff) {
                continue;
            }
            listOfFunctionGroups_.at(kMachineFunctionGroupName).AddProcess(state.GetName(), process);
            GetLogger().LogDebug() << "Process for State Management in MachineFG State" << state.GetName() << "added.";
        }
    } else {
        const auto& machineFgStates = configInManifest.GetMachineStates();
        const auto& functionGroupStates = configInManifest.GetFunctionGroupStates();

        if (!machineFgStates.empty()) {
            auto& machineFgStatesGroup = listOfFunctionGroups_.at(kMachineFunctionGroupName);

            for (const auto& state : machineFgStates) {
                machineFgStatesGroup.AddProcess(state, process);
            }
        }

        for (const auto& state : functionGroupStates) {
            auto groupPosition = listOfFunctionGroups_.find(state.name);
            if (groupPosition == listOfFunctionGroups_.end()) {
                GetLogger().LogError()
                    << "Process" << process->GetName()
                    << "is assigned to a Function Group that is not contained in the Machine Manifest. Skipping.";
                continue;
            }
            auto& functionGroup = groupPosition->second;
            functionGroup.AddProcess(state.state, process);
        }
    }
}

void ExecutablesHandler::CheckForNewInstallations(ara::core::Vector<Executable>& listOfNewExecutables)
{
    auto it = listOfNewExecutables.begin();
    while (it != listOfNewExecutables.end()) {
        auto execIterator = std::find_if(listOfExecutables_.begin(),
            listOfExecutables_.end(),
            [it](const Executable& executable) { return executable.executableName_ == (*it).executableName_; });
        if (execIterator == listOfExecutables_.end()) {
            GetLogger().LogInfo() << "Exectuable" << (*it).executableName_ << "was newly installed on the image.";
            listOfExecutables_.push_back(std::move(*it));
            it = listOfNewExecutables.erase(it);
            ExtractProcessesFromManifest(listOfExecutables_.back());
        } else {
            it++;
        }
    }
}

ara::core::Result<void> ExecutablesHandler::CheckForRemovedExecutables(
    const ara::core::Vector<Executable>& listOfNewExecutables)
{
    auto it = listOfExecutables_.begin();
    while (it != listOfExecutables_.end()) {
        auto listIterator = std::find_if(listOfNewExecutables.begin(),
            listOfNewExecutables.end(),
            [it](const Executable& exec) { return exec.executableName_ == (*it).executableName_; });
        if (listIterator == listOfNewExecutables.end()) {
            GetLogger().LogInfo() << "Executable" << (*it).executableName_ << "shall be removed from the image.";

            for (auto& groupMapElement : listOfFunctionGroups_) {
                FunctionGroup& group = groupMapElement.second;
                if (group.IsProcessPartOfGroup((*it).executableName_)) {
                    if (group.GetCurrentStateName() != kStateOff) {
                        GetLogger().LogError() << "Trying to remove application" << (*it).executableName_
                                               << "but FunctionGroup" << group.GetName() << "is not in State Off.";
                        return ara::core::Result<void>{ExecManifestParsingErrc::kFunctionGroupNotInStateOff};
                    }
                    group.RemoveProcessFromGroup((*it).executableName_);
                }
            }

            it = listOfExecutables_.erase(it);
        } else {
            it++;
        }
    }
    return ara::core::Result<void>{};
}

ara::core::Result<void> ExecutablesHandler::CheckForUpdatedExecutables(
    ara::core::Vector<Executable>& listOfNewExecutables)
{
    auto newExecutablesIt = listOfNewExecutables.begin();
    while (newExecutablesIt != listOfNewExecutables.end()) {
        auto executablesIt = std::find_if(
            listOfExecutables_.begin(), listOfExecutables_.end(), [newExecutablesIt](const Executable& executable) {
                return executable.executableName_ == (*newExecutablesIt).executableName_;
            });
        if (executablesIt == listOfExecutables_.end()) {
            GetLogger().LogError() << "Executable" << (*newExecutablesIt).executableName_ << "to be updated not found.";
            return ara::core::Result<void>{ExecManifestParsingErrc::kExecutableNotFound};
        }
        const bool kHasNewManifestVersion
            = (*newExecutablesIt).manifest_.GetExecutableVersion() != (*executablesIt).manifest_.GetExecutableVersion()
            || (*newExecutablesIt).manifest_.GetCrc32Value() != (*executablesIt).manifest_.GetCrc32Value()
            || (*newExecutablesIt).executableDir_ != (*executablesIt).executableDir_;
        if (kHasNewManifestVersion) {
            GetLogger().LogInfo() << "Executable" << (*newExecutablesIt).executableName_ << "shall be updated.";

            for (auto& groupMapPos : listOfFunctionGroups_) {
                FunctionGroup& group = groupMapPos.second;
                if (group.IsProcessPartOfGroup((*newExecutablesIt).executableName_)) {
                    if (group.GetCurrentStateName() != kStateOff) {
                        GetLogger().LogError() << "Trying to update Executable" << (*newExecutablesIt).executableName_
                                               << "but the FunctionGroup" << group.GetName() << "is not in state Off.";
                        return ara::core::Result<void>{ExecManifestParsingErrc::kFunctionGroupNotInStateOff};
                    } else {
                        // perform the actual update
                        (*executablesIt).executablePath_ = (*newExecutablesIt).executablePath_;
                        (*executablesIt).executableDir_ = (*newExecutablesIt).executableDir_;
                        (*executablesIt).manifest_ = std::move((*newExecutablesIt).manifest_);
                        group.RemoveProcessFromGroup((*newExecutablesIt).executableName_);
                        (*executablesIt).processes_ = ara::core::Vector<std::shared_ptr<Process>>{};
                        ExtractProcessesFromManifest(*executablesIt);
                    }
                }
            }
            newExecutablesIt = listOfNewExecutables.erase(newExecutablesIt);
        } else {
            newExecutablesIt++;
        }
    }

    return ara::core::Result<void>{};
}

void ExecutablesHandler::ExtractProcessesFromManifest(Executable& executable)
{
    config::ExecutionManifest& executionManifest = executable.manifest_;
    auto& startupConfigsInManifest = executionManifest.GetStartupConfigs();

    ara::core::Vector<std::shared_ptr<Process>> processesPerExecutable;
    processesPerExecutable.reserve(startupConfigsInManifest.size());

    for (const auto& configInManifest : startupConfigsInManifest) {
        processesPerExecutable.emplace_back(std::make_shared<ModelledProcess>(executable.executableDir_,
            executable.executablePath_,
            executable.executableName_,
            executionManifest,
            configInManifest,
            machineSpecificEnvironmentVariables_));

        AssignProcessToFunctionGroup(processesPerExecutable.back(), configInManifest);
    }

    executable.processes_ = std::move(processesPerExecutable);
    return;
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
