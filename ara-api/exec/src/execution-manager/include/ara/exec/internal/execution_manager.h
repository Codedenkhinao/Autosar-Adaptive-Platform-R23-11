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

#ifndef ARA_EXEC_INTERNAL_EXECUTION_MANAGER_H_
#define ARA_EXEC_INTERNAL_EXECUTION_MANAGER_H_

#include "ara/exec/internal/executables_handler.h"
#include "ara/exec/internal/config/execution_manifest.h"
#include "ara/exec/internal/config/machine_manifest.h"
#include "ara/exec/internal/state_client_impl.h"
#include "ara/exec/internal/findprocess/em_find_process_wrapper.h"
#include "ara/exec/internal/function_group_handler.h"
#include "ara/exec/internal/processed_set_state_request.h"
#include "ara/exec/internal/state_change_handler.h"
#include "ara/exec/internal/state_client_handler.h"
#include "ara/exec/internal/process_communicator.h"
#include "ara/exec/internal/system_components.h"
#include "ara/exec/internal/trusted_platform.h"

#include "ara/core/map.h"
#include "ara/core/vector.h"
#include "ara/core/string.h"

#include <memory>
#include <set>
#include <string>

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief Class to manage the Execution Management.
class ExecutionManager final
{
public:
    /// @brief Run executes a machine configuration specified by rootPath
    ///
    /// @param rootPath path to a dir with machine configuration
    ///
    /// @returns If the execution terminates successfully then the result
    ///         is EXIT_SUCCESS otherwise the result is EXIT_FAILURE
    ///
    /// @note The function may not return if shutdown is executed by another process
    static int Run(const char* rootPath) noexcept;

    /// @brief ProcessExecutionStateReports receives reports from processes
    void ProcessExecutionStateReports();

private:
    /// @brief The PlatformStates enum represents possible platform execution states
    enum class PlatformStates
    {
        kRunning,
        kRestarting,
        kShuttingdown,
        kUnrecoverableState
    };

    ExecutionManager() = delete;
    ExecutionManager(const ExecutionManager&) = delete;
    ExecutionManager& operator=(const ExecutionManager&) = delete;

    /// @brief Constructor of Execution Manager instance.
    ///
    /// @param rootPath Path to a base directory for where to search configuration files and Adaptive Applications
    ///
    explicit ExecutionManager(const char* rootPath);

    /// @brief FindProcess Gets the associated Process instance for a given pid.
    ///
    /// @param pid Posix process id
    ///
    /// @returns Pointer to the found Process instance or nullptr.
    std::shared_ptr<Process> FindProcess(pid_t pid) const;

    /// @brief Initialize Load the Machine manifest and the Execution manifests
    void Initialize();

    /// @brief LoadMachineConfiguration loads Machine Manifest
    ///
    /// @uptrace{SWS_EM_01000, ca1ca5375f6b8fe218ed44f6c798748bcccfc021}
    void LoadMachineConfiguration();

    /// @brief InitializeCgroups initializes all cgroups configured in the Machine Manifest
    ///
    /// @uptrace{SWS_EM_02102, 5c8d33083da9f51dc92a4615a7fb28549fa899b0}
    /// @uptrace{SWS_EM_02103, 3bbc22939e45afe68713cff972891feb05e81018}
    void InitializeCgroups();

    /// @brief Load the Execution Manifests.
    /// @returns Empty Result on success, error if no Executables were found.
    /// @uptrace{SWS_EM_01000, ca1ca5375f6b8fe218ed44f6c798748bcccfc021}
    ara::core::Result<void> LoadExecutionManifests();

    /// @brief Reparse Execution Manifests.
    ara::core::Result<void> ReparseManifests();

    /// @brief Checks and take required actions if a FunctionGroup failed because of unexpected terminations of
    /// processes.
    void CheckAndHandleFailedFunctionGroups();

    /// @brief Initialize the process lookup for IAM
    void InitializeFindProcess();

    /// @brief Processes all current state transitions a bit.
    void ProcessStateTransitions();

    /// @brief Start a new state transition.
    /// @param stateRequest[in] The parameter of the state transition.
    void StartStateTransition(const ProcessedSetStateRequest& stateRequest);

    /// @brief Processes SetState request and sends response to StateClient
    ///
    /// @param processedRequest [in, out] - a request to be processed
    /// @returns The current state of the transition.
    TransitionState ProcessStateTransition(ProcessedSetStateRequest& processedRequest);

    /// @brief Destructor of Execution Manager instance.
    ~ExecutionManager();

    /// @brief Tries to terminate all processes and eliminate them from the list of executed processes.
    /// @param[in] kill If true, processes are killed, else terminated by SIGTERM.
    void TerminateAllProcesses(bool kill);

    /// @brief Enter the unrecoverable state.
    /// Shall happen only on dramatic failures (e. g. failed Startup state) that EM cannot escape on its own.
    void EnterUnrecoverableState();

    /// @brief Run the Application Execution Manager
    ///
    /// Use "Run" to start the initialization sequence of the Application Execution Manager
    /// - leads to an endless running loop until a shutdown is initiated
    void Run();

    /// @brief Prepares directory for IPC files for communication with StateClient. Creates the directory if it does
    /// not exist, otherwise it removes content of the directory
    static void PrepareStateClientIpcDir();

    /// @brief Mounts all the directories from fstab file
    void MountSysDirs();

    /// @brief root path to start searching for executables from.
    const ara::core::String rootPath_;

    /// @brief State of the Platform.
    PlatformStates platformState_;

    /// @brief List of executed Processes.
    std::set<std::shared_ptr<Process>> executedProcesses_;

    /// @brief List of pids of the system components apps.
    ara::core::Vector<int> systemComponentsPids_;

    /// @brief Machine Manifest.
    std::unique_ptr<config::MachineManifest> manifest_;

    /// @brief Executables Handler instance for handling and parsing Execution Manifests.
    std::unique_ptr<ExecutablesHandler> executablesHandler_;

    /// @brief List of environment variables applying to the entire Machine.
    ara::core::Vector<ara::core::String> machineSpecificEnvironmentVariables_;

    /// @brief FindProcessWrapper instance.
    std::unique_ptr<ara::exec::internal::findprocess::EmFindProcessWrapper> findProcess_;

    /// @brief The state of the initial startup state transition of the MachineFG.
    StartupState startupState_{StartupState::kNotInitiated};

    /// @brief The first (intern) request for the Startup state of the MachineFG.
    ProcessedSetStateRequest startupRequest_;

    /// @brief A collection of all current set state requests for ExecutionManager.
    ara::core::Vector<ProcessedSetStateRequest> processedRequests_;

    /// @brief Manages the communication to all Processes.
    ProcessCommunicator processCommunicator_;

    /// @brief Manages the state changes of FunctionGroups and their Processes.
    StateChangeHandler stateChangeHandler_;

    /// @brief Manages state client requests.
    StateClientHandler stateClientHandler_;

    /// @brief SystemComponents instance to manage SystemComponents such as DltDaemon or SomeipDaemon.
    SystemComponents systemComponents_;

    /// @brief Checks the authenticity of the machine manifest.
    std::shared_ptr<TrustedPlatform> trustedPlatform_;

    /// @brief Manages function groups.
    FunctionGroupHandler functionGroupHandler_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_EXECUTION_MANAGER_H_
