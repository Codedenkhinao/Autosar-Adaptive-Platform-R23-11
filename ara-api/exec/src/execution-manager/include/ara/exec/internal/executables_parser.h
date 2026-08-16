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

#ifndef ARA_EXEC_INTERNAL_EXECUTABLES_PARSER_H
#define ARA_EXEC_INTERNAL_EXECUTABLES_PARSER_H

#include "ara/exec/internal/executable.h"
#include "ara/exec/internal/manifest_parsing_error_domain.h"
#include "ara/exec/internal/trusted_platform.h"

#include "ara/core/string.h"
#include "ara/core/vector.h"

namespace ara
{
namespace exec
{
namespace internal
{
class ExecutablesParser
{
public:
    /// @brief Constructor.
    /// @param rootPath the rootPath used to search for applications.
    /// @param ucmFilePath the path under which UCM-managed PROCESSES.json is located.
    /// @param defaultProcessTimeout the default process timeout read from the Machine Manifest.
    /// @param trustedPlatform checks the authenticity of the executables.
    ExecutablesParser(const ara::core::String& rootPath,
        const ara::core::String& ucmFilePath,
        const config::EnterExitTimeout& defaultProcessTimeout,
        std::shared_ptr<TrustedPlatform> trustedPlatform);

    /// @brief Deleted Copy Constructor.
    ExecutablesParser(const ExecutablesParser&) = delete;

    /// @brief Copy assignment operator deleted.
    ExecutablesParser& operator=(const ExecutablesParser&) = delete;

    /// @brief Move Constructor deleted.
    ExecutablesParser(ExecutablesParser&&) = default;

    /// @brief Move assignment operator deleted.
    ExecutablesParser& operator=(ExecutablesParser&&) = default;

    /// @brief Default destructor.
    ~ExecutablesParser() = default;

    /// @brief Triggers a parsing of all directories.
    /// @returns Result with list of all valid Executables found, error code otherwise.
    ara::core::Result<ara::core::Vector<Executable>>&& ParseDirectories();

private:
    /// @brief Load the Executables.
    /// @returns Empty Result on success, error code otherwise.
    ara::core::Result<void> LoadExecutables() noexcept;

    /// @brief Load the file paths to binaries and Execution Manifests.
    void LoadExecutablePaths() noexcept;

    /// @brief Read options from UCM's PROCESSES.json file
    void LoadUcmOptions();

    /// @brief Result returned by ParseDirectories.
    ara::core::Result<ara::core::Vector<Executable>> listOfExecutablesResult_;

    /// @brief list of all Executables.
    ara::core::Vector<Executable> listOfExecutables_;

    /// @brief list of all paths to binary and Execution Manifests.
    ara::core::Vector<std::tuple<ara::core::String, ara::core::String, ara::core::String>> listOfExecutablePaths_;

    /// @brief list of all directories where the parser found executables.
    ara::core::Vector<ara::core::String> executableDirectories_;

    /// @brief rootPath under which applications shall be searched.
    ara::core::String rootPath_;

    /// @brief file path under which PROCESSES.json can be found for parsing.
    /// @note path is relative to rootPath_.
    /// @note APD-specific implementation.
    ara::core::String ucmFilePath_;

    /// @brief Default process timeout defined in the Machine Manifest.
    config::EnterExitTimeout defaultProcessTimeout_;

    /// @brief Checks the authenticity of the executables.
    std::shared_ptr<TrustedPlatform> trustedPlatform_;
};
}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif
