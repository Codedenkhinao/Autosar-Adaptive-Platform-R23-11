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

/// @file Class to manage a Modelled Processes.

#ifndef ARA_EXEC_INTERNAL_MODELLED_PROCESS_H_
#define ARA_EXEC_INTERNAL_MODELLED_PROCESS_H_

#include "ara/exec/internal/process.h"
#include "ara/exec/execution_client.h"
#include "ara/exec/internal/config/enter_exit_timeout.h"
#include "ara/exec/internal/exec_arguments.h"
#include "ara/exec/internal/config/execution_manifest.h"
#include "ara/exec/internal/pipe_read_end.h"
#include "ara/exec/internal/pipe_write_end.h"
#include "ara/exec/process_specifier.h"
#include "ara/exec/internal/posix_interface.h"

#include "ara/core/map.h"
#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/log/logger.h"

#include <cstdint>
#include <functional>
#include <libcgroup.h>
#include <set>
#include <memory>

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief Class to manage a POSIX Process (per Startup Configuration).
///
/// An instance of ModelledProcess represents one Process aggregated by the Meta Model Process along with
/// the parameters of one StartupConfiguration.
/// Thus, there should exist N instances of ModelledProcess for N StartupConfigurations of a Meta Model Process.
class ModelledProcess : public Process
{
public:
    /// @brief Constructor of ModelledProcess instance.
    ///
    /// @param installDir
    /// @param executablePath
    /// @param executableName
    /// @param manifest
    /// @param startupConfig
    /// @param machineSpecificEnvironmentVariables the environment variables from Machine Manifest
    ModelledProcess(const ara::core::String& installDir,
        const ara::core::String& executablePath,
        const ara::core::String& executableName,
        const config::ExecutionManifest& manifest,
        const config::StartupConfiguration& startupConfig,
        const ara::core::Vector<ara::core::String>& machineSpecificEnvironmentVariables,
        std::shared_ptr<POSIXInterface> posix = std::make_shared<POSIXInterface>());

    ModelledProcess(ModelledProcess&& other);

    ModelledProcess(ModelledProcess&) = delete;
    ModelledProcess& operator=(const ModelledProcess&) = delete;
    ModelledProcess& operator=(ModelledProcess&&) = delete;

    /// @brief Destructor of ModelledProcess instance.
    ~ModelledProcess();

    /// @brief Start a new Posix process for the Process.
    ///
    /// This call will fork the current process and then call execv() to replace
    /// the fork with the executable of the Process.
    ///
    /// @uptrace{SWS_EM_01012, 6bf1bfff8e530f84ad90b3c4c9374f35028a8f9e}
    bool Start() override;

    /// @brief Send a SIGTERM to the Posix process.
    ///
    /// @uptrace{SWS_EM_01055, 05d7604f85b4e73579b2f4576cc980bd4998fdf1}
    void Term() override;

    /// @brief Send a SIGKILL to the Posix process.
    void Kill() override;

    /// @brief Returns the name of the Process.
    ///
    /// @returns The Process's name.
    ara::core::String GetName() const noexcept override;

    /// @brief Returns the Posix process ID.
    ///
    /// @returns the Posix process ID.
    pid_t GetPid() const noexcept override;

    /// @brief Returns the name of the executable configured in this Process.
    ///
    /// @returns The path to the Process executable.
    ara::core::String GetExecutablePath() const noexcept override;

    /// @brief Returns the executionError of the ModelledProcess
    ///
    /// @returns executionError of the ModelledProcess
    std::uint32_t GetExecutionError() const noexcept override;

    /// @brief Returns the functionClusterAffiliation of the ModelledProcess
    ///
    /// @returns functionClusterAffiliation of the ModelledProcess as string
    const ara::core::String& GetFunctionClusterAffiliation() const noexcept override;

    /// @brief Returns the dependency set of this Process.
    ///
    /// @returns The list of this Process dependencies.
    const DependencyCollectionType& GetDependencies() const noexcept override;

    /// @brief Returns the state of the Process.
    ///
    /// @returns Current state of the Process.
    ProcessState GetState() const noexcept override;

    /// @brief Returns the termination cause of the Posix process.
    ///
    /// @returns Termination cause of the Process.
    TerminationCause GetTerminationCause() const noexcept override;

    /// @brief Returns the number of restart attempts if start of the process fails.
    ///
    /// @returns Number of restart attempts as extracted from the Execution Manifest.
    std::uint32_t GetNumberOfRestartAttempts() const noexcept override;

    /// @brief Checks if Enter Timeout is over.
    ///
    /// @returns true if the timeout is over and false in other cases including when it is not relevant.
    bool IsEnterTimeoutOver() const override;

