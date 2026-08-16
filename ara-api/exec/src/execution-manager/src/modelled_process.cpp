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

#include "ara/exec/internal/modelled_process.h"
#include "ara/exec/internal/exception.h"
#include "ara/exec/internal/logger.h"
#include "ara/exec/internal/constant.h"
#include "ara/exec/internal/redirect_process_output.h"
#include "ara/exec/internal/config/execution_manifest.h"
#include "ara/exec/internal/findprocess/em_find_process_wrapper.h"
#include "ara/exec/internal/serialization.h"
#include "ara/exec/internal/posix_interface.h"

#include "ara/core/abort.h"
#include "ara/core/vector.h"
#include "ara/core/string.h"

#include <chrono>
#include <csignal>
#include <fcntl.h>
#include <poll.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <sys/prctl.h>
#include <unistd.h>

namespace ara
{
namespace exec
{
namespace internal
{

using ara::exec::ExecutionState;

namespace
{

typedef std::conditional<std::chrono::high_resolution_clock::is_steady,
    std::chrono::high_resolution_clock,
    std::chrono::steady_clock>::type SteadyClock;

std::int64_t GetTimeSinceEpochInNs()
{
    return static_cast<std::chrono::nanoseconds>(SteadyClock::now().time_since_epoch()).count();
}

ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger = ara::log::CreateLogger("MPR", "ModelledProcess", ara::exec::internal::kLogLevel);
    return logger;
}

/// @brief Check if scheduling priority is within the implementation limits
///
/// Check if a scheduling priority is within the implementation limits
/// for a particular scheduling policy
///
/// @param absolutePriority the requested scheduling priority
/// @param policy the requested scheduling policy
/// @return true if priority is within limits, false otherwise
///
bool IsPriorityWithinLimits(uint32_t absolutePriority, int policy)
{
    // sched_priority ranges from 0 to 99 on Linux
    if (absolutePriority > 99) {
        return false;
    }

    int priority = static_cast<int>(absolutePriority);

    int minPriority = sched_get_priority_min(policy);
    int maxPriority = sched_get_priority_max(policy);

    if ((minPriority == -1) || (maxPriority == -1)) {
        return false;
    }

    if ((priority < minPriority) || (priority > maxPriority)) {
        return false;
    }

    return true;
}

/// @brief Check if core affinity configuration is valid and get the correct cpu_set
///
/// Check if core affinity configuration is valid and get correct cpu_set for
/// core affinity setting
///
/// @param cpu_set core affinity mask for sched_setaffinity()
/// @param coreAffinityShallRunOn core ids the process should run on
/// @param coreAffinityShallNotRunOn core ids the process should not run on
/// @return true if cpu_set is available, false otherwise
///
bool GetCpuSetFromConfig(cpu_set_t& cpu_set,
    const ara::core::Vector<std::uint32_t>& coreAffinityShallRunOn,
    const ara::core::Vector<std::uint32_t>& coreAffinityShallNotRunOn)
{
    // ShallRunOn and ShallNotRunOn config not exist
    if (coreAffinityShallRunOn.empty() && coreAffinityShallNotRunOn.empty()) {
        return false;
    }
    // ShallRunOn and ShallNotRunOn config can not exist at the same time
    if ((!coreAffinityShallRunOn.empty()) && (!coreAffinityShallNotRunOn.empty())) {
        GetLogger().LogError() << "ShallRunOn and ShallNotRunOn config can not exist at the same time.";
        return false;
    }
    if (!coreAffinityShallRunOn.empty()) {
        // coreAffinityShallRunOn has data
        CPU_ZERO(&cpu_set);
        // Set cpu base on coreAffinityShallRunOn
        for (std::uint32_t cpu_id : coreAffinityShallRunOn) {
            if (cpu_id < CPU_SETSIZE) {
                CPU_SET(int(cpu_id), &cpu_set);
            } else {
                GetLogger().LogError() << "Invalid cpu id:" << cpu_id << "in ShallRunOn config.";
                return false;
            }
        }
    } else {
        // Otherwise set cpu base on coreAffinityShallNotRunOn
        // Make all cpu available because we do not know which cpu is available
        for (int i = 0; i < CPU_SETSIZE; i++) {
            CPU_SET(i, &cpu_set);
        }
        // Set cpu base on coreAffinityShallNotRunOn
        for (std::uint32_t cpu_id : coreAffinityShallNotRunOn) {
            if (cpu_id < CPU_SETSIZE) {
                CPU_CLR(int(cpu_id), &cpu_set);
            } else {
                GetLogger().LogError() << "Invalid cpu id:" << cpu_id << "in ShallNotRunOn config.";
                return false;
            }
        }
    }
    return true;
}

int GetSchedulingPolicyFromString(ara::core::String const& policy)
{
    if ((policy == "SCHED_RR") || (policy == "Round Robin") || (policy == "SCHEDULING-POLICY-ROUND-ROBIN")) {
        /// @uptrace{SWS_EM_01042, 85999364f7e73e210ba4718e719ad9d0479e925b}
        return SCHED_RR;
    } else if ((policy == "SCHED_FIFO") || (policy == "FIFO") || (policy == "SCHEDULING-POLICY-FIFO")) {
        /// @uptrace{SWS_EM_01041, f460330e7f6c501de76c0ef2b1568397938d3da3}
        return SCHED_FIFO;
    } else {
        /// @uptrace{SWS_EM_01043, 3b22d255a22ecc7557fb6b6969ecbff283e96022}
        return SCHED_OTHER;
    }
}

ara::core::String GetProcessStateString(ProcessState state)
{
    ara::core::String str;
    switch (state) {
    case ProcessState::kIdle:
        str = "kIdle";
        break;
    case ProcessState::kStarting:
        str = "kStarting";
        break;
    case ProcessState::kRunning:
        str = "kRunning";
        break;
    case ProcessState::kTerminating:
        str = "kTerminating";
        break;
    case ProcessState::kTerminated:
        str = "kTerminated";
        break;
    default:
        GetLogger().LogError() << "Invalid value of enum ProcessState";
        str = "Invalid";
        break;
    }
    return str;
}

ara::core::String GetTerminationCauseString(TerminationCause termination)
{
    ara::core::String str;
    switch (termination) {
    case TerminationCause::kNormalExit:
        str = "kNormalExit";
        break;
    case TerminationCause::kAbnormalExit:
        str = "kAbnormalExit";
        break;
    default:
        str = "kUnknown";
        break;
    }
    return str;
}

}  // namespace

/// @uptrace{SWS_EM_01002, d1bba1cd4367107de3bdcc2fffe1bf2b692907bf}
ModelledProcess::ModelledProcess(const ara::core::String& installDir,
    const ara::core::String& executablePath,
    const ara::core::String& executableName,
    const config::ExecutionManifest& manifest,
    const config::StartupConfiguration& startupConfig,
    const ara::core::Vector<ara::core::String>& machineSpecificEnvironmentVariables,
    std::shared_ptr<POSIXInterface> posix)
    : prefix_(installDir)
    , executablePath_(executablePath)
    , executableName_(executableName)
    , configShortName_(startupConfig.GetConfigShortName())
    , executionError_(startupConfig.executionError_)
    , functionClusterAffiliation_(manifest.GetFunctionClusterAffiliation())
    , manifest_(manifest)
    , numberOfRestartAttempts_(manifest.GetNumberOfRestartAttempts())
    , pid_(0)
    , schedulingPolicy_(startupConfig.GetSchedulingPolicy())
    , schedulingPriority_(startupConfig.GetSchedulingPriority())
    , coreAffinityShallRunOn_(manifest.GetCoreAffinityShallRunOn())
    , coreAffinityShallNotRunOn_(manifest.GetCoreAffinityShallNotRunOn())
    , reportingBehavior_(manifest.GetReportingBehavior())
    , termination_(TerminationCause::kNormalExit)
    , terminationBehavior_(GetTermationBehaviorFromString(startupConfig.terminationBehaviorString_))
    , state_(ProcessState::kIdle)
    , enterTimestamp_(0)
    , exitTimestamp_(0)
    , isPlatformApp_(false)
    , isPremapped_(manifest.IsPreMapped())
    , execStatePipe_(false)
    , execStateResponsePipe_(true)
    , stateClientRequestPipe_(false)
    , stateClientResponsePipe_(true)
    , execStatePipeOutput_(execStatePipe_.GetReadEndFd())
    , execStatePipeInput_(execStateResponsePipe_.GetWriteEndFd())
    , stateClientRequestPipeOutput_(stateClientRequestPipe_.GetReadEndFd())
    , stateClientResponsePipeInput_(stateClientResponsePipe_.GetWriteEndFd())
    , posix_(posix)
{
    isPlatformApp_ = manifest.IsPlatformApplication();

    enterExitTimeout_ = startupConfig.GetEnterExitTimeout();
    memoryUsage_ = startupConfig.GetMemoryUsage();

    arguments_.AddArgument(executablePath_);  ///< @uptrace{SWS_EM_01072, 38138bc3e76baa5ca5bb8c41fd10a3bdf9aab436}
    /// @uptrace{SWS_EM_01078, ed9c43704e51db15a4583ccd1c9495bde04fb368}
    for (const ara::core::String& argument : startupConfig.GetArguments()) {
        arguments_.AddArgument(argument);
    }

    /// @uptrace{SWS_EM_02248, c8fd456fa46dca8be4c9556f57d211bcf44b843b}
    environment_ = machineSpecificEnvironmentVariables;
    ara::core::Vector<ara::core::String> environmentVariablesFromExecutionManifest = startupConfig.GetEnvironment();
    environment_.insert(environment_.end(),
        environmentVariablesFromExecutionManifest.begin(),
        environmentVariablesFromExecutionManifest.end());

    // check whether Environment Variables have a value set.
    for (std::size_t i = 0; i < environment_.size(); i++) {
        std::size_t pos = environment_[i].find('=');
        if (pos != ara::core::String::npos) {
            GetLogger().LogVerbose() << "Modelled Process" << GetName()
                                     << "has Process specific Environment Variable with key and value set.";
            continue;
        }
        /// @uptrace{SWS_EM_02249, c3a6b5ec80a54f45d5f0597de46160d49875b548}
        GetLogger().LogDebug() << "Modelled Process" << GetName()
                               << "has Environment Variable with no value set. Setting empty string as value.";
        environment_[i] = environment_[i] + "= ";
    }

    const ara::core::Vector<ara::core::String>& dependencies = startupConfig.GetExecutionDependencies();
    for (const auto& dependency : dependencies) {
        std::size_t pos = dependency.find('.');
        if (pos == ara::core::String::npos) {
            // If not assume RUNNING state
            dependencies_.insert(std::pair<ara::core::String, ProcessState>(dependency, ProcessState::kRunning));
        } else {
            // Extended dependency format
            const ara::core::String application_name = dependency.substr(0, pos);
            const ara::core::String application_state = dependency.substr(pos + 1, ara::core::String::npos);

            static const ara::core::Map<ara::core::String, ProcessState> kAapplicationStateMap{
                {"Idle", ProcessState::kIdle},
                {"Starting", ProcessState::kStarting},
                {"Running", ProcessState::kRunning},
                {"Terminating", ProcessState::kTerminating},
                {"Terminated", ProcessState::kTerminated}};

            if (kAapplicationStateMap.count(application_state) == 1) {
                const ProcessState& process_state = kAapplicationStateMap.at(application_state);
                dependencies_.insert(std::pair<ara::core::String, ProcessState>(application_name, process_state));
            } else {
                GetLogger().LogError() << "Modelled Process" << GetName() << "has invalid dependency specified."
                                       << "Default dependency state used instead, check state configuration!";
                dependencies_.insert(
                    std::pair<ara::core::String, ProcessState>(application_name, ProcessState::kRunning));
            }
        }
    }

    // map resource group from Execution Manifest file to internal structure
    const char* resource_group_name = startupConfig.GetResourceGroup().c_str();
    GetLogger().LogDebug() << executablePath_ + ":"
                           << "get resource group" << resource_group_name;

    cgroup_ = cgroup_new_cgroup(resource_group_name);
    if (!cgroup_) {
        GetLogger().LogError() << executablePath_ + ":"
                               << "cannot create new cgroup" << resource_group_name;
    }

    int ret = cgroup_get_cgroup(cgroup_);
    if (ret) {
        GetLogger().LogError() << executablePath_ + ":"
                               << "get cgroup failed with" << cgroup_strerror(ret);
    }
}

ModelledProcess::ModelledProcess(ModelledProcess&& other)
    : prefix_(std::move(other.prefix_))
    , executablePath_(std::move(other.executablePath_))
    , executableName_(std::move(other.executableName_))
    , executionError_(other.executionError_)
    , manifest_(std::move(other.manifest_))
    , pid_(other.pid_)
    , termination_(other.termination_)
    , state_(other.state_)
    , enterTimestamp_(other.enterTimestamp_)
    , exitTimestamp_(other.exitTimestamp_)
    , isPlatformApp_(other.isPlatformApp_)
    , execStatePipe_(std::move(other.execStatePipe_))
    , execStateResponsePipe_(std::move(other.execStateResponsePipe_))
    , stateClientRequestPipe_(std::move(other.stateClientRequestPipe_))
    , stateClientResponsePipe_(std::move(other.stateClientResponsePipe_))
    , execStatePipeOutput_(execStatePipe_.GetReadEndFd())
    , execStatePipeInput_(execStateResponsePipe_.GetWriteEndFd())
    , stateClientRequestPipeOutput_(stateClientRequestPipe_.GetReadEndFd())
    , stateClientResponsePipeInput_(stateClientResponsePipe_.GetWriteEndFd())
    , posix_(std::move(other.posix_))
{ }

ModelledProcess::~ModelledProcess()
{
    cgroup_free(&cgroup_);
}

bool ModelledProcess::Start()
{
    if (pid_ != 0) {
        GetLogger().LogError() << "EM tries to, but cannot start a process that is already running.";
        return false;
    }
    GetLogger().LogInfo() << "Starting executable" << executablePath_;

    ara::core::Optional<int> childPid = CreateProcess();
    if (!childPid.has_value()) {
        return false;
    }
    UpdateStartData(*childPid);

    GetLogger().LogInfo() << "Forked child:" << executablePath_ << "with PID" << pid_;
    GetLogger().LogInfo().Flush();
    return true;
}

ara::core::Optional<int> ModelledProcess::CreateProcess()
{
    ProcessParameter parameter;
    if (!PrepareInParent(parameter)) {
        return {};
    }

    int pid = posix_->fork();
    if (pid < 0) {
        GetLogger().LogError() << "Function fork() failed, errno:" << errno;
        CloseTemporaryFDs();
        return {};
    }

    bool isChildProcess = pid == 0;
    if (isChildProcess) {
        GetLogger().LogInfo() << "Child" << GetName() << GetPid() << "started";
        PrepareInChild(parameter);

        // Execute the executable with the specified arguments
        const char* childPath = executablePath_.c_str();
        char* const* childArgv = const_cast<char* const*>(arguments_.GetArgv());
        posix_->execv(childPath, childArgv);

        // When execv() is successful, the current process is replaced by the child.
        // Otherwise, the following code will be reached.
        HandleFailedStartAndAbort();
    }

    // The parent process
    CloseTemporaryFDs();

    /// @uptrace{SWS_EM_02109, 609d6eeeb08216f570b595fbe84959efe98ebdef}
    if (isPremapped_) {
        if (msync(parameter.preMappedMemory, parameter.preMappedSize, MS_SYNC) == -1) {
            GetLogger().LogInfo() << "msync failed.";
        }

        if (munmap(parameter.preMappedMemory, parameter.preMappedSize) == -1) {
            GetLogger().LogInfo() << "munmap failed.";
        }
    }
    return pid;
}

bool ModelledProcess::PrepareInParent(ProcessParameter& parameter)
{
    // These file descriptors will be inherited
    if (!CreateTemporaryFDs()) {
        return false;
    }

    // Prepare cpu_set for core affinity setting.
    parameter.isCpuSetAvailable
        = GetCpuSetFromConfig(parameter.cpuSet, coreAffinityShallRunOn_, coreAffinityShallNotRunOn_);

    // Prepare scheduling policy and priority
    parameter.schedulingPolicy = GetSchedulingPolicyFromString(schedulingPolicy_);
    if (!IsPriorityWithinLimits(schedulingPriority_, parameter.schedulingPolicy)) {
        if (parameter.schedulingPolicy != SCHED_OTHER) {
            GetLogger().LogError() << "Error in requested priority for requested policy";
            return false;
        }
        GetLogger().LogWarn()
            << "Setting a priority for SCHED_OTHER is not supported. Will be set to the default value 0.";
        schedulingPriority_ = 0;
    }
    parameter.schedulingParameter = {0};
    parameter.schedulingParameter.sched_priority = static_cast<int>(schedulingPriority_);

    if (isPremapped_) {
        int fd = open(executablePath_.c_str(), O_RDONLY);
        if (fd == -1) {
            GetLogger().LogError() << "Creating a file descriptor for pre mapping failed.";
            return false;
        }

        parameter.preMappedSize = lseek(fd, 0, SEEK_END);
        void* address = nullptr;  // The OS will choose the location.
        const std::uint8_t fileOffset = 0;
        parameter.preMappedMemory = mmap(
            address, parameter.preMappedSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, fd, fileOffset);
        if (parameter.preMappedMemory == MAP_FAILED) {
            GetLogger().LogError() << "Pre mapping failed.";
            return false;
        }

        close(fd);
    }

    return true;
}

// candidate for no return
void ModelledProcess::PrepareInChild(const ProcessParameter& parameter)
{
    // The child will get a SIGHUP if its parent terminates
    posix_->prctl(PR_SET_PDEATHSIG, SIGHUP);

    // Close descriptors which will be used for ExecutionClient and StateClient
    CloseFDs();

    if (!CreateFDs()) {
        GetLogger().LogError() << "Failed to run child, errno" << errno << ". Aborting the failed child process.";
        ara::core::Abort();
        return;
    }

    // assign task to defined cgroup
    /// @uptrace{SWS_EM_02102, 5c8d33083da9f51dc92a4615a7fb28549fa899b0}
    /// @uptrace{SWS_EM_02103, 3bbc22939e45afe68713cff972891feb05e81018}
    int ret = cgroup_attach_task(cgroup_);
    if (ret) {
        GetLogger().LogError() << executablePath_ + ":"
                               << "attach cgroup failed with" << cgroup_strerror(ret);
    }

    // Change scheduling policy and priority
    /// @uptrace{SWS_EM_01014, 43252f0c27e806c34867699bd1fed9a0bbda4b5a}
    /// @uptrace{SWS_EM_01015, cd3006cdcb1797c14052528236c2acaafd178021}
    ret = posix_->sched_setscheduler(posix_->getpid(), parameter.schedulingPolicy, &parameter.schedulingParameter);
    if (ret) {
        GetLogger().LogError() << GetName() + ": sched_setscheduler failed with error code:" << ret;
    } else {
        GetLogger().LogInfo() << GetName() + ": Set process with schedPolicy:" << schedulingPolicy_
                              << " schedPriority:" << schedulingPriority_;
    }

    // Change core affinity
    /// @uptrace{SWS_EM_02104, 8a1890708965a258b5f4b0816e12f91f43a007eb}
    if (parameter.isCpuSetAvailable) {
        ret = posix_->sched_setaffinity(0, sizeof(parameter.cpuSet), &parameter.cpuSet);
        if (ret) {
            GetLogger().LogError() << GetName() << ": sched_setaffinity failed with errno:" << errno;
        }
    }

    const char* childWorkDir = prefix_.c_str();

    // Change working directory to application root
    if (posix_->chdir(childWorkDir) != 0) {
        GetLogger().LogFatal() << "Function chdir() failed for dir" << childWorkDir << ',' << "errno: " << errno
                               << ". Aborting the failed child process.";
        ara::core::Abort();
        return;
    }

    /// @uptrace{SWS_EM_02108, a54d181261384fa0a190a414786a70cfc338f4a8}
    if (memoryUsage_.has_value()) {
        struct rlimit limiter;
        limiter.rlim_cur = *memoryUsage_;
        limiter.rlim_max = *memoryUsage_;

        ret = setrlimit(RLIMIT_AS, &limiter);
        if (ret) {
            GetLogger().LogError() << GetName() + ": setrlimit failed with error code:" << ret;
        }
    }

    // Set environment variables
    /// @uptrace{SWS_EM_02246, ca680f411ae9785f611b551853be4ac08389f15b}
    /// @uptrace{SWS_EM_02247, 3b8c0cefd3f0858d7234b12b11ae8662aaefe186}
    posix_->clearenv();
    for (const auto& variable : environment_) {
        char* key = const_cast<char*>(variable.c_str());
        char* equals = std::strchr(key, '=');
        if (equals != nullptr) {
            *equals = '\0';
            char* value = equals + 1;
            posix_->setenv(key, value, 1);
        }
    }

    // Redirect terminal output for application to /var/redirected/<executableName_>
    // ara::exec::internal::RedirectProcessOutput(executableName_.c_str(), posix_);

    // TODO: it should be done in the parent process
    // Update pid lookup
    UpdateFindProcessLookup(posix_->getpid());
}

void ModelledProcess::UpdateStartData(int pid)
{
    /// @uptrace{SWS_EM_02400, 861ed7a393fdf6b468a17df53aa8b1a52390b0bf}
    pid_ = pid;
    enterTimestamp_ = GetTimeSinceEpochInNs();

    if (reportingBehavior_ == config::ExecutionManifest::ExecutionStateReportingBehavior::kDoesNotReport) {
        SetState(ProcessState::kRunning);  ///< @uptrace{SWS_EM_01402, 05207360f588393a90d8c51b4d032db2ec776d55}
    } else /* config::ExecutionManifest::ReportingBehavior::kReports */ {
        SetState(ProcessState::kStarting);  ///< @uptrace{SWS_EM_01003, b1242e7b7614f6168652cfcf2f6c70ba42947793}
    }
}

void ModelledProcess::HandleFailedStartAndAbort()
{
    GetLogger().LogFatal() << "Function execv() failed for executable" << executablePath_.c_str() << ','
                           << "errno:" << errno;

    // TODO: it should be done after wait_pid
    // Update pid lookup
    ResetFindProcessLookup(posix_->getpid());

    GetLogger().LogFatal() << "Aborting the failed child process.";
    ara::core::Abort();
}

void ModelledProcess::Term()
{
    if (ProcessState::kRunning == state_ || ProcessState::kStarting == state_) {
        SendSignal(SIGTERM);  ///< @uptrace{SWS_EM_01055, 05d7604f85b4e73579b2f4576cc980bd4998fdf1}
        exitTimestamp_ = GetTimeSinceEpochInNs();
    } else {
        GetLogger().LogInfo() << "Ignoring termination request because" << GetName() << "is already being terminated.";
    }
}

void ModelledProcess::Kill()
{
    if (ProcessState::kTerminated != state_ && ProcessState::kIdle != state_) {
        SendSignal(SIGKILL);
    } else {
        GetLogger().LogInfo() << "Ignoring kill request because process" << GetName() << "is not running.";
    }
}

void ModelledProcess::SendSignal(int signum)
{
    // Check whether the PID is valid. Otherwise we might kill the entire system
    if (0 == pid_) {
        GetLogger().LogError() << "Ignoring signal" << signum << "to" << executableName_
                               << "because the process does not exist";

        return;
    }

    GetLogger().LogInfo() << "Sending signal" << signum << "to" << executableName_ << pid_;

    int result(posix_->kill(pid_, signum));
    if (result != 0) {

        GetLogger().LogError() << "Signal" << signum << "to" << executableName_
                               << "was ignored because the process does not exist";

        pid_ = 0;
        /// @uptrace{SWS_EM_01006, e3ce6e5c004628426145abacf2130269db54f94d}
        SetState(ProcessState::kTerminated);
        SetTerminationCause(TerminationCause::kUnknown);
    } else {

        GetLogger().LogInfo() << "Signal" << signum << "to" << executableName_ << pid_ << "was successfully sent";

        if (signum == SIGTERM) {
            /// @uptrace{SWS_EM_01404, e265672a0ec967f1331621629b461bee9b4c9174}
            SetState(ProcessState::kTerminating);
        }
    }

    // PID lookup will not be update as the process may still be running.
    // In case the pid is reused any existing usage of the pid will be
    // removed.
}

void ModelledProcess::SetState(ProcessState state)
{
    if (state != state_) {
        GetLogger().LogInfo() << "Process" << executableName_ << "with pid" << pid_ << "changed its state from"
                              << GetProcessStateString(state_) << "to" << GetProcessStateString(state);
    }
    state_ = state;
}

void ModelledProcess::SetTerminationCause(TerminationCause termination)
{
    if (termination != termination_) {
        GetLogger().LogDebug() << "Process" << executableName_ << "with ID" << pid_
                               << "changed its termination cause from" << GetTerminationCauseString(termination_)
                               << "to" << GetTerminationCauseString(termination);
    }
    termination_ = termination;
}

ara::core::String ModelledProcess::GetName() const noexcept
{
    return executableName_;
}

std::uint32_t ModelledProcess::GetNumberOfRestartAttempts() const noexcept
{
    return numberOfRestartAttempts_;
}

pid_t ModelledProcess::GetPid() const noexcept
{
    return pid_;
}

ara::core::String ModelledProcess::GetExecutablePath() const noexcept
{
    return executablePath_;
}

std::uint32_t ModelledProcess::GetExecutionError() const noexcept
{
    return executionError_;
}

const ara::core::String& ModelledProcess::GetFunctionClusterAffiliation() const noexcept
{
    return functionClusterAffiliation_;
}

const Process::DependencyCollectionType& ModelledProcess::GetDependencies() const noexcept
{
    return dependencies_;
}

ProcessState ModelledProcess::GetState() const noexcept
{
    return state_;
}

TerminationCause ModelledProcess::GetTerminationCause() const noexcept
{
    return termination_;
}

bool ModelledProcess::IsEnterTimeoutOver() const
{
    /// @uptrace{SWS_EM_02253, 3b70e41963410dcb01a9ca5e076f2a7ec497992b}
    const auto& enterTimeoutOpt = enterExitTimeout_.GetEnterTimeout();
    if (enterTimeoutOpt.has_value()) {
        const auto& enterTimeout = (*enterTimeoutOpt).count();

        const auto& enterDuration = GetTimeSinceEpochInNs() - enterTimestamp_;

        if (ProcessState::kStarting == state_ && enterDuration > enterTimeout) {

            GetLogger().LogDebug() << "Detected enter timeout for process" << executableName_ + ","
                                   << "timeout:" << enterDuration << "ns";
            return true;
        }
    }

    return false;
}

bool ModelledProcess::IsExitTimeoutOver() const
{
    /// @uptrace{SWS_EM_01065, b989122b93742ef1e8f2e0a768ac099099db7022}
    const auto& exitTimeout = enterExitTimeout_.GetExitTimeout().count();
    const auto& exitDuration = GetTimeSinceEpochInNs() - exitTimestamp_;

    if (exitDuration > exitTimeout) {

        GetLogger().LogDebug() << "Detected exit timeout for process" << executableName_ + ","
                               << "timeout:" << exitDuration << "ns";
        return true;
    }

    return false;
}

bool ModelledProcess::IsPlatformApp() const noexcept
{
    return isPlatformApp_;
}

void ModelledProcess::SendMessageToExecutionClient(const ara::exec::ExecutionStateResponseStatus& responseStatus)
{
    ara::core::String packedResponse;

    PackExecutionStateReportResponse(responseStatus, packedResponse);
    PipeMessage responseMessage{ara::exec::internal::ExecutionClientOperation::kReportExecutionStateReponse,
        static_cast<std::uint32_t>(packedResponse.size()),
        {}};
    responseMessage.data.reserve(packedResponse.size());
    responseMessage.data.insert(responseMessage.data.cbegin(), packedResponse.cbegin(), packedResponse.cend());
    execStatePipeInput_.Write(responseMessage.header.tag, responseMessage.header.length, responseMessage.data.data());
}

void ModelledProcess::ProcessExecutionStateReport()
{
    std::unique_ptr<PipeMessage> message = execStatePipeOutput_.Read();
    if (nullptr == message) {
        return;
    }

    GetLogger().LogDebug() << "Got a message from" << executableName_ << pid_;

    if (message->header.tag != ::ara::exec::internal::ExecutionClientOperation::kReportExecutionState
        || message->header.length != sizeof(ExecutionState)) {

        GetLogger().LogError() << "Invalid Execution State message";
        return;
    }

    ara::exec::ExecutionStateResponseStatus responseStatus;

    const std::uint8_t executionState = message->data.front();

    if (reportingBehavior_ == config::ExecutionManifest::ExecutionStateReportingBehavior::kDoesNotReport) {
        responseStatus = ara::exec::ExecutionStateResponseStatus::kReportNotAllowed;
        SendMessageToExecutionClient(responseStatus);
        return;
    }

    /// @uptrace{SWS_EM_01004, 4cd0b4994b483cf3ef85f64b445267fd3159de56}
    if (executionState == static_cast<std::uint8_t>(ExecutionState::kRunning)) {
        if (state_ == ProcessState::kStarting) {
            SetState(ProcessState::kRunning);
            responseStatus = ara::exec::ExecutionStateResponseStatus::kSuccess;
        } else {
            GetLogger().LogError() << "Invalid ExecutionState Running report as process" << GetName()
                                   << "is not in Starting Process state.";
            /// @uptrace{SWS_EM_02243, 0bfa74b9f4952e113040a7402816e7d71715dd79}
            responseStatus = ara::exec::ExecutionStateResponseStatus::kInvalidTransition;
        }
    } else {
        GetLogger().LogError() << "Broken Execution State message:" << executionState;
        responseStatus = ara::exec::ExecutionStateResponseStatus::kInvalidReport;
    }

    SendMessageToExecutionClient(responseStatus);

    return;
}

int ModelledProcess::GetExecStateReadEndFd() const
{
    return execStatePipe_.GetReadEndFd();
}

int ModelledProcess::GetStateClientRequestReadEndFd() const
{
    return stateClientRequestPipe_.GetReadEndFd();
}

const ara::core::String ModelledProcess::GetConfigShortName() const noexcept
{
    return configShortName_;
}

ara::core::Optional<PipeMessage> ModelledProcess::GetStateClientRequest()
{
    std::unique_ptr<PipeMessage> message = stateClientRequestPipeOutput_.Read();
    if (message == nullptr) {
        GetLogger().LogWarn() << "Got a non-complete StateClient message";
        return {};
    }

    GetLogger().LogDebug() << "Got a StateClient message with tag" << message.get()->header.tag << "and length"
                           << message.get()->header.length;

    return std::move(*(message.get()));
}

void ModelledProcess::HandleTermination(int wstatus)
{
    ResetFindProcessLookup(pid_);
    pid_ = 0;
    exitTimestamp_ = GetTimeSinceEpochInNs();

    // force a check of ExecutionState report to catch unread ExecutionState reports still in the pipe.
    if ((state_ == ProcessState::kStarting)
        && (terminationBehavior_ == TerminationBehavior::kProcessIsNotSelfTerminating)) {
        GetLogger().LogInfo() << "Check for ExecutionState report of terminated Process" << GetName()
                              << "that is still in Starting state.";
        ProcessExecutionStateReport();
    }

    ProcessState const previousState = state_;

    /// @uptrace{SWS_EM_01006, e3ce6e5c004628426145abacf2130269db54f94d}
    SetState(ProcessState::kTerminated);

    // Check why the process terminated
    if (!WIFEXITED(wstatus)) {
        SetTerminationCause(TerminationCause::kAbnormalExit);
        const ara::core::String errorDescription = GetUnexpectedTerminationCause(wstatus, state_);
        GetLogger().LogError() << "Process" << executableName_ << errorDescription;
        return;
    }

    if (previousState != ProcessState::kTerminating
        && (previousState != ProcessState::kRunning
            || terminationBehavior_ == TerminationBehavior::kProcessIsNotSelfTerminating)) {
        /// @uptrace{SWS_EM_02314, 3d2e4a761a75688208fd67e2bb44183b4eff1b8c}
        SetTerminationCause(TerminationCause::kAbnormalExit);
        GetLogger().LogWarn() << "Process" << executableName_ << "terminated unexpectedly";
        return;
    }

    SetTerminationCause(TerminationCause::kNormalExit);
    GetLogger().LogInfo() << "Process" << executableName_ << "was terminated normally";
}

void ModelledProcess::SendMessageToStateClient(PipeMessage&& message)
{
    GetLogger().LogInfo() << "Sending a message to State Client" << executableName_.c_str() << pid_;
    stateClientResponsePipeInput_.Write(message.header.tag, message.header.length, message.data.data());
}

void ModelledProcess::SetProcessSpecifier(ara::core::Optional<ProcessSpecifier> processSpecifier) noexcept
{
    processSpecifier_ = processSpecifier;
}

ara::core::Optional<ProcessSpecifier> ModelledProcess::GetProcessSpecifierFromManifest() const
{
    auto processNameRes = manifest_.GetProcessName();
    if (!processNameRes) {
        return ara::core::nullopt;
    }
    auto res = ProcessSpecifier::Create(*processNameRes);
    if (!res) {
        return ara::core::nullopt;
    }
    return res.Value();
}

void ModelledProcess::UpdateFindProcessLookup(const pid_t pid)
{
    // Update the lookup
    if (processSpecifier_.has_value()) {
        if (!ara::exec::internal::findprocess::EmFindProcessWrapper::UpdateProcessPIDLookup(*processSpecifier_, pid)) {
            GetLogger().LogFatal() << "ModelledProcess::UpdateProcessPIDLookup: Unable to update find process lookup "
                                      "with new pid. Aborting.";
            ara::core::Abort();
        }
    } else {
        GetLogger().LogInfo() << "ModelledProcess::UpdateProcessPIDLookup: \"" << executableName_.c_str()
                              << "\" will not be updated as it cannot be identified";
    }
}

void ModelledProcess::ResetFindProcessLookup(const pid_t pid)
{
    ara::exec::internal::findprocess::EmFindProcessWrapper::ResetProcessPIDLookup(pid);
}

ara::core::String ModelledProcess::GetUnexpectedTerminationCause(int waitpidStatus, ProcessState stateBeforeTermination)
{
    ara::core::String errorDescription;

    if (WIFSIGNALED(waitpidStatus)) {
        const int signal = WTERMSIG(waitpidStatus);
        switch (signal) {
        case SIGTERM:
            errorDescription = "failed to handle SIGTERM";

            if (ProcessState::kTerminating != stateBeforeTermination) {
                errorDescription += " sent by unknown process";
            }
            break;

        case SIGKILL:
            errorDescription = "was terminated by SIGKILL";
            break;

        case SIGABRT:
            errorDescription = "was terminated by SIGABRT";
            break;

        default:
            errorDescription = ("was terminated by a signal " + std::to_string(signal));
            break;
        }
    } else if (WIFSTOPPED(waitpidStatus)) {
        errorDescription
            = "was stopped by delivery of a signal that currently is not processed by EM and therefore the Process "
              "marked as terminated";
    } else if (WIFCONTINUED(waitpidStatus)) {
        errorDescription
            = "was resumed by delivery of SIGCONT that currently is not processed by EM and therefore the Process "
              "marked as terminated";
    } else {
        errorDescription = "was terminated abnormally";
    }

    return errorDescription;
}

TerminationBehavior ModelledProcess::GetTermationBehaviorFromString(const ara::core::String& terminationBehaviorString)
{
    if (terminationBehaviorString == "PROCESS-IS-SELF-TERMINATING") {
        return TerminationBehavior::kProcessIsSelfTerminating;
    } else if (terminationBehaviorString == "PROCESS-IS-NOT-SELF-TERMINATING") {
        return TerminationBehavior::kProcessIsNotSelfTerminating;
    } else {
        /// @uptrace{SWS_EM_01314, adf0690a3fdbeb0feac23614c36683c85d7f50eb}
        GetLogger().LogInfo()
            << "Process" << GetName()
            << "has no or wrong TerminationBehavior defined and will be treated as notSelfTerminating.";
        return TerminationBehavior::kProcessIsNotSelfTerminating;
    }
}

bool ModelledProcess::CreateTemporaryFDs()
{
    temporaryExecClientWriteFd_ = posix_->dup(execStatePipe_.GetWriteEndFd());
    temporaryExecClientReadFd_ = posix_->dup(execStateResponsePipe_.GetReadEndFd());
    temporaryStateClientRequestWriteFd_ = posix_->dup(stateClientRequestPipe_.GetWriteEndFd());
    temporaryStateClientResponseReadFd_ = posix_->dup(stateClientResponsePipe_.GetReadEndFd());

    bool success = (temporaryExecClientWriteFd_ != -1 && temporaryExecClientReadFd_ != -1
        && temporaryStateClientRequestWriteFd_ != -1 && temporaryStateClientResponseReadFd_ != -1);
    if (!success) {
        GetLogger().LogError() << "Failed to run child, errno" << errno;
    }
    return success;
}

bool ModelledProcess::CreateFDs()
{
    bool success = true;
    success = (posix_->dup2(temporaryExecClientWriteFd_, kExecutionClientWriteFd) != -1 && success);
    success = (posix_->dup2(temporaryExecClientReadFd_, kExecutionClientReadFd) != -1 && success);
    success = (posix_->dup2(temporaryStateClientRequestWriteFd_, kStateClientRequestWriteFd) != -1 && success);
    success = (posix_->dup2(temporaryStateClientResponseReadFd_, kStateClientResponseReadFd) != -1 && success);

    success = (posix_->close(temporaryExecClientWriteFd_) != -1 && success);
    success = (posix_->close(temporaryExecClientReadFd_) != -1 && success);
    success = (posix_->close(temporaryStateClientRequestWriteFd_) != -1 && success);
    success = (posix_->close(temporaryStateClientResponseReadFd_) != -1 && success);

    return success;
}

void ModelledProcess::CloseTemporaryFDs()
{
    posix_->close(temporaryExecClientWriteFd_);
    posix_->close(temporaryExecClientReadFd_);
    posix_->close(temporaryStateClientRequestWriteFd_);
    posix_->close(temporaryStateClientResponseReadFd_);
}

void ModelledProcess::CloseFDs()
{
    posix_->close(kExecutionClientWriteFd);
    posix_->close(kExecutionClientReadFd);
    posix_->close(kStateClientRequestWriteFd);
    posix_->close(kStateClientResponseReadFd);
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
