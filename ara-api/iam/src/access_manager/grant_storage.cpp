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

#include "ara/iam/ifc/grant/grant.h"
#include "ara/iam/ifc/grant/grant_process.h"
#include "grant_storage.h"
#include "json_parser.h"
#include "ara/iam/ifc/grant/grant_serialization_error_domain.h"
namespace ara
{
namespace iam
{
namespace internal
{

GrantStorage::GrantStorage()
    : jsonParser_(std::make_unique<JSONParser>())
{ }

GrantStorage::GrantStorage(std::unique_ptr<JSONParserInterface> jsonParser)
    : jsonParser_(std::move(jsonParser))
{ }

ara::core::Result<size_t> GrantStorage::AppendGrants(const boost::filesystem::path& manifestPath,
    const ara::core::Optional<ara::exec::ProcessSpecifier>& process,
    ara::log::Logger& logger)
{
    using res = ara::core::Result<size_t>;

    try {
        size_t numberOfAddedGrants = 0;

        // Parse json
        ara::core::Result<std::vector<std::unique_ptr<ara::iam::ifc::grant::Grant>>> newGrants
            = jsonParser_->ParseGrants(manifestPath);

        if (!newGrants.HasValue()) {
            return res::FromError(newGrants.Error());
        }

        // Add grants to internal storage
        std::vector<std::unique_ptr<ara::iam::ifc::grant::Grant>> newGrantsToAdd(std::move(newGrants).Value());
        for (auto& item : newGrantsToAdd) {

            // If a grant of base class GrantProcss is loaded the process information
            // is beeing updated.
            ara::iam::ifc::grant::GrantProcess* pGrantProcess
                = dynamic_cast<ara::iam::ifc::grant::GrantProcess*>(item.get());
            if (nullptr != pGrantProcess) {
                if (!process.has_value()) {
                    // No process information has been supplied externally.
                    // In this case the grant will be ignored.

                    logger.LogWarn() << "Grant \"" << pGrantProcess->ToString()
                                     << "\" will me ignored. No process information avaliable.";
                    continue;
                }

                // Update the process information before adding the grant.
                pGrantProcess->SetProcess(*process);
            }

            if (this->AppendGrant(std::move(item))) {
                ++numberOfAddedGrants;
            }
        }
        return numberOfAddedGrants;
    } catch (const std::exception& e) {
        logger.LogError() << "caught std::exception in GrantStorage::AppendGrants: " << e.what();
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }
}

ara::core::Result<void> GrantStorage::AppendGrantsSingleFolder(const boost::filesystem::path& rootPath,
    const std::string& manifestNameGrants,
    const std::string& manifestNameProcess,
    ara::log::Logger& logger)
{
    using res = ara::core::Result<void>;

    try {
        logger.LogInfo() << "Checking subdirectory \"" << rootPath.c_str() << "\":";

        const boost::filesystem::path mainfestPathGrants = rootPath / manifestNameGrants;

        if (boost::filesystem::is_regular_file(mainfestPathGrants)) {
            logger.LogInfo() << "-> File \"" << mainfestPathGrants.c_str() << "\" does exist. Parsing grants.";

            // Obtain the process information
            const ara::core::Optional<ara::exec::ProcessSpecifier> process
                = GetProcessFromManifest((rootPath / manifestNameProcess), logger);

            // Load grants from folder
            const ara::core::Result<size_t> tmpResult = this->AppendGrants(mainfestPathGrants, process, logger);

            if (!tmpResult.HasValue()) {
                if (tmpResult.Error() == ara::iam::ifc::grant::GrantSerializationErrc::kFileNotFound
                    || tmpResult.Error() == ara::iam::ifc::grant::GrantSerializationErrc::kOpenStreamFailed) {

                    logger.LogInfo() << "-> File '" << mainfestPathGrants.c_str() << "' could not be loaded.";

                    return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
                }

                logger.LogInfo() << "-> Other error while processing '" << mainfestPathGrants.c_str() << "'.";

                // If any parsing fails the first error will be returned.
                return res::FromError(tmpResult.Error());
            }
        } else {
            logger.LogInfo() << "File \"" << mainfestPathGrants.c_str() << "\" does not exist. Skipping folder.";
        }
        return res::FromValue();
    } catch (const std::exception& e) {
        logger.LogError() << "caught std::exception in GrantStorage::AppendGrantsSingleFolder: " << e.what();
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }
}

ara::core::Optional<ara::exec::ProcessSpecifier> GrantStorage::GetProcessFromManifest(
    const boost::filesystem::path& mainfestPathProcess,
    ara::log::Logger& logger)
{
    try {
        ara::core::Optional<ara::exec::ProcessSpecifier> process;
        const ara::core::Optional<std::string> processName = jsonParser_->GetProcessFromManifest(mainfestPathProcess);

        if (processName.has_value()) {
            ara::core::Result<ara::exec::ProcessSpecifier> proc
                = ara::exec::ProcessSpecifier::Create(processName->c_str());

            // The the process has an invalid value no process (nullopt) is returned
            if (proc.HasValue()) {
                process = std::move(proc.Value());
            }
        }

        if (process.has_value()) {
            logger.LogInfo() << "-> Process name \"" << process->ToString() << "\" extracted from file \""
                             << mainfestPathProcess.c_str() << "\".";
        } else {
            logger.LogInfo() << "-> No Process name extracted from file \"" << mainfestPathProcess.c_str() << "\".";
        }

        return process;
    } catch (const std::exception& e) {
        logger.LogWarn() << "caught std::exception in GrantStorage::GetProcessFromManifest while parsing file \""
                         << mainfestPathProcess.c_str() << +"\": " << e.what();
        logger.LogWarn() << "No process information will be used.";
        return ara::core::nullopt;
    }
}
ara::core::Result<void> GrantStorage::AppendGrantsFromSubfolders(const boost::filesystem::path& rootPath,
    const std::string& manifestNameGrants,
    const std::string& manifestNameProcess,
    ara::log::Logger& logger)
{
    using res = ara::core::Result<void>;
    try {

        logger.LogInfo() << "Checking subfolder of root folder \"" << rootPath.c_str() << "\" to obtain grants.";

        if (!boost::filesystem::is_directory(rootPath)) {
            logger.LogError() << "\"" << rootPath.c_str() << "\" is not a directory ";
            return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
        }

        const boost::filesystem::directory_iterator end_iter;

        for (boost::filesystem::directory_iterator iter(rootPath); iter != end_iter; ++iter) {
            if (!boost::filesystem::is_directory(*iter)) {
                continue;
            }
            ara::core::Result<void> tmpResult
                = AppendGrantsSingleFolder(*iter, manifestNameGrants, manifestNameProcess, logger);

            if (!tmpResult.HasValue()) {
                // Return a general error, since the caller does not know which files
                // were used / which one caused the first error
                return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
            }
        }

        // No errors occurred
        return res::FromValue();

    } catch (const std::exception& e) {
        logger.LogError() << "caught std::exception in GrantStorage::AppendGrantsFromSubfolders: " << e.what();
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }
}

bool GrantStorage::AppendGrant(std::unique_ptr<ara::iam::ifc::grant::Grant> grant)
{
    // Only valid and new grants are stored.
    if (grant && !this->HasGrant(*grant)) {
        const ara::iam::ifc::grant::Grant* key = grant.get();
        grants_.emplace(key, std::move(grant));
        return true;
    }
    return false;
}

bool GrantStorage::HasGrant(const ara::iam::ifc::grant::Grant& grant) const
{
    return (grants_.find(&grant) != grants_.end());
}

bool GrantStorage::HasAnyGrants() const
{
    return !(grants_.empty());
}

size_t GrantStorage::GetGrantCount() const
{
    return grants_.size();
}

void GrantStorage::LogAllGrants(ara::log::Logger& logger) const
{
    logger.LogInfo() << "Loaded grants:";
    for (const auto& kv : grants_) {
        if (!kv.second) {
            continue;
        }
        logger.LogInfo() << "* " << kv.second->ToString();
    }
    logger.LogInfo() << "Total of " << grants_.size() << " grants loaded.";
}

bool GrantStorage::KeyWrapperLess::operator()(const ara::iam::ifc::grant::Grant* lhs,
    const ara::iam::ifc::grant::Grant* rhs) const
{
    // The comparison is able to handle nullpointers.
    if (lhs == rhs) {
        return false;
    } else if (nullptr == lhs) {
        return true;
    } else if (nullptr == rhs) {
        return false;
    } else {
        return (lhs->Compare(*rhs) < 0);
    }
}

}  // namespace internal
}  // namespace iam
}  // namespace ara