    /// @brief Checks if Exit Timeout is over.
    ///
    /// @returns true if the timeout is over and false in other cases including when it is not relevant.
    bool IsExitTimeoutOver() const override;

    /// @brief Gets the type of the Process. True for if the Process belongs to some Platform Application.
    ///
    /// @returns true if the Process is a part of some Platform Application otherwise false.
    bool IsPlatformApp() const noexcept override;

    void SendMessageToStateClient(PipeMessage&& message) override;

    /// @brief Sets the ProcessSpecifier for the find process api
    /// @param process_specifier ProcessSpecifier or nullopt if the process cannot be identified
    void SetProcessSpecifier(ara::core::Optional<ProcessSpecifier> processSpecifier) noexcept override;

    /// @brief Get the potential process specifier from the manifest
    ///
    /// @returns ProcessSpecifier to for the find process api
    ara::core::Optional<ProcessSpecifier> GetProcessSpecifierFromManifest() const override;

    /// @brief Checks if there is a new report from the ExecutionClient associated with the process and handles it.
    void ProcessExecutionStateReport() override;

    /// @brief Get the request from the associated StateClient if there is one.
    ///
    /// @returns The optional received message.
    ara::core::Optional<PipeMessage> GetStateClientRequest() override;

    /// @brief Investigates if the termination was expected and sets member variables accordingly.
    ///
    /// @param wstatus The reason why the process terminated.
    void HandleTermination(int wstatus) override;

    /// @brief Returns the file descriptor for reading the ExecutionState.
    ///
    /// @return The file descriptor.
    int GetExecStateReadEndFd() const override;

    /// @brief Returns the file descriptor for reading the requests from a StateClient.
    ///
    /// @return The file descriptor.
    int GetStateClientRequestReadEndFd() const override;

    /// @brief Obtain the StateDependentStartupConfig's short name.
    ///
    /// @return The short name.
    const ara::core::String GetConfigShortName() const noexcept override;

protected:
    /// @brief Creates temporary file descriptors in the parent process that should be inherited to the child process.
    /// @return True if successful.
    virtual bool CreateTemporaryFDs();

    /// @brief Creates the final file descriptors in the child process from the temporary file descriptors.
    /// @return True if successful.
    virtual bool CreateFDs();

    /// @brief Closes the temporary file descriptors created in the parent process.
    virtual void CloseTemporaryFDs();

    /// @brief Closes any open file descriptors for the child process.
    virtual void CloseFDs();

private:
    /// @brief  Helper struct with OS parameters for a new process that is given from the parent.
    struct ProcessParameter
    {
        bool isCpuSetAvailable;
        cpu_set_t cpuSet;
        int schedulingPolicy;
        struct sched_param schedulingParameter;
        void* preMappedMemory;
        size_t preMappedSize;
    };

    /// @brief Creates the OS process (by fork and execv).
    /// @return An optional containing the pid of the new process (if successful).
    ara::core::Optional<int> CreateProcess();

    /// @brief Sets up internal variables and states after the process creation.
    /// @param pid The pid of the child process.
    void UpdateStartData(int pid);

    /// @brief Takes necessary OS steps in the parent (EM) process for starting a new adaptive application. Will abort
    /// if a fatal error occurs.
    /// @param[in, out] processParameter The result of the preparation, required later by the child process.
    /// @return True if successful.
    bool PrepareInParent(ProcessParameter& processParameter);

    /// @brief Takes necessary OS steps in the child (application) process for starting a new adaptive application.
    /// @param[in] processParameter Required parameters from the preparation in the parent.
    void PrepareInChild(const ProcessParameter& processParameter);

    /// @brief Handles the failed child process and aborts. Executed only in the child process, not in the EM process.
    [[noreturn]] void HandleFailedStartAndAbort();

    /// @brief Send the given signal to the Posix process.
    ///
    /// @signum the signal to be sent.
    void SendSignal(int signum);

    /// @brief Sets a cause of termination for this Process.
    ///
    /// @param cause A new cause of termination.
    void SetTerminationCause(TerminationCause termination);

    /// @brief Sends a response message to ExecutionClient
    ///
    /// @param reponseStatus The status report to be returned to ExecutionClient
    void SendMessageToExecutionClient(const ara::exec::ExecutionStateResponseStatus& responseStatus);

    /// @brief Sets a new state for this Process.
    ///
    /// @param cause A new state.
    void SetState(ProcessState state);

    /// @brief Updates the pid lookup for this process and sets its pid to the given value
    ///
    /// @param pid pid of process
    /// @returns true, on success
    void UpdateFindProcessLookup(const pid_t pid);

