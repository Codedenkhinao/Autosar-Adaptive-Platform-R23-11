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

#include "apd/manifestreader/manifest_reader.h"
#include "ara/log/ifc/logging.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "ara/core/map.h"
#include "ara/core/vector.h"
#include "ara/core/result.h"
#include "ara/core/initialization.h"
#include "ara/core/initialization_impl.h"

#include <string>
#include <memory>

namespace
{
static constexpr auto MANIFEST_PATH = "./etc/EM_MANIFEST.json";
static constexpr auto LT_MANIFEST_PATH = "./etc/LT_MANIFEST.json";
static constexpr auto USES_LOGGING_KEY = "executable.uses_logging";
static constexpr auto LOG_PROCESS_ID_KEY = "logtrace_process_id";
static constexpr auto LOG_PROCESS_DESC_KEY = "logtrace_process_desc";
static constexpr auto LOG_MODES_KEY = "logtrace_log_modes";
static constexpr auto LOG_DEFAULT_LEVEL_KEY = "logtrace_default_log_level";
static constexpr auto LOG_FILE_PATH_KEY = "logtrace_file_path";

static constexpr auto DEFAULT_LOG_MODE = ara::log::LogMode::kConsole;
static constexpr auto DEFAULT_LOG_LEVEL = ara::log::LogLevel::kWarn;

ara::log::LogMode ConvertStringVectorToLogMode(const ara::core::Vector<ara::core::String>& input)
{
    static ara::core::Map<ara::core::String, ara::log::LogMode> stringToLogMode{{"NETWORK", ara::log::LogMode::kRemote},
        {"CONSOLE", ara::log::LogMode::kConsole},
        {"FILE", ara::log::LogMode::kFile}};

    ara::log::LogMode mode = DEFAULT_LOG_MODE;

    for (ara::core::String modeStr : input) {
        auto iter = stringToLogMode.find(modeStr);
        if (iter != stringToLogMode.end()) {
            mode = mode | iter->second;
        }
    }

    return mode;
}

ara::log::LogLevel ConvertStringToLogLevel(const ara::core::String& input)
{
    static ara::core::Map<ara::core::String, ara::log::LogLevel> stringToLogLevel{{"FATAL", ara::log::LogLevel::kFatal},
        {"ERROR", ara::log::LogLevel::kError},
        {"WARN", ara::log::LogLevel::kWarn},
        {"INFO", ara::log::LogLevel::kInfo},
        {"DEBUG", ara::log::LogLevel::kDebug},
        {"VERBOSE", ara::log::LogLevel::kVerbose}};

    auto iter = stringToLogLevel.find(input);
    if (iter != stringToLogLevel.end()) {
        return iter->second;
    }

    return DEFAULT_LOG_LEVEL;
}

ara::core::Result<void> ConfigureLogging(std::unique_ptr<apd::manifestreader::Manifest> manifest)
{

    auto idRes = manifest->GetValue<ara::core::String>(LOG_PROCESS_ID_KEY);
    if (!idRes) {
        return ara::core::Result<void>::FromError(idRes.Error());
    }

    auto descRes = manifest->GetValue<ara::core::String>(LOG_PROCESS_DESC_KEY);

    if (!descRes) {
        return ara::core::Result<void>::FromError(descRes.Error());
    }

    auto modesRes = manifest->GetArray<ara::core::String>(LOG_MODES_KEY);
    if (!modesRes) {
        return ara::core::Result<void>::FromError(modesRes.Error());
    }

    auto defaultRes = manifest->GetValue<ara::core::String>(LOG_DEFAULT_LEVEL_KEY);
    if (!defaultRes) {
        return ara::core::Result<void>::FromError(defaultRes.Error());
    }

    auto pathRes = manifest->GetValue<ara::core::String>(LOG_FILE_PATH_KEY);
    if (!pathRes) {
        return ara::core::Result<void>::FromError(pathRes.Error());
    }

    // Convertation from ara::core::String to std::string block
    std::string id(idRes.Value().data(), idRes.Value().size());
    std::string desc(descRes.Value().data(), descRes.Value().size());
    std::string path(pathRes.Value().data(), pathRes.Value().size());
    ara::log::LogMode mode = ConvertStringVectorToLogMode(modesRes.Value());
    ara::log::LogLevel defaultLevel = ConvertStringToLogLevel(defaultRes.Value());
    ara::log::ifc::InitLogging(id, desc, defaultLevel, mode, path);

    return {};
}
}  // namespace

namespace ara
{
namespace core
{

Result<void> Initialize() noexcept
{
    return ara::core::internal::Initialize(MANIFEST_PATH, LT_MANIFEST_PATH);
}

Result<void> Deinitialize() noexcept
{
    return Result<void>{};
}

namespace internal
{
Result<void> Initialize(ara::core::StringView emPath, ara::core::StringView ltPath)
{
    auto manifestRes = apd::manifestreader::OpenManifest(emPath);
    if (!manifestRes) {
        return Result<void>::FromError(manifestRes.Error());
    }

    auto manifest = std::move(manifestRes).Value();
    auto usesLogRes = manifest->GetValue<bool>(USES_LOGGING_KEY);

    if (!usesLogRes) {
        return Result<void>::FromError(usesLogRes.Error());
    }

    auto ltManifestRes = apd::manifestreader::OpenManifest(ltPath);
    if (!ltManifestRes) {
        return Result<void>::FromError(ltManifestRes.Error());
    }

    auto ltManifest = std::move(ltManifestRes).Value();

    if (usesLogRes.Value()) {
        return ConfigureLogging(std::move(ltManifest));
    }

    return Result<void>{};
}
}  // namespace internal

}  // namespace core
}  // namespace ara
