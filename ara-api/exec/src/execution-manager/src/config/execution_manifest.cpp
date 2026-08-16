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

#include "ara/exec/internal/config/execution_manifest.h"
#include "ara/exec/internal/config/core_affinity.h"
#include "ara/exec/internal/exception.h"
#include "ara/exec/internal/logger.h"

#include "apd/manifestreader/manifest_reader.h"
#include "apd/crc/crc.h"

#include <fstream>

namespace ara
{
namespace exec
{
namespace internal
{

namespace config
{

namespace
{

ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("EXMN", "Execution Manifest", ara::exec::internal::kLogLevel);
    return logger;
}

}  // namespace

ExecutionManifest::ExecutionManifest(ara::core::StringView manifestPath, const EnterExitTimeout& defaultTimeout)
    : reportingBehavior_(ExecutionStateReportingBehavior::kReports)  // default value, see TPS_MANI_01279
{
    constexpr auto kPlatformManifest = "executable.platform_application";
    constexpr auto kTimerResolution = "executable.timer_resolution_ns";
    constexpr auto kReportingBehavior = "executable.execution_state_reporting_behavior";
    constexpr auto kExecutableVersion = "executable.version";
    constexpr auto kStartupConfigs = "startup_configs";
    constexpr auto kProcessName = "process_name";
    constexpr auto kFunctionClusterAffiliation = "function_cluster_affiliation";
    constexpr auto kNumberOfRestartAttempts = "number_of_restart_attempts";
    constexpr auto kShallRunOn = "shall_run_on";
    constexpr auto kShallNotRunOn = "shall_not_run_on";
    constexpr auto kPremapping = "pre_mapping";

    auto manifestRes = apd::manifestreader::OpenManifest(manifestPath);
    if (!manifestRes) {
        GetLogger().LogError() << "ExecutionManifest: error opening Manifest at " << manifestPath;
        return;
    }
    auto manifest = std::move(manifestRes).Value();

    auto platformAppRes = manifest->GetValue<bool>(kPlatformManifest);
    isPlatformApplication_ = platformAppRes.ValueOr(false);

    auto processName = manifest->GetValue<ara::core::String>(kProcessName);
    processName_ = ara::core::nullopt;
    if (processName.HasValue()) {
        processName_ = processName.Value();
    }

    auto executableVersion = manifest->GetValue<ara::core::String>(kExecutableVersion);
    executableVersion_ = ara::core::nullopt;
    if (executableVersion.HasValue()) {
        executableVersion_ = executableVersion.Value();
    } else {
        GetLogger().LogWarn() << "No Executable Version defined in Execution Manifest at" << manifestPath;
    }

    auto functionClusterAffiliationRes = manifest->GetValue<ara::core::String>(kFunctionClusterAffiliation);
    if (functionClusterAffiliationRes) {
        functionClusterAffiliation_ = functionClusterAffiliationRes.Value();
    }

    auto coreAffinityShallRunOnRes = manifest->GetArray<CoreAffinity>(kShallRunOn);
    if (coreAffinityShallRunOnRes) {
        for (auto& coreAffinityShallRunOn : coreAffinityShallRunOnRes.Value()) {
            shallRunOn_.push_back(coreAffinityShallRunOn.core_);
        }
    }

    auto coreAffinityShallNotRunOnRes = manifest->GetArray<CoreAffinity>(kShallNotRunOn);
    if (coreAffinityShallNotRunOnRes) {
        for (auto& coreAffinityShallNotRunOn : coreAffinityShallNotRunOnRes.Value()) {
            shallNotRunOn_.push_back(coreAffinityShallNotRunOn.core_);
        }
    }

    auto timerRes = manifest->GetValue<uint64_t>(kTimerResolution);
    timerResolution_ = std::chrono::nanoseconds(timerRes.ValueOr(0));

    auto reportingRes = manifest->GetValue<ara::core::String>(kReportingBehavior);
    if (reportingRes) {
        reportingBehavior_ = ParseReportingBehavior(reportingRes.Value());
    }

    auto restartRes = manifest->GetValue<std::uint32_t>(kNumberOfRestartAttempts);
    numberOfRestartAttempts_ = restartRes.ValueOr(0);  // if not configured, 0 shall be set; see TPS_Manifest

    auto startupConfigsRes = manifest->GetArray<StartupConfiguration>(kStartupConfigs);
    if (!startupConfigsRes) {
        GetLogger().LogError() << "ExecutionManifest: error reading StartupConfigs at" << manifestPath;
        return;
    }
    startupConfigs_ = std::move(startupConfigsRes).Value();

    for (StartupConfiguration& config : startupConfigs_) {
        if (!config.enter_exit_timeout_) {
            config.enter_exit_timeout_ = defaultTimeout;
        }
    }

    if (startupConfigs_.empty()) {
        GetLogger().LogError() << "ExecutionManifest: empty list of StartupConfigs at" << manifestPath;
    }

    crc32Value_ = CalculateCrc32Value(manifestPath);

    auto isPremappedResult = manifest->GetValue<bool>(kPremapping);
    isPremapped_ = isPremappedResult.ValueOr(false);
}

ExecutionManifest::ExecutionStateReportingBehavior ExecutionManifest::ParseReportingBehavior(
    const ara::core::String& value) const
{
    constexpr auto kReports = "reports";
    constexpr auto kDoesNotReport = "does_not_report";

    if (kReports == value) {
        return ExecutionManifest::ExecutionStateReportingBehavior::kReports;
    } else if (kDoesNotReport == value) {
        return ExecutionManifest::ExecutionStateReportingBehavior::kDoesNotReport;
    } else {
        GetLogger().LogError() << "Setting default value for ReportingBehavior due to misconfigured value:" << value;
        return ExecutionManifest::ExecutionStateReportingBehavior::kReports;
    }
}

std::uint32_t ExecutionManifest::CalculateCrc32Value(ara::core::StringView manifestPath)
{
    std::ifstream fileInputStream(manifestPath.data());
    if (!fileInputStream.is_open()) {
        GetLogger().LogError() << "Failed to open file at" << manifestPath << ", set default CRC value 0.";
        return 0;
    }

    ara::core::String inputString((std::istreambuf_iterator<char>(fileInputStream)), std::istreambuf_iterator<char>());
    ara::core::Vector<std::uint8_t> buffer(inputString.begin(), inputString.end());

    apd::crc::BufferView buffer_view(buffer);
    return apd::crc::CRC::CalculateCRC32(buffer_view);
}

}  // namespace config
}  // namespace internal
}  // namespace exec
}  // namespace ara
