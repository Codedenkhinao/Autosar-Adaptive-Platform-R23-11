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

#ifndef ARA_EXEC_INTERNAL_PROCESS_H_
#define ARA_EXEC_INTERNAL_PROCESS_H_

#include "ara/core/map.h"
#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/exec/execution_client.h"
#include "ara/exec/internal/config/enter_exit_timeout.h"
#include "ara/exec/internal/exec_arguments.h"
#include "ara/exec/internal/config/execution_manifest.h"
#include "ara/exec/internal/pipe_read_end.h"
#include "ara/exec/internal/pipe_write_end.h"
#include "ara/exec/process_specifier.h"
#include "ara/log/logger.h"

#include <cstdint>
#include <functional>
#include <libcgroup.h>
#include <set>
#include <vector>

// Forward declaration of struct cgroup defined in libcgroup.h
struct cgroup;

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief Process states.
///
/// @uptrace{SWS_EM_01002, d1bba1cd4367107de3bdcc2fffe1bf2b692907bf}
/// @uptrace{SWS_EM_01003, b1242e7b7614f6168652cfcf2f6c70ba42947793}
/// @uptrace{SWS_EM_01004, 4cd0b4994b483cf3ef85f64b445267fd3159de56}
/// @uptrace{SWS_EM_01404, e265672a0ec967f1331621629b461bee9b4c9174}
/// @uptrace{SWS_EM_01006, e3ce6e5c004628426145abacf2130269db54f94d}
enum class ProcessState
{
    kIdle,  ///< Process has not been created and its resources are not allocated.
    kStarting,  ///< Process has been created and its resources are allocated.
    kRunning,  ///< Process has been scheduled and reported kRunning to EM.
    kTerminating,  ///< EM has sent SIGTERM signal to the process.
    kTerminated  ///< Process has terminated and its resources have been freed.
};

/// @brief TerminationBehavior
///
/// This enumeration provides options for controlling of how a Process terminates.
///
enum class TerminationBehavior
{
    kProcessIsNotSelfTerminating = 0,  ///< The Process terminates only on request from Execution Management.
    kProcessIsSelfTerminating = 1  ///< The Process is allowed to terminate without request from Execution Management.
};

/// @brief Cause of Process termination.
enum class TerminationCause
{
    kNormalExit,  ///< Process has been terminated normally.
    kAbnormalExit,  ///< Process has been terminated abnormally.
    kUnknown  ///< Process has ignored any signals as it may not be exist.
};

/// @brief Class to manage a Process (per Startup Configuration).
///
/// This class represents one Process aggregated by the Meta Model Process.
///
/// @note Meta Model Processes are not equal to Posix processes.
class Process
{
public:
    typedef ara::core::Map<ara::core::String, ProcessState> DependencyCollectionType;

    /// @brief Virtual destructor of Process class.
    virtual ~Process() = default;

    /// @brief Start a new Posix process for the Process.
    ///
    /// This call will fork the current process and then call execv() to replace
    /// the fork with the executable of the Process.
    virtual bool Start() = 0;

    /// @brief Send a SIGTERM to the Posix process.
    virtual void Term() = 0;

    /// @brief Send a SIGKILL to the Posix process.
    virtual void Kill() = 0;

    /// @brief Returns the name of the Process.
    ///
    /// @returns The Process's name.
    virtual ara::core::String GetName() const = 0;

    /// @brief Returns the Posix process ID.
    ///
    /// @returns the Posix process ID.
    virtual pid_t GetPid() const = 0;

    /// @brief Returns the name of the executable configured in this Process.
    ///
    /// @returns The path to the Process executable.
    virtual ara::core::String GetExecutablePath() const = 0;

    /// @brief Returns the executionError of the Process
    ///
    /// @returns executionError of the Process
    virtual std::uint32_t GetExecutionError() const noexcept = 0;

    /// @brief Returns the functionClusterAffiliation of the Process
    ///
    /// @returns functionClusterAffiliation of the Process as string
    virtual const ara::core::String& GetFunctionClusterAffiliation() const noexcept = 0;

    /// @brief Returns the dependency set of this Process.
    ///
    /// @returns The list of this Process dependencies.
    virtual const DependencyCollectionType& GetDependencies() const = 0;

    /// @brief Returns the state of the Process.
    ///
    /// @returns Current state of the Process.
    virtual ProcessState GetState() const = 0;

    /// @brief Returns the termination cause of the Posix process.
    ///
    /// @returns Termination cause of the Process.
    virtual TerminationCause GetTerminationCause() const = 0;

    /// @brief Returns the number of restart attempts if start of the process fails.
    ///
    /// @returns Number of restart attempts as extracted from the Execution Manifest.
    virtual std::uint32_t GetNumberOfRestartAttempts() const = 0;

    /// @brief Checks if Enter Timeout is over.
    ///
    /// @returns true if the timeout is over and false in other cases including when it is not relevant.
    virtual bool IsEnterTimeoutOver() const = 0;

    /// @brief Checks if Exit Timeout is over.
    ///
    /// @returns true if the timeout is over and false in other cases including when it is not relevant.
    virtual bool IsExitTimeoutOver() const = 0;

    /// @brief Gets the type of the Process. True for if the Process belongs to some Platform Application.
    ///
    /// @returns true if the Process is a part of some Platform Application otherwise false.
    virtual bool IsPlatformApp() const = 0;

    virtual void SendMessageToStateClient(PipeMessage&& message) = 0;

    /// @brief Sets the ProcessSpecifier for the find process api
    /// @param process_specifier ProcessSpecifier or nullopt if the process cannot be identified
    virtual void SetProcessSpecifier(ara::core::Optional<ProcessSpecifier> process_specifier) = 0;

    /// @brief Get the potential process specifier from the manifest
    ///
    /// @returns ProcessSpecifier to for the find process api
    virtual ara::core::Optional<ProcessSpecifier> GetProcessSpecifierFromManifest() const = 0;

    /// @brief Checks if there is a new report from the ExecutionClient assisciated with the process and handles it.
    virtual void ProcessExecutionStateReport() = 0;

    /// @brief Checks if there is a new request from the StateClient assosciated with the process.
    ///
    /// @returns The optional received message.
    virtual ara::core::Optional<PipeMessage> GetStateClientRequest() = 0;

    /// @brief Investigates if the termination was expected and sets member variables accordingly.
    ///
    /// @param wstatus The reason why the process terminated.
    virtual void HandleTermination(int wstatus) = 0;

    /// @brief Returns the file descriptor for reading the ExecutionState.
    ///
    /// @return The file descriptor.
    virtual int GetExecStateReadEndFd() const = 0;

    /// @brief Returns the file descriptor for reading the requests from a StateClient.
    ///
    /// @return The file descriptor.
    virtual int GetStateClientRequestReadEndFd() const = 0;

    /// @brief Obtain the StateDependentStartupConfig's short name.
    ///
    /// @return The short name.
    virtual const ara::core::String GetConfigShortName() const noexcept = 0;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_PROCESS_H_
