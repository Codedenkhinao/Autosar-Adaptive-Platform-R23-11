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
/// @brief Json Parser for the grants

#ifndef ARA_IAM_INTERNAL_JSON_PARSER_H_
#define ARA_IAM_INTERNAL_JSON_PARSER_H_

#include <memory>
#include <mutex>
#include <memory>
#include <vector>
#include "ara/log/logger.h"
#include "ara/core/optional.h"
#include "json_parser_interface.h"
#include "apd/manifestreader/manifest_reader.h"
#include "rapidjson/fwd.h"
namespace ara
{
namespace iam
{
namespace internal
{
/// @brief Implementation of JSONParserInterface
///
class JSONParser : public JSONParserInterface
{
public:
    /// @brief Construct a new JSONParser object
    JSONParser();

    /// @brief Destroy the JSONParser object
    virtual ~JSONParser();

    /// @brief Parse single manifest file
    ///
    /// @param manifestPath Path to manifest
    /// @returns Vector containing grants or GrantSerializationErrc
    ara::core::Result<std::vector<std::unique_ptr<ara::iam::ifc::grant::Grant>>> ParseGrants(
        const boost::filesystem::path& manifestPath) override;

    /// @brief Get the Process From manifest file
    ///
    /// @param manifestPath Path to the manifest
    /// @return Value of the entry process_name or nullopt if it could not be determined
    ara::core::Optional<std::string> GetProcessFromManifest(const boost::filesystem::path& manifestPath) override;

private:
    /// @brief Internal method to parse a single grant
    ///
    /// @param value json node
    /// @param index number of grant in the file
    /// @param manifestPath path to the manifest
    /// @returns std::unique_ptr<ara::iam::ifc::grant::Grant> Pointer to grant
    std::unique_ptr<ara::iam::ifc::grant::Grant> ProcessSingleGrant(const apd::manifestreader::ManifestNode& value,
        const size_t index,
        const boost::filesystem::path& manifestPath) const;

    /// @brief Internal method to parse a single grant
    ///
    /// @tparam T Classname of the grant
    /// @param value json node
    /// @param index number of grant in the file
    /// @param manifestPath path to the manifest
    /// @returns std::unique_ptr<T> Pointer to grant
    template <typename T>
    std::unique_ptr<T> ParseSingleGrant(const apd::manifestreader::ManifestNode& value,
        const size_t index,
        const boost::filesystem::path& manifestPath) const;

    /// @brief Validate the json
    ///
    /// @param doc document
    /// @param forceSchemaReload true, if schema should be reloaded
    /// @returns See GrantSerializationErrc
    ara::core::Result<void> ValidateJson(rapidjson::Document& doc, const bool forceSchemaReload);

    ara::log::Logger& logger_;  ///< Logger instance for logging messages

    std::unique_ptr<rapidjson::SchemaDocument> schema_;  ///< Json schema for validation of grants

    std::mutex mutex_;  ///< Mutex to access schema_
};

}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_JSON_PARSER_H_