    /// @brief Updates the pid lookup. Sets all occurences with given pid to terminated.
    ///
    /// @param pid pid to remove
    void ResetFindProcessLookup(const pid_t pid);

    /// @brief Checks what caused abnormal exit of a process
    ///
    /// @param waitpidStatus - process status information received from waitpid call
    /// @param stateBeforeTermination - process status before termination
    /// @return string with information about the cause of the termination
    ///
    static ara::core::String GetUnexpectedTerminationCause(int waitpidStatus, ProcessState stateBeforeTermination);

    /// @brief Get the TerminationBehavior from the string
    ///
    /// From the string after "termination_behavior" in the ExecutionManifest, the corresponding value is extracted.
    ///
    /// @param terminationBehaviorString the string read from the Execution Manifest
    /// @returns TerminationBehavior enum value
    ///
    TerminationBehavior GetTermationBehaviorFromString(const ara::core::String& terminationBehaviorString);

    /// @brief Path to dir containing [bin] and [etc] dirs.
    const ara::core::String prefix_;

    /// @brief Full path to this configuration executable file.
    const ara::core::String executablePath_;

    /// @brief Name of this configuration executable file.
    const ara::core::String executableName_;

    /// @brief Short name of the StateDependentStartupConfig.
    const ara::core::String configShortName_;

    /// @brief ExecutionError as configured in the execution manifest
    const std::uint32_t executionError_;

    /// @brief functionClusterAffiliation
    const ara::core::String functionClusterAffiliation_;

    /// @brief Execution manifest.
    const config::ExecutionManifest& manifest_;

    /// @brief Number of restart attempts if start of the process is not successful.
    ///
    /// Extracted from the Execution Manifest.
    std::uint32_t numberOfRestartAttempts_;

    /// @brief Process ID.
    pid_t pid_;

    /// @brief Enter Exit Timeout.
    config::EnterExitTimeout enterExitTimeout_;

    /// @brief Execution arguments.
    ExecArguments arguments_;

    /// @brief This Process environment variables.
    ara::core::Vector<ara::core::String> environment_;

    /// @brief Process Scheduling Policy
    ara::core::String schedulingPolicy_;

    /// @brief Process Scheduling Priority
    std::uint32_t schedulingPriority_;

    /// @brief Cores the process should run on
    const ara::core::Vector<std::uint32_t> coreAffinityShallRunOn_;

    /// @brief Cores the process should not run on
    const ara::core::Vector<std::uint32_t> coreAffinityShallNotRunOn_;

    /// @brief Non-Transitive set of dependencies from this Process to other Processes.
    ///
    /// Contains a set of Process names that must reach the specified state,
    /// before this Process can be started.
    DependencyCollectionType dependencies_;

    /// @brief Reporting behavior of the Process obtained from the Execution Manifest.
    config::ExecutionManifest::ExecutionStateReportingBehavior reportingBehavior_;

    /// @brief Posix process termination cause.
    TerminationCause termination_;

    ///@brief Termination behavior
    TerminationBehavior terminationBehavior_;

    /// @brief Posix process state.
    ProcessState state_;

    /// @brief Timestamp in nanoseconds for a start of a new instance.
    std::int64_t enterTimestamp_;

    /// @brief Timestamp in nanoseconds for a request for a process termination.
    std::int64_t exitTimestamp_;

    /// @brief Flag that this Process is a part of some Platform Application.
    bool isPlatformApp_;

    /// @brief Determines if this Process is pre mapped before the start.
    bool isPremapped_;

    /// @brief Posix process cgroup.
    cgroup* cgroup_;

    /// @brief The maximum memory usage of the process.
    ara::core::Optional<std::uint64_t> memoryUsage_;

    /// @brief ProcessSpecifier to identify the process in the find process lookup
    ara::core::Optional<ProcessSpecifier> processSpecifier_;

    Pipe execStatePipe_;
    Pipe execStateResponsePipe_;
    Pipe stateClientRequestPipe_;
    Pipe stateClientResponsePipe_;

    PipeOutput execStatePipeOutput_;
    PipeInput execStatePipeInput_;
    PipeOutput stateClientRequestPipeOutput_;
    PipeInput stateClientResponsePipeInput_;

    int temporaryExecClientWriteFd_;
    int temporaryStateClientRequestWriteFd_;
    int temporaryStateClientResponseReadFd_;
    int temporaryExecClientReadFd_;

    std::function<void(PipeMessage&& message)> stateClientResponseSender_;

    /// @brief POSIXInterface pointer to invoke system calls.
    std::shared_ptr<POSIXInterface> posix_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_MODELLED_PROCESS_H_
