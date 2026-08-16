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

#include "ara/exec/internal/executables_parser.h"
#include "ara/exec/internal/execution_manager.h"
#include "ara/exec/internal/serialization.h"
#include "ara/exec/internal/exception.h"
#include "ara/exec/internal/constant.h"
#include "ara/exec/internal/logger.h"
#include "ara/exec/internal/local_socket.h"
#include "ara/exec/internal/filesys_init.h"
#include "ara/exec/internal/modelled_process.h"
#include "ara/exec/internal/redirect_process_output.h"
#include "ara/exec/state_client.h"
#include "ara/exec/execution_client.h"

#include "ara/log/logger.h"
#include "ara/core/string.h"

#include "apd/manifestreader/manifest_reader.h"

#include <set>
#include <list>
#include <sstream>
#include <thread>
#include <chrono>
#include <cstdio>  // std::remove
#include <dirent.h>
#include <poll.h>
#include <sys/reboot.h>
#include <libcgroup.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <string>

namespace ara
{
namespace exec
{
namespace internal
{

namespace
{
const char* const kMachineManifestPath = "/etc/system/machine_manifest.json";

ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger = ara::log::CreateLogger("EM", "ExecutionManager", ara::exec::internal::kLogLevel);
    return logger;
}

}  // namespace

ExecutionManager::ExecutionManager(const char* rootPath)
    : rootPath_(rootPath)
    , platformState_(PlatformStates::kRunning)
    , systemComponentsPids_({})
    , startupRequest_(kMachineFunctionGroupName, config::kStateMachineStartup)
    , processCommunicator_(executedProcesses_, systemComponentsPids_)
    , stateChangeHandler_(functionGroupHandler_, executedProcesses_, processCommunicator_)
    , stateClientHandler_(functionGroupHandler_,
          processedRequests_,
          processCommunicator_,
          startupState_,
          startupRequest_)
    , systemComponents_(rootPath)
    , trustedPlatform_(std::make_shared<TrustedPlatform>())
{
    GetLogger().LogInfo() << "Initializing Execution Manager.";
    Initialize();
}

ExecutionManager::~ExecutionManager()
{
    GetLogger().LogDebug() << "Syncing...";
    ::sync();

    // Free the lookup before closing
    findProcess_.reset();

    if (platformState_ == PlatformStates::kShuttingdown && rootPath_ == "/") {

        GetLogger().LogInfo() << "Requesting RB_POWER_OFF from the kernel";
        reboot(RB_POWER_OFF);
    } else if (platformState_ == PlatformStates::kRestarting && rootPath_ == "/") {

        GetLogger().LogInfo() << "Requesting RB_AUTOBOOT from the kernel";
        reboot(RB_AUTOBOOT);
    }

    // The following code can be reached only if the system Shutdown or system Restart
    // are not configured properly (for example when you don't want it).
    GetLogger().LogInfo() << "Execution Manager exits.";
}

int ExecutionManager::Run(const char* rootPath) noexcept
{
    try {
        GetLogger().LogInfo() << "Execution Manager uses rootPath" << rootPath;

        PrepareStateClientIpcDir();

        ExecutionManager instance(rootPath);

        GetLogger().LogInfo() << "Execution Manager is running.";
        instance.Run();

        return EXIT_SUCCESS;
    } catch (const std::exception& ex) {
        GetLogger().LogFatal() << "Caught exception:" << ex.what();
    } catch (...) {
        GetLogger().LogFatal() << "Caught unknown exception";
    }

    GetLogger().LogInfo().Flush();

    return EXIT_FAILURE;
}

void ExecutionManager::TerminateAllProcesses(bool kill)
{
    for (auto process : executedProcesses_) {
        if (kill) {
            process->Kill();
        } else {
            process->Term();
        }
    }
    std::chrono::nanoseconds waitForTermination = manifest_->GetDefaultProcessTimeout().GetExitTimeout();
    std::this_thread::sleep_for(waitForTermination);
    processCommunicator_.CheckForTerminatedProcesses();
    auto it = executedProcesses_.begin();
    while (it != executedProcesses_.end()) {
        if ((*it)->GetState() == ProcessState::kTerminated) {
            it = executedProcesses_.erase(it);
        } else {
            it++;
        }
    }

    systemComponents_.TerminateDaemons();
}

void ExecutionManager::EnterUnrecoverableState()
{
    // pre-cleanup:
    // clear all processed SetState Requests and set flag for ongoing state transitions to false.
    /// @uptrace{SWS_EM_02032, cc396a408550cbd8526e7e65869b24adbad334d8}
    GetLogger().LogFatal() << "Execution Manager enters Unrecoverable State.";
    processedRequests_.clear();

    // try to terminate and then kill all processes until all are gone.
    /// @uptrace{SWS_EM_02033, 927a2954a7d90f7ca17d0262683d684f49c403db}
    TerminateAllProcesses(false);
    while (!executedProcesses_.empty()) {
        TerminateAllProcesses(true);
    }

    // post cleanup:
    // set PlatformState to kUnrecoverableState.
    /// @uptrace{SWS_EM_02034, 2857bbc2415e4a2b2d5f3957ab72961ad01d1482}
    platformState_ = PlatformStates::kUnrecoverableState;
    std::cerr << "Execution Manager is in Unrecoverable state." << std::endl;
}

void ExecutionManager::Run()
{
    GetLogger().LogInfo() << "Performing initial switch to Machine State Startup.";

    /// @uptrace{SWS_EM_01023, 90f7183df7ddd54970a0bb39601414e82ce4bb32}
    StartStateTransition(startupRequest_);
    startupState_ = StartupState::kInProgress;

    while (PlatformStates::kRunning == platformState_) {

        // Receive Execution State reports (kRunning) and update related processes.
        ProcessExecutionStateReports();

        // Refresh FGs states in case of unexpected termination of a process
        CheckAndHandleFailedFunctionGroups();

        // Receive requests from StateClient and execute them.
        //     - the requests are processed synchronously because we need to return their results;
        //     - process errors are detected, reported and handled in CheckProcesses().
        stateClientHandler_.ProcessStateClientRequests();

        // Process any ongoing State Transitions
        ProcessStateTransitions();

        if (executedProcesses_.empty()) {
            GetLogger().LogWarn() << "There are no more child processes.";
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }

    if (platformState_ == PlatformStates::kUnrecoverableState) {
        RevertRedirection();
        while (true) {
            std::cerr << "Execution Manager is in Unrecoverable State." << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(30));
        }
    }

    systemComponents_.TerminateDaemons();

    GetLogger().LogInfo() << "Execution Manager is stopping.";
}

std::shared_ptr<Process> ExecutionManager::FindProcess(pid_t pid) const
{
    auto hasPid = [pid](const std::shared_ptr<Process> process) { return process->GetPid() == pid; };

    const auto it = std::find_if(executedProcesses_.cbegin(), executedProcesses_.cend(), hasPid);

    if (it == executedProcesses_.cend()) {
        GetLogger().LogWarn() << "Failed to find a process with id" << pid;
        return nullptr;
    }

    return *it;
}

void ExecutionManager::Initialize()
{
    GetLogger().LogInfo() << "Start of Execution Manager initialization.";

    MountSysDirs();

    LoadMachineConfiguration();

    InitializeCgroups();

    LoadExecutionManifests();

    InitializeFindProcess();

    if (!systemComponents_.RunNetworkInitialization()) {
        GetLogger().LogFatal()
            << "Execution Manager failed to properly initialize the network. Entering Unrecoverable state.";
        EnterUnrecoverableState();
        return;
    }

    if (!systemComponents_.StartDaemons()) {
        GetLogger().LogFatal()
            << "Execution Manager failed to start the system component applications. Entering Unrecoverable state.";
        systemComponents_.TerminateDaemons();
        EnterUnrecoverableState();
        return;
    } else {
        systemComponentsPids_ = systemComponents_.GetSystemComponentPids();
    }

    GetLogger().LogInfo() << "Initialization finished";
}

void ExecutionManager::ProcessStateTransitions()
{
    auto it = processedRequests_.begin();
    while (it != processedRequests_.end()) {
        TransitionState transitionState = ProcessStateTransition(*it);

        if (transitionState == TransitionState::kFinished) {
            if (startupState_ == StartupState::kInProgress && it->state == config::kStateMachineStartup) {
                startupState_ = StartupState::kSuccessful;
                GetLogger().LogDebug()
                    << "Finished self initiated Startup transition. Removing from list of processed requests.";
            } else {
                GetLogger().LogDebug() << "Finished with SetStateRequest from StateClient"
                                       << it->requestor->GetName() + "."
                                       << "Removing from list of processed requests.";
            }
            it = processedRequests_.erase(it);
            continue;
        }

        ++it;
    }
}

void ExecutionManager::StartStateTransition(const ProcessedSetStateRequest& stateRequest)
{
    processedRequests_.emplace_back(stateRequest);
}

TransitionState ExecutionManager::ProcessStateTransition(ProcessedSetStateRequest& processedRequest)
{
    const StateClientImpl::SetStateRequest& request = processedRequest.request;
    std::shared_ptr<Process> requestor = processedRequest.requestor;

    const bool isMachineStateChange = request.change.functionGroupName == kMachineFunctionGroupName;
    const bool isMachineOffRequest = isMachineStateChange && config::kStateOff == request.change.newStateName;
    if (isMachineOffRequest) {
        /// @uptrace{SWS_EM_02549, 561714cde8d7828a7e2f14eb4d9f30ace84a8bfe}
        StateClientImpl::SetStateResponse response{StateClientImpl::SetStateResponse::Status::kInvalid, {}};
        GetLogger().LogError() << "MachineFG cannot be switched to Off state. Transition rejected.";

        stateClientHandler_.SendSetStateResponse(requestor, response, request.responseTimeout);
        return TransitionState::kFinished;
    }

    const bool isMachineVerifyRequest = isMachineStateChange && request.change.newStateName == "Verify";
    if (isMachineVerifyRequest) {
        GetLogger().LogWarn()
            << "Received request for MachineFG state Verify. This is currently not supported. Ignoring the request.";
        StateClientImpl::SetStateResponse response{
            StateClientImpl::SetStateResponse::Status::kIgnored, {StateClientImpl::StateChangeStatus::kFailed}};

        stateClientHandler_.SendSetStateResponse(requestor, response, request.responseTimeout);
        return TransitionState::kFinished;
    }

    const bool isShutdownRequest = isMachineStateChange && config::kStateMachineRestart == request.change.newStateName;
    const bool isRestartRequest = isMachineStateChange && config::kStateMachineShutdown == request.change.newStateName;
    if (isShutdownRequest || isRestartRequest) {

        GetLogger().LogInfo() << "Got Shutdown or Restart request" << requestor->GetName();

        // Switch all function group to state Off, report to the client and
        // switch MachineState to Shutdown/Restart state
        for (const auto& group : functionGroupHandler_.GetFunctionGroups()) {
            if (group.second.GetName() != kMachineFunctionGroupName) {
                StateClientImpl::StateChange offRequest{group.second.GetName(), config::kStateOff};
                ProcessedSetStateRequest processedOffRequest{};
                processedOffRequest.request.change = offRequest;
                stateChangeHandler_.SetCompleteState(processedOffRequest);
            }
        }

        // Reply the client with status Accepted
        StateClientImpl::SetStateResponse response{
            StateClientImpl::SetStateResponse::Status::kAccepted, {StateClientImpl::StateChangeStatus::kSuccess}};

        stateClientHandler_.SendSetStateResponse(requestor, response, request.responseTimeout);

        ProcessedSetStateRequest machineFGRequest
            = ProcessedSetStateRequest(kMachineFunctionGroupName, request.change.newStateName);

        // Set the machine state
        stateChangeHandler_.SetCompleteState(machineFGRequest);

        // Indicate that Run() should exit its loop
        platformState_ = isShutdownRequest ? PlatformStates::kShuttingdown : PlatformStates::kRestarting;
        return TransitionState::kFinished;
    }

    const bool isVerifyRequest = request.change.newStateName == "Verify";
    if (isVerifyRequest && !processedRequest.reparsingIsHandled) {
        GetLogger().LogInfo() << "Received Verify request for FunctionGroup" << request.change.functionGroupName;
        GetLogger().LogInfo() << "First, reparse the Execution Manifests.";

        ara::core::Result<void> reparsingResult = ReparseManifests();
        processedRequest.reparsingIsHandled = true;
        if (!reparsingResult) {
            GetLogger().LogError()
                << "Reparsing of Execution Manifests was not successful. Ignoring the Verify request.";
            StateClientImpl::SetStateResponse response{
                StateClientImpl::SetStateResponse::Status::kFailed, {StateClientImpl::StateChangeStatus::kFailed}};

            stateClientHandler_.SendSetStateResponse(requestor, response, request.responseTimeout);
            return TransitionState::kFinished;
        }

        GetLogger().LogInfo() << "Reparsing successful. Proceeding with Verify request.";
    }

    ara::core::Optional<StateClientImpl::SetStateResponse> completedSetState
        = stateChangeHandler_.SetState(processedRequest);
    if (!completedSetState) {
        return TransitionState::kInProgress;
    }

    if (isMachineStateChange && request.change.newStateName == config::kStateMachineStartup) {
        /// @uptrace{SWS_EM_02241, fdfa59aeeb4e24772298282aaf0eb7d347bd70d2}
        if (processedRequest.stateFailureOccured || processedRequest.timeoutOccured
            || processedRequest.unexpectedTerminationOnEnterOccured) {
            startupState_ = StartupState::kFailed;
        }

        bool getInitialMachineStateTransitionInquiryExists = startupRequest_.requestor != nullptr;
        if (getInitialMachineStateTransitionInquiryExists) {
            StateClientImpl::GetInitialMachineStateTransitionResponse response;
            response.status = StateClientImpl::GetInitialMachineStateTransitionResponse::Status::kSuccess;

            if (startupState_ == StartupState::kFailed) {
                response.status = StateClientImpl::GetInitialMachineStateTransitionResponse::Status::kFailed;
            }

            GetLogger().LogInfo() << "Sending a GetInitialMachineStateTransition response";
            stateClientHandler_.SendGetInitialMachineStateTransitionResponse(startupRequest_.requestor, response);
        }

        if (startupState_ == StartupState::kFailed) {
            /// @uptrace{SWS_EM_02555, d1f6ff9847cc765bd9e2c0f8ccb279402028606e}
            EnterUnrecoverableState();
        }
        return TransitionState::kFinished;
    }

    stateClientHandler_.SendSetStateResponse(requestor, *completedSetState, request.responseTimeout);
    return TransitionState::kFinished;
}

void ExecutionManager::InitializeFindProcess()
{
    GetLogger().LogInfo() << "Initialize FindProcessWrapper.";
    findProcess_ = std::make_unique<ara::exec::internal::findprocess::EmFindProcessWrapper>();
    if (!findProcess_->Initialize(executablesHandler_->GetListOfExecutables())) {
        findProcess_.reset();
    }
}

void ExecutionManager::ProcessExecutionStateReports()
{
    if (!executedProcesses_.empty()) {
        processCommunicator_.ProcessExecutionStateReports();
    }
}

void ExecutionManager::CheckAndHandleFailedFunctionGroups()
{
    ara::core::Vector<ara::core::String> failedFunctionGroups
        = functionGroupHandler_.LookForUnexpectedTerminations(processedRequests_);

    for (const ara::core::String& failedFunctionGroup : failedFunctionGroups) {
        stateClientHandler_.NotifyUndefinedState(functionGroupHandler_.GetFunctionGroups().at(failedFunctionGroup));
    }
}

void ExecutionManager::LoadMachineConfiguration()
{
    GetLogger().LogInfo() << "Loading Machine Manifest.";

    if (trustedPlatform_->IsTrustAnchorAvailable()) {
        if (!trustedPlatform_->CheckTrustAnchor()) {
            EnterUnrecoverableState();
        }

        /// @uptrace{SWS_EM_02300, 507c9949fb5e4faac5d1a2fb04fa49ecd62fafe6}
        if (!trustedPlatform_->CheckMachineManifest()) {
            /// @uptrace{SWS_EM_02306, 800a6c246fbde1422d5a12a963853b475e6a04c4}
            EnterUnrecoverableState();
        }
    }

    manifest_.reset(new config::MachineManifest((rootPath_ + kMachineManifestPath).c_str()));

    const ara::core::Vector<config::State>& machineStates = manifest_->GetMachineStates();
    if (machineStates.empty()) {
        GetLogger().LogFatal() << "Invalid definition of Machine States! Check Machine State configuration!";
        throw Exception("Invalid configuration");
    }
    functionGroupHandler_.InitializeFunctionGroups(manifest_->GetFunctionGroups(), machineStates);
    machineSpecificEnvironmentVariables_ = manifest_->GetEnvironmentVariables();
    trustedPlatform_->SetExecutableLaunchBehavior(manifest_->GetTrustedPlatformExecutableLaunchBehavior());

    GetLogger().LogInfo() << "Loading Machine Manifest finished.";
}

ara::core::Result<void> ExecutionManager::LoadExecutionManifests()
{
    ExecutablesParser executablesParser(
        rootPath_, ucmProcessesFilePath, manifest_->GetDefaultProcessTimeout(), trustedPlatform_);

    executablesHandler_ = std::make_unique<ExecutablesHandler>(
        functionGroupHandler_.GetFunctionGroups(), std::move(executablesParser), machineSpecificEnvironmentVariables_);

    ara::core::Result<void> parsingResult = executablesHandler_->ParseExecutionManifests();

    return parsingResult;
}

ara::core::Result<void> ExecutionManager::ReparseManifests()
{
    if (executablesHandler_ == nullptr) {
        GetLogger().LogError() << "ExecutablesHandler not properly initialized.";
        return ara::core::Result<void>{ExecManifestParsingErrc::kNotInitialized};
    }
    ara::core::Result<void> reparsingResult = executablesHandler_->ReparseExecutionManifests();

    return reparsingResult;
}

void ExecutionManager::InitializeCgroups()
{
    GetLogger().LogInfo() << "Initialize Cgroups";

    const ara::core::Vector<config::ResourceGroup>& resourceGroups = manifest_->GetResourceGroups();
    if (resourceGroups.empty()) {
        GetLogger().LogError() << "Invalid definition of Resource Groups! Check Resource Group configuration!";
        return;
    }

    // Initialize libcgroup
    int ret = cgroup_init();
    if (ret) {
        GetLogger().LogError() << "libcgroup initialization failed with" << cgroup_strerror(ret);
        return;
    }

    constexpr std::uint32_t cfsPeriodUs = 100000;
    std::uint32_t coreCount = std::thread::hardware_concurrency();
    const bool unknownCoreCount = (coreCount == 0);
    if (unknownCoreCount) {
        coreCount = 1;
    }
    GetLogger().LogInfo() << "Detected" << coreCount << "core(s).";

    const std::uint32_t timeAvailable = cfsPeriodUs * coreCount;
    std::uint32_t timeUsed = 0;

    for (const auto& resourceGroup : resourceGroups) {

        cgroup* new_cgroup = cgroup_new_cgroup(resourceGroup.GetName().c_str());
        if (!new_cgroup) {
            GetLogger().LogError() << "Cannot create new cgroup" << resourceGroup.GetName();
            continue;
        }

        // set cpu limits
        cgroup_controller* cgc_cpu = cgroup_add_controller(new_cgroup, "cpu");
        if (!cgc_cpu) {
            GetLogger().LogError() << "The cgroup" << resourceGroup.GetName() + ":"
                                   << "CPU controller cannot be added";
            continue;
        }

        const float cpuUsage = resourceGroup.GetCpuUsage() * 0.01f;
        const std::uint32_t timeForGroup = cpuUsage * timeAvailable;
        timeUsed += timeForGroup;
        if (timeUsed > timeAvailable) {
            GetLogger().LogWarn() << "Not enough CPU capacity available for resource group"
                                  << resourceGroup.GetName() + ".";
        }

        ret = cgroup_add_value_uint64(cgc_cpu, "cpu.cfs_period_us", cfsPeriodUs);
        if (ret) {
            GetLogger().LogWarn() << "The cgroup" << resourceGroup.GetName() + ":"
                                  << "cannot add value to cpu.cfs_period_us";
        }

        ret = cgroup_add_value_uint64(cgc_cpu, "cpu.cfs_quota_us", timeForGroup);
        if (ret) {
            GetLogger().LogWarn() << "The cgroup" << resourceGroup.GetName() + ":"
                                  << "cannot add value to cpu.cfs_quota_us";
        }

        // set memory limits
        cgroup_controller* cgc_mem = cgroup_add_controller(new_cgroup, "memory");
        if (!cgc_mem) {
            GetLogger().LogError() << "The cgroup" << resourceGroup.GetName() + ":"
                                   << "memory controller cannot be added";
            continue;
        }

        ret = cgroup_add_value_int64(cgc_mem, "memory.limit_in_bytes", resourceGroup.GetMemUsage());
        if (ret) {
            GetLogger().LogWarn() << "The cgroup" << resourceGroup.GetName() + ":"
                                  << "cannot add value to memory.limit_in_bytes";
        }

        // create new cgroup
        ret = cgroup_create_cgroup(new_cgroup, 1);
        if (ret) {
            GetLogger().LogError() << "The cgroup" << resourceGroup.GetName() + ":"
                                   << "create cgroup failed with " << cgroup_strerror(ret);
            continue;
        }
        cgroup_free(&new_cgroup);
    }

    // special handling for Resource group EM
    // TODO: The configuration of the Execution Manager should be read out of an own configuration file - not
    // manifest
    cgroup* cgroupExec = cgroup_new_cgroup("Resource group EM");
    if (!cgroupExec) {
        GetLogger().LogError() << "Cannot create cgroup Resource group EM";
        return;
    }

    // if not exists create new one
    if (cgroup_get_cgroup(cgroupExec)) {
        GetLogger().LogWarn() << "Resource group Execution Manager doesn't exist. Create one with default values";

        // set cpu default limits
        cgroup_controller* cgcCpuExec = cgroup_add_controller(cgroupExec, "cpu");
        if (!cgcCpuExec) {
            GetLogger().LogError() << "A cgroup Resource group cpu controller cannot be added";
            return;
        }

        const float cpuUsage = 0.90f;
        const std::uint32_t timeForGroup = cpuUsage * timeAvailable;
        if (timeUsed > timeAvailable) {
            GetLogger().LogWarn() << "Not enough CPU capacity available for resource group EM.";
        }

        ret = cgroup_add_value_uint64(cgcCpuExec, "cpu.cfs_period_us", cfsPeriodUs);
        if (ret) {
            GetLogger().LogWarn() << "The cgroup for EM:"
                                  << "cannot add value to cpu.cfs_period_us";
        }

        ret = cgroup_add_value_uint64(cgcCpuExec, "cpu.cfs_quota_us", timeForGroup);
        if (ret) {
            GetLogger().LogWarn() << "A cgroup Resource group cannot add value to cpu.cfs_quota_us";
        }

        // set memory default limits
        cgroup_controller* cgcMemExec = cgroup_add_controller(cgroupExec, "memory");
        if (!cgcMemExec) {
            GetLogger().LogError() << "A cgroup Resource group memory controller cannot be added";
            return;
        }

        ret = cgroup_add_value_int64(cgcMemExec, "memory.limit_in_bytes", 500000000);
        if (ret) {
            GetLogger().LogWarn() << "A cgroup Resource group cannot add value to memory.limit_in_bytes";
        }

        ret = cgroup_create_cgroup(cgroupExec, 1);
        if (ret) {
            GetLogger().LogError() << "Creating of resource group Execution Manager failed with"
                                   << cgroup_strerror(ret);
            return;
        }
    }
    ret = cgroup_attach_task(cgroupExec);
    if (ret) {
        GetLogger().LogError() << "ExecutionManager: attach cgroup failed with" << cgroup_strerror(ret);
        return;
    }
    cgroup_free(&cgroupExec);

    GetLogger().LogInfo() << "Initialize Cgroups - done";
}

void ExecutionManager::PrepareStateClientIpcDir()
{
    if (::mkdir(kStateClientIpcFilesPath, 0644) != 0) {
        if (errno != EEXIST) {
            GetLogger().LogError() << "Failed to create directory:" << kStateClientIpcFilesPath
                                   << "due to error:" << strerror(errno);
        } else {
            // the directory already exists, remove ipc files if any exists there
            DIR* directoryStream = ::opendir(kStateClientIpcFilesPath);

            while (true) {
                dirent* nextFile = ::readdir(directoryStream);

                if (nextFile == nullptr) {
                    break;
                }

                const ara::core::String filePath(
                    (ara::core::String(kStateClientIpcFilesPath) + "/") + nextFile->d_name);
                std::remove(filePath.c_str());
            }

            ::closedir(directoryStream);
        }
    }
}

void ExecutionManager::MountSysDirs()
{
    FilesysInit fileSystem;

    fileSystem.Initialize();
    fileSystem.MountSysDirs();
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
