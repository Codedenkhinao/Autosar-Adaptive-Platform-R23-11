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

#include "ara/exec/internal/findprocess/em_find_process_wrapper.h"
#include "ara/exec/internal/findprocess/lookup_data.h"
#include "ara/exec/internal/logger.h"

namespace ara
{
namespace exec
{
namespace internal
{
namespace findprocess
{

namespace
{
ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("FPWR", "EmFindProcessWrapper", ara::exec::internal::kLogLevel);
    return logger;
}
}  // namespace

EmFindProcessWrapper::EmFindProcessWrapper()
{ }

EmFindProcessWrapper::~EmFindProcessWrapper()
{
    GetLogger().LogInfo() << "EmFindProcessWrapper: Removing pid lookup";
    lookup_.reset();
    GetLogger().LogInfo() << "EmFindProcessWrapper: Pid lookup removed";
}

bool EmFindProcessWrapper::Initialize(ara::core::Vector<Executable>& executables)
{
    // Step 1)
    // Create a map of all available process specifier values and count how
    // often they are used to ensure that only unique values are used.
    // Non unique values are additionally concatenated with the name of the process.

    ara::core::Map<ara::core::String, size_t> nameCounter;

    for (auto& exec : executables) {
        const bool hasMoreThanOneProcess = (exec.processes_.size() > 1);
        for (const auto& process : exec.processes_) {
            const ara::core::Optional<ProcessSpecifier> procSpec = process->GetProcessSpecifierFromManifest();
            if (!procSpec.has_value()) {
                continue;
            }
            ara::core::String procSprecString(procSpec->ToString());
            if (hasMoreThanOneProcess) {
                procSprecString += process->GetConfigShortName();
            }
            auto iter = nameCounter.find(procSprecString);
            if (nameCounter.end() == iter) {
                nameCounter.insert(std::make_pair(procSprecString, 1));
            } else {
                iter->second += 1;
            }
        }
    }

    // Step 2
    // Fill up the vector apps with the valid processed and set the process specifier
    // in the Processes
    ara::core::Vector<LookupAppEntry> apps;

    for (auto& exec : executables) {
        const bool hasMoreThanOneProcess = (exec.processes_.size() > 1);
        for (auto& process : exec.processes_) {
            const ara::core::Optional<ProcessSpecifier> procSpec = process->GetProcessSpecifierFromManifest();

            // Check if value is valid
            if (!procSpec.has_value()) {
                GetLogger().LogWarn() << "EmFindProcessWrapper: \"" << process->GetExecutablePath()
                                      << "\" will not be identifiable using the "
                                      << "find process api. Process name is not set or invalid.";

                process->SetProcessSpecifier(ara::core::nullopt);
                continue;
            }

            ara::core::String procSpecString(procSpec->ToString());
            if (hasMoreThanOneProcess) {
                procSpecString += process->GetConfigShortName();
            }
            auto iter = nameCounter.find(procSpecString);

            // Check if entrie can be found in the lookup
            if (nameCounter.end() == iter) {
                GetLogger().LogWarn() << "EmFindProcessWrapper: \"" << process->GetExecutablePath()
                                      << "\" with process name value \"" << procSpecString
                                      << "\" will not be identifiable using the "
                                      << "find process api.";

                process->SetProcessSpecifier(ara::core::nullopt);
                continue;
            }

            // Check uniqueness
            if (iter->second > 1) {
                process->SetProcessSpecifier(ara::core::nullopt);

                GetLogger().LogWarn() << "EmFindProcessWrapper: \"" << process->GetExecutablePath()
                                      << "\" is using the same process name value \"" << procSpecString
                                      << "\" as at least one other application. "
                                      << "Process will not be identifiable using the "
                                      << "find process api.";
                continue;
            }

            process->SetProcessSpecifier(ProcessSpecifier(procSpecString));
            apps.emplace_back(procSpecString, process->IsPlatformApp());
        }
    }

    // Step 3: Initialize the shared memory
    lookup_ = std::make_unique<ara::exec::internal::findprocess::LookupData>();

    GetLogger().LogInfo() << "EmFindProcessWrapper: Trying to create shared memory for pid lookup";

    ara::core::Result<void> res = lookup_->CreateSharedMem(apps, &GetLogger(), true);

    if (res.HasValue()) {
        return true;
    }

    // For the Demonstator:
    // If the shared memory already exists assume that a previous instance
    // has been terminated without removing the shared data. In case the em
    // has been restarted (while the other adaptive applications are kept
    // running) additional handling is required to decide whether to resuse
    // or delete the shared memory).

    // Check if the shared memory already exists in order to remove it
    if (res.Error() == ara::exec::FindProcessErrc::kSharedMemoryAlreadyExists) {
        GetLogger().LogWarn() << "EmFindProcessWrapper: Unable to create shared memory \""
                              << lookup_->GetSharedMemoryID() << "\" for pid lookup already exists";

        // Try to remove the shared memory
        if (ara::exec::internal::findprocess::LookupData::UnlinkSharedMemory()) {
            GetLogger().LogWarn() << "EmFindProcessWrapper: Unlinking of shared memory for pid lookup succeeded";
        } else {
            GetLogger().LogWarn() << "EmFindProcessWrapper: Unlinking of shared memory for pid lookup failed";
        }

        // Retry opening the shared memory
        GetLogger().LogInfo() << "EmFindProcessWrapper: Retrying to create shared memory for pid lookup";
        res = lookup_->CreateSharedMem(apps, &GetLogger(), true);
        if (res.HasValue()) {
            return true;
        }
    }

    GetLogger().LogError() << "EmFindProcessWrapper: Unable to create shared memory \"" << lookup_->GetSharedMemoryID()
                           << "\" (" << res.Error().Message() << ")";
    return false;
}

bool EmFindProcessWrapper::UpdateProcessPIDLookup(const ara::exec::ProcessSpecifier& process_specifier, const pid_t pid)
{
    GetLogger().LogInfo() << "EmFindProcessWrapper::UpdateProcessPIDLookup: Trying to update pid" << pid
                          << "to identify process \"" << process_specifier.ToString().data() << "\" in pid lookup";

    LookupData lookup;
    const auto resLoadSharedMem = lookup.LoadSharedMem();
    if (resLoadSharedMem.HasValue()) {
        const auto resUpdatePID = lookup.UpdatePID(process_specifier, pid, true, &GetLogger());

        GetLogger().LogInfo() << "EmFindProcessWrapper::UpdateProcessPIDLookup: Call for pid" << pid << "and process \""
                              << process_specifier.ToString().data() << "\" performed";
        lookup.Cleanup();

        if (resUpdatePID.HasValue()) {

            GetLogger().LogInfo() << "EmFindProcessWrapper::UpdateProcessPIDLookup: Updated pid" << pid
                                  << "to identify process \"" << process_specifier.ToString().data()
                                  << "\" in pid lookup.";
            return true;
        } else {
            GetLogger().LogError() << "EmFindProcessWrapper::UpdateProcessPIDLookup: Unable to update pid" << pid
                                   << "for new process in lookup (" << resUpdatePID.Error().Message() << ")";

            return false;
        }
    } else {
        GetLogger().LogError()
            << "EmFindProcessWrapper::UpdateProcessPIDLookup: Unable to load pid lookup to update pid for new process ("
            << resLoadSharedMem.Error().Message() << ")";
        return false;
    }
}

void EmFindProcessWrapper::ResetProcessPIDLookup(const pid_t pid)
{
    GetLogger().LogDebug() << "EmFindProcessWrapper::ResetProcessPIDLookup: Trying to remove pid" << pid
                           << "in pid lookup";

    LookupData lookup;
    const auto resLoadSharedMem = lookup.LoadSharedMem();
    if (resLoadSharedMem.HasValue()) {
        const auto resRestPID = lookup.ResetPID(pid, &GetLogger());

        if (resRestPID.HasValue()) {
            GetLogger().LogInfo() << "EmFindProcessWrapper::ResetProcessPIDLookup: pid" << pid
                                  << "removed in pid lookup";
        } else {
            GetLogger().LogWarn() << "EmFindProcessWrapper::ResetProcessPIDLookup: Unable to update pid" << pid
                                  << "in lookup (" << resRestPID.Error().Message() << ").";
        }
    } else {
        GetLogger().LogWarn()
            << "EmFindProcessWrapper::ResetProcessPIDLookup: Unable to load PID lookup to update PID ("
            << resLoadSharedMem.Error().Message() << ")";
    }
    lookup.Cleanup();
    GetLogger().LogDebug() << "EmFindProcessWrapper::ResetProcessPIDLookup: Completed call for pid" << pid;
}

}  // namespace findprocess
}  // namespace internal
}  // namespace exec
}  // namespace ara
