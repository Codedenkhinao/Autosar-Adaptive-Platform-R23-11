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

/// @file
/// @brief Storage class for the grants

#ifndef ARA_IAM_INTERNAL_GRANT_STORAGE_H_
#define ARA_IAM_INTERNAL_GRANT_STORAGE_H_

#include <memory>
#include <map>
#include "boost/filesystem.hpp"
#include "ara/log/logger.h"
#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/iam/ifc/grant/grant.h"
#include "ara/exec/process_specifier.h"
#include "json_parser_interface.h"

namespace ara
{
namespace iam
{
namespace internal
{
/// @brief Helper class to store grants and check if a grant contained in the storage
///
class GrantStorage
{
public:
    /// @brief Construct a new GrantStorage object with the default json parser JSONParser.
    ///
    GrantStorage();

    /// @brief Construct a new GrantStorage object with a custom JSONParser
    ///
    /// @param jsonParser JSONParser
    explicit GrantStorage(std::unique_ptr<JSONParserInterface> jsonParser);

    /// @brief Destroy the Grant Storage object
    ~GrantStorage() = default;

    /// @brief Loads all grants stored contained in the subdirectories directly
    ///        under the rootPath
    ///
    /// @param rootPath Folder containing all Subfolders with grants
    /// @param manifestNameGrants Filename/path of the manifests containing the grants (Filename needs to be identical
    /// for each folder)
    /// @param manifestNameProcess Filename/path of the manifests containing the process name (Filename needs to be
    /// identical for each folder)
    /// @param logger Logger for log output
    /// @return ara::core::Result<void> See AppendGrants for error code
    ara::core::Result<void> AppendGrantsFromSubfolders(const boost::filesystem::path& rootPath,
        const std::string& manifestNameGrants,
        const std::string& manifestNameProcess,
        ara::log::Logger& logger);

    /// @brief Parse grant json file and append the stored grants to the internal data structure
    ///
    /// @param manifestPath Path the the manifest file containing the grants
    /// @param process Process to be used for grants of base class GrantProcess
    /// @param logger Logger for log output
    /// @returns ara::core::Result<size_t> See JSONParserInterface::ParseGrants for error codes. Otherwise the number
    /// of added grants.
    ara::core::Result<size_t> AppendGrants(const boost::filesystem::path& manifestPath,
        const ara::core::Optional<ara::exec::ProcessSpecifier>& process,
        ara::log::Logger& logger);

    /// @brief Add grant to the internal sotorage structure
    ///
    /// @param grant Grant

    /// @returns true if the grant has been added. false if it already exists or if no grant has been added
    bool AppendGrant(std::unique_ptr<ara::iam::ifc::grant::Grant> grant);

    /// @brief Check if the grant is stored in the internal data structure
    ///
    /// @param grant Grant
    /// @returns true, if grant is stored in the internal data structure
    bool HasGrant(const ara::iam::ifc::grant::Grant& grant) const;

    /// @brief Check if any grants have been defined
    ///
    /// @returns true, if list of grants is not empty
    bool HasAnyGrants() const;

    /// @brief Get the number of stored grants
    ///
    /// @return Number of grants
    size_t GetGrantCount() const;

    /// @brief Logs all loaded grants as info log entry
    ///
    /// @param logger Logger
    void LogAllGrants(ara::log::Logger& logger) const;

protected:
    /// @brief Get the Process From Manifest object
    ///
    /// @param mainfestPathProcess Path to the execution manifest
    /// @param logger Logger for log output
    /// @return Process or nullopt
    ara::core::Optional<ara::exec::ProcessSpecifier> GetProcessFromManifest(
        const boost::filesystem::path& mainfestPathProcess,
        ara::log::Logger& logger);

private:
    ara::core::Result<void> AppendGrantsSingleFolder(const boost::filesystem::path& rootPath,
        const std::string& manifestNameGrants,
        const std::string& manifestNameProcess,
        ara::log::Logger& logger);

    /// @brief Helper struct for less comparison.
    ///
    struct KeyWrapperLess
    {
        /// @brief less comparison function for std::map
        ///
        /// @param lhs Pointer to instance of Grant
        /// @param rhs Pointer to instance of Grant
        /// @returns less comparison
        bool operator()(const ara::iam::ifc::grant::Grant* lhs, const ara::iam::ifc::grant::Grant* rhs) const;
    };

    std::map<const ara::iam::ifc::grant::Grant*,
        std::unique_ptr<ara::iam::ifc::grant::Grant>,
        GrantStorage::KeyWrapperLess>
        grants_;  ///< Map containing grants. The key of the map is a pointer to the grant itself. The used comparison
                  ///< function is comparing the content and not the pointer value itself.

    std::unique_ptr<JSONParserInterface> jsonParser_;  ///< JSONParserInterface
};

}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_GRANT_STORAGE_H_
