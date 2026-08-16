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

#ifndef ARA_EXEC_INTERNAL_PROCESSED_SET_STATE_REQUEST_H_
#define ARA_EXEC_INTERNAL_PROCESSED_SET_STATE_REQUEST_H_

#include "ara/exec/internal/dependency_calculator.h"
#include "ara/exec/internal/process.h"
#include "ara/exec/internal/state_client_impl.h"

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief Helper enum representing EM-internal information about the Startup attempts of a process
///
/// @note the order is important as EM will compare different values
enum class StartupStatus
{
    kFailed,  ///< startup failed.
    kRunning,  ///< process has reached state running.
    kReady,  ///< process is ready to be started after all dependencies are satisfied.
    kStarting,  /// process has started, but is not yet in state Running.
    kTerminated  ///< process has terminated again after failed start.
};

/// @brief Represents the state of the initial startup state transition of the MachineFG.
enum class StartupState
{
    kNotInitiated,  ///< The transition is not initiated yet.
    kInProgress,  ///< The transition is in progress.
    kCancelled,  ///< The transition was cancelled because of a request to another Machine State.
    kFailed,  ///< The transition failed.
    kSuccessful  ///< The transition was successful.
};

/// @brief Represents the specific failure cause of a state transition.
enum class SetStateFailureCause
{
    kConfigurationError,  ///< there is some configuration error.
    kEnterTimeout,  ///< an enter timeout occured.
    kNotStarted,  ///< Process couldn't be started.
    kUnexpectedTerminationOnEnter  ///< Process terminated unexpectedly during start.
};

/// @brief Represents the current state of a transition to a new FunctionGroupState.
enum class TransitionState
{
    kInProgress,  ///< The transition is in progress.
    kFinished  ///< The transition is finished (with or without failure).
};

/// @brief Helper struct to store information about a currently processed transition to a new FunctionGroupState.
struct ProcessedSetStateRequest
{
    ProcessedSetStateRequest()
        : requestor{nullptr}
        , ongoingSetState(false)
        , stateFailureOccured(false)
        , unexpectedTerminationOnEnterOccured(false)
        , timeoutOccured(false)
        , ongoingExecute(false)
    { }

    ProcessedSetStateRequest(const ara::core::String& functionGroupName, const ara::core::String& stateName)
        : request(StateClientImpl::SetStateRequest{functionGroupName,
            stateName,
            std::chrono::time_point<std::chrono::steady_clock>{}})
        , requestor{nullptr}
        , ongoingSetState(false)
        , stateFailureOccured(false)
        , unexpectedTerminationOnEnterOccured(false)
        , timeoutOccured(false)
        , functionGroup(nullptr)
        , ongoingExecute(false)
    { }

    /// @brief The initial request that was received via the StateClient API.
    StateClientImpl::SetStateRequest request;
    /// @brief The Process that issued the request (should be the StateManager)
    std::shared_ptr<Process> requestor;
    /// @brief A flag that indicates if the initialization of the SetState method happened.
    bool ongoingSetState;
    /// @brief A flag if the termination of required Processes is ongoing.
    bool ongoingTerminate;
    /// @brief Flag for occurred state change failures.
    bool stateFailureOccured;
    /// @brief Flag for unexpected terminations during startup.
    bool unexpectedTerminationOnEnterOccured;
    /// @brief Flag for timeouts.
    bool timeoutOccured;
    /// @brief The required changes for the state change, constisting of terminations and starts.
    TransitionChanges transitionChanges;
    /// @brief The FunctionGroup to change from the set state request.
    FunctionGroup* functionGroup;
    /// @brief The target state.
    ara::core::String state;
    /// @brief A flag that indicates if the initialization of the Execute method happened.
    bool ongoingExecute;
    /// @brief A flag that indicates if resparsing of execution manifests happened.
    bool reparsingIsHandled;
    /// @brief A map of Process names and their (local to the Execute method) Startup state.
    ara::core::Map<ara::core::String, StartupStatus> startupCheckResults;
    /// @brief A map of Process names and their maximum allowed number of restart retries.
    ara::core::Map<ara::core::String, std::uint32_t> maxNumberOfRetries;
    /// @brief A map of Process names and their current number of start attempts.
    ara::core::Map<ara::core::String, std::uint32_t> numberOfAttempts;
    /// @brief A map of Process names and a flag to indicate that it has been started but terminated in the
    /// meantime.
    ara::core::Map<ara::core::String, bool> startedAndTerminated;
    /// @brief Information about the process and error in case of a state transition failure.
    ara::core::Optional<std::pair<std::shared_ptr<Process>, SetStateFailureCause>> failureInformation;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_PROCESSED_SET_STATE_REQUEST_H_
