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

#ifndef ARA_EXEC_INTERNAL_CONFIG_EXECUTION_MANIFEST_H_
#define ARA_EXEC_INTERNAL_CONFIG_EXECUTION_MANIFEST_H_

#include "ara/exec/internal/config/state_dependent_startup_config.h"

#include "ara/log/logger.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "ara/core/vector.h"
#include "ara/core/optional.h"

#include <chrono>
#include <cstdint>

namespace ara
{
namespace exec
{
namespace internal
{
namespace config
{

/// @brief Execution Manifest.
class ExecutionManifest final
{
public:
    /**
     * @brief ExecutionStateReportingBehavior represents the enumeration
     *        ExecutionStateReportingBehaviorEnum in the Meta Model
     */
    enum class ExecutionStateReportingBehavior
    {
        kReports = 0,
        kDoesNotReport = 1
    };

    ExecutionManifest(ara::core::StringView manifestPath, const EnterExitTimeout& defaultTimeout);

    bool IsPlatformApplication() const
    {
        return isPlatformApplication_;
    }

    /// @brief Get the Process Name
    ///
    /// @return Name of the process according to the ProcessName Entry
    ///         or nullopt if not set
    const ara::core::Optional<ara::core::String>& GetProcessName() const
    {
        return processName_;
    }

    const std::chrono::nanoseconds& GetTimerResolution() const
    {
        return timerResolution_;
    }

    const ara::core::Vector<StartupConfiguration>& GetStartupConfigs() const
    {
        return startupConfigs_;
    }

    ExecutionStateReportingBehavior GetReportingBehavior() const
    {
        return reportingBehavior_;
    }

    const ara::core::String& GetFunctionClusterAffiliation() const
    {
        return functionClusterAffiliation_;
    }

    std::uint32_t GetNumberOfRestartAttempts() const
    {
        return numberOfRestartAttempts_;
    }

    std::uint32_t GetCrc32Value() const noexcept
    {
        return crc32Value_;
    }

    const ara::core::Optional<ara::core::String> GetExecutableVersion() const noexcept
    {
        return executableVersion_;
    }

    /// @brief Return list of cores that the process shall run on.
    const ara::core::Vector<std::uint32_t> GetCoreAffinityShallRunOn() const noexcept
    {
        return shallRunOn_;
    }

    /// @brief Return list of cores that the process shall not run on.
    const ara::core::Vector<std::uint32_t> GetCoreAffinityShallNotRunOn() const noexcept
    {
        return shallNotRunOn_;
    }

    /// @brief Returns the information if the executable should be premapped into memory before its start.
    const bool IsPreMapped() const noexcept
    {
        return isPremapped_;
    }

private:
    ExecutionStateReportingBehavior ParseReportingBehavior(const ara::core::String& value) const;

    std::uint32_t CalculateCrc32Value(ara::core::StringView filePath);

    bool isPlatformApplication_;
    std::chrono::nanoseconds timerResolution_;
    ara::core::Vector<StartupConfiguration> startupConfigs_;
    ExecutionStateReportingBehavior reportingBehavior_;
    ara::core::Optional<ara::core::String> processName_;
    ara::core::String functionClusterAffiliation_;
    std::uint32_t numberOfRestartAttempts_;
    std::uint32_t crc32Value_;
    ara::core::Optional<ara::core::String> executableVersion_;

    /// @brief List of cores where a process shall run on.
    ara::core::Vector<std::uint32_t> shallRunOn_;

    /// @brief List of cores where a process shall not run on.
    ara::core::Vector<std::uint32_t> shallNotRunOn_;

    /// @brief The information if the executable should be premapped into memory before its start.
    bool isPremapped_;
};
} /* namespace config */
} /* namespace internal */
} /* namespace exec */
} /* namespace ara */

#endif  // ARA_EXEC_INTERNAL_CONFIG_EXECUTION_MANIFEST_H_
