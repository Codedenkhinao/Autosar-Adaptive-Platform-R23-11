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

#ifndef ARA_EXEC_INTERNAL_EXECUTABLES_HANDLER_H
#define ARA_EXEC_INTERNAL_EXECUTABLES_HANDLER_H

#include "ara/exec/internal/executable.h"
#include "ara/exec/internal/executables_parser.h"
#include "ara/exec/internal/function_group.h"

namespace ara
{
namespace exec
{
namespace internal
{
/// @brief Class ExecutablesHandler for handling the Executables.
class ExecutablesHandler final
{
public:
    /// @brief Constructor.
    ///
    /// @param listOfFunctionGroups reference to the list of FunctionGroups with states and associated Processes.
    /// @param executablesParser an ExecutablesParser instance
    /// @param machineSpecificEnvironmentVariables the Machine specific Environment variables for all applications.
    ExecutablesHandler(ara::core::Map<ara::core::String, FunctionGroup>& listOfFunctionGroups,
        ExecutablesParser&& executablesParser,
        ara::core::Vector<ara::core::String> machineSpecificEnvironmentVariables);

    /// @brief Copy constructor deleted.
    ExecutablesHandler(const ExecutablesHandler&) = delete;

    /// @brief Copy assignment operator deleted.
    ExecutablesHandler& operator=(const ExecutablesHandler&) = delete;

    /// @brief Move constructor deleted.
    ExecutablesHandler(ExecutablesHandler&&) = delete;

    /// @brief Move assignment operator deleted.
    ExecutablesHandler& operator=(ExecutablesHandler&&) = delete;

    /// @brief Default destructor.
    ~ExecutablesHandler() = default;

    /// @brief Get the list of Executables.
    ///
    /// @returns reference to the listOfExecutables.
    ara::core::Vector<Executable>& GetListOfExecutables() noexcept;

    /// @brief Initial parsing of all Execution Manifests.
    /// @returns Empty Result on success or error code.
    ara::core::Result<void> ParseExecutionManifests();

    /// @brief Reparsing all Execution Manifests.
    ///
    /// @returns Empty Result indicating success or error code.
    ara::core::Result<void> ReparseExecutionManifests();

private:
    /// @brief reference to the list of FunctionGroups with states and associated Processes managed by EM.
    ara::core::Map<ara::core::String, FunctionGroup>& listOfFunctionGroups_;

    /// @brief the ExecutablesParser instance held by the handler.
    ExecutablesParser executablesParser_;

    /// @brief the list of Machine specific environment variables
    /// @note Required for constructing the Process instances.
    ara::core::Vector<ara::core::String> machineSpecificEnvironmentVariables_;

    /// @brief list of Executables.
    ara::core::Vector<Executable> listOfExecutables_;

    /// @brief Assigns a Process to FunctionGroup and their states.
    ///
    /// @param process Shared pointer to the Process to be assigned.
    /// @param configInManifest reference to the config::StartupConfiguration read from the Manifest.
    void AssignProcessToFunctionGroup(std::shared_ptr<Process> process,
        const config::StartupConfiguration& configInManifest);

    /// @brief Check whether any Executable was newly installed on the image.
    ///
    /// @param[in,out] listOfNewExecutables the list of newly parsed Executables.
    void CheckForNewInstallations(ara::core::Vector<Executable>& listOfNewExecutables);

    /// @brief Check whether any Executables were removed by an update.
    ///
    /// @param[in,out] listOfNewExecutables the list of Executables found after reparsing.
    /// @returns Empty Result on success, error code otherwise.
    ara::core::Result<void> CheckForRemovedExecutables(const ara::core::Vector<Executable>& listOfNewExecutables);

    /// @brief Check whether Executables were updated.
    ///
    /// @param[in,out] listOfNewExecutables the list of Executables found after reparsing.
    /// @returns Empty Result on success, error code otherwise.
    ara::core::Result<void> CheckForUpdatedExecutables(ara::core::Vector<Executable>& listOfNewExecutables);

    /// @brief Extracts the Processes from a Manifest, creates them and assigns them to FunctionGroups.
    ///
    /// @param[in,out] executable the Executable to which Execution Manifest and Processes belong.
    void ExtractProcessesFromManifest(Executable& executable);
};
}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif
