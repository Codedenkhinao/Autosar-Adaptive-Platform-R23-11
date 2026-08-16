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

#include "ara/exec/internal/exception.h"
#include "ara/exec/internal/executables_parser.h"
#include "ara/exec/internal/config/execution_manifest.h"
#include "ara/exec/internal/filesystem.h"

#include "ara/log/logger.h"

#include "apd/manifestreader/manifest_reader.h"

namespace
{
ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger = ara::log::CreateLogger("ExPa", "Executables Parser", ara::log::LogLevel::kInfo);
    return logger;
}

const ara::core::String kManifestFileName("EM_MANIFEST");
const ara::core::String kOptDirPath("opt");
const ara::core::String kBinDirName("bin");
const ara::core::String kEtcDirName("etc");

}  // namespace

namespace ara
{
namespace exec
{
namespace internal
{

ExecutablesParser::ExecutablesParser(const ara::core::String& rootPath,
    const ara::core::String& ucmFilePath,
    const config::EnterExitTimeout& defaultProcessTimeout,
    std::shared_ptr<TrustedPlatform> trustedPlatform)
    : listOfExecutablesResult_{ExecManifestParsingErrc::kDirectoryStructureCorrupt}
    , rootPath_(rootPath)
    , ucmFilePath_(rootPath + ucmFilePath)
    , defaultProcessTimeout_(defaultProcessTimeout)
    , trustedPlatform_(trustedPlatform)
{ }

ara::core::Result<ara::core::Vector<Executable>>&& ExecutablesParser::ParseDirectories()
{
    listOfExecutablesResult_
        = ara::core::Result<ara::core::Vector<Executable>>{ExecManifestParsingErrc::kDirectoryStructureCorrupt};
    listOfExecutables_.clear();
    listOfExecutablePaths_.clear();
    executableDirectories_.clear();

    GetLogger().LogInfo() << "Searching for directories with Executables.";

    const ara::core::String applicationsDirectory = rootPath_ + kOptDirPath;

    executableDirectories_ = Filesystem::GetSubdirectories(applicationsDirectory);
    LoadUcmOptions();

    if (executableDirectories_.empty()) {
        GetLogger().LogFatal() << "Found no directories with Executables.";
        return std::move(listOfExecutablesResult_);
    }

    LoadExecutablePaths();

    ara::core::Result<void> loadExecutablesResult = LoadExecutables();
    if (!loadExecutablesResult) {
        listOfExecutablesResult_.EmplaceError(loadExecutablesResult.Error());
        return std::move(listOfExecutablesResult_);
    }

    listOfExecutablesResult_.EmplaceValue(std::move(listOfExecutables_));

    return std::move(listOfExecutablesResult_);
}

ara::core::Result<void> ExecutablesParser::LoadExecutables() noexcept
{
    GetLogger().LogInfo() << "Creating Executables from the extracted paths.";

    listOfExecutables_.reserve(listOfExecutablePaths_.size());

    for (const auto pathTuple : listOfExecutablePaths_) {
        ara::core::String const applicationDir = std::get<0>(pathTuple);
        ara::core::String const executablePath = std::get<1>(pathTuple);
        ara::core::String const manifestPath = std::get<2>(pathTuple);

        config::ExecutionManifest executionManifest{manifestPath, defaultProcessTimeout_};
        if (executionManifest.GetStartupConfigs().empty()) {
            GetLogger().LogError() << "Ignoring" << Filesystem::ExtractFileName(executablePath)
                                   << "as it has no StartupConfigs in its Execution Manifest.";
            continue;
        }

        listOfExecutables_.emplace_back(std::move(executionManifest), applicationDir, executablePath);
    }

    if (listOfExecutables_.empty()) {
        GetLogger().LogError() << "Invalid configuration. No proper Executables found.";
        return ara::core::Result<void>{ExecManifestParsingErrc::kDirectoryStructureCorrupt};
    }

    GetLogger().LogInfo() << "Found" << listOfExecutables_.size() << "Executables.";
    return ara::core::Result<void>{};
}

void ExecutablesParser::LoadExecutablePaths() noexcept
{
    listOfExecutables_.reserve(executableDirectories_.size());
    for (const auto& dir : executableDirectories_) {
        // Look for binaries
        const ara::core::String binDir(Filesystem::BuildPath(dir, kBinDirName));
        const ara::core::Vector<ara::core::String> binaries = Filesystem::GetFiles(binDir);
        if (binaries.size() == 1U) {
            GetLogger().LogDebug() << "Found Binary in" << binDir;
        } else {
            GetLogger().LogError() << "Exactly one binary per folder is allowed. Skip" << binDir;
            continue;
        }

        if (!trustedPlatform_->CheckExecutable(binaries.at(0))) {
            GetLogger().LogError() << "Could not establish authenticity of" << binaries.at(0)
                                   << ". Ignoring the executable because Execution Manager is in Strict Mode.";
            continue;
        }

        // Look for Execution Manifests
        const ara::core::String etcDir(Filesystem::BuildPath(dir, kEtcDirName));
        const ara::core::Vector<ara::core::String> manifestFileNames
            = Filesystem::GetFilesStartingWith(etcDir, kManifestFileName);
        if (manifestFileNames.size() == 1U) {
            GetLogger().LogDebug() << "Found Execution Manifest in" << etcDir;
        } else {
            GetLogger().LogError() << "Exactly one Execution Manifest per folder is allowed. Skip" << etcDir << "and"
                                   << binDir;
            continue;
        }

        if (!trustedPlatform_->CheckExecutionManifest(manifestFileNames.at(0))) {
            GetLogger().LogError() << "Could not establish authenticity of" << manifestFileNames.at(0)
                                   << ". Ignoring the executable because Execution Manager is in Strict Mode.";
            continue;
        }

        // put pair of binary path and Execution Manifest path into the list.
        listOfExecutablePaths_.emplace_back(std::make_tuple(dir, binaries.front(), manifestFileNames.front()));
    }
}

void ExecutablesParser::LoadUcmOptions()
{
    auto processesFileRes = apd::manifestreader::OpenManifest(ara::core::String(ucmFilePath_));
    if (!processesFileRes) {
        GetLogger().LogError() << "Executables Parser failed to open UCM manifest at" << ucmFilePath_;
        return;
    }
    auto processesFile = std::move(processesFileRes).Value();

    constexpr auto kKey = "key";
    constexpr auto kProcessList = "value.string";
    constexpr auto kChecksum = "checksum";

    auto keyRes = processesFile->GetValue<ara::core::String>(kKey);
    auto processListRes = processesFile->GetArray<ara::core::String>(kProcessList);
    auto checksumRes = processesFile->GetValue<std::uint32_t>(kChecksum);

    if (!keyRes) {
        GetLogger().LogError() << "Executables Parser failed to read key from" << ucmFilePath_;
    } else {
        GetLogger().LogInfo() << "Executables Parser read key" << keyRes.Value() << "from" << ucmFilePath_;
    }

    if (!checksumRes) {
        GetLogger().LogError() << "Executables Parser failed to read checksum from" << ucmFilePath_;
    } else {
        GetLogger().LogInfo() << "Executables Parser read checksum" << checksumRes.Value() << "from" << ucmFilePath_;
    }

    if (!processListRes) {
        GetLogger().LogError() << "Executables Parser failed to read processes from" << ucmFilePath_;
        return;
    }

    ara::core::Vector<ara::core::String> processesList = processListRes.ValueOr(ara::core::Vector<ara::core::String>());
    for (auto process : processesList) {
        GetLogger().LogDebug() << "Found link to process directory" << process << "in" << ucmFilePath_;
        if (std::find_if(executableDirectories_.begin(),
                executableDirectories_.end(),
                [process](ara::core::String s) { return s == process; })
            == executableDirectories_.end()) {
            GetLogger().LogInfo() << "Executables Parser adds directory" << process << "to executableDirectories.";
            executableDirectories_.emplace_back(process);
        }
    }

    return;
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
