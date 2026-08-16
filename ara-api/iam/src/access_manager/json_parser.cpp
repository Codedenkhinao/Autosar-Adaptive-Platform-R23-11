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

#include <fstream>
#include <iostream>
#include "rapidjson/document.h"
#include "rapidjson/istreamwrapper.h"
#include "rapidjson/schema.h"
#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/iam/ifc/grant/grant_constants.h"
#include "ara/iam/ifc/grant/grant_demo_fc.h"
#include "ara/iam/ifc/grant/grant_json_schema.h"
#include "json_parser.h"

namespace ara
{
namespace iam
{
namespace internal
{

JSONParser::JSONParser()
    : logger_{ara::log::CreateLogger("ACCA", "JSONParser class context")}
{ }

JSONParser::~JSONParser() = default;

ara::core::Result<void> JSONParser::ValidateJson(rapidjson::Document& doc, const bool forceSchemaReload)
{
    using res = ara::core::Result<void>;
    namespace grant = ara::iam::ifc::grant;

    std::lock_guard<std::mutex> lock(mutex_);

    if (!forceSchemaReload || !schema_) {
        schema_.reset();
        rapidjson::Document sd;
        if (sd.Parse(ara::iam::ifc::grant::GetJsonSchema().c_str()).HasParseError()) {
            res::FromError(grant::GrantSerializationErrc::kError);
        }
        schema_ = std::make_unique<rapidjson::SchemaDocument>(sd);
    }

    rapidjson::SchemaValidator validator(*schema_);

    if (!doc.Accept(validator)) {
        res::FromError(grant::GrantSerializationErrc::kValidationError);
    }
    return res::FromValue();
}

ara::core::Optional<std::string> JSONParser::GetProcessFromManifest(const boost::filesystem::path& manifestPath)
{
    if (!boost::filesystem::is_regular_file(manifestPath)) {
        logger_.LogInfo() << "AM: File \"" << manifestPath.c_str() << "\" does not exist.";
        return ara::core::nullopt;
    }

    auto openResult = apd::manifestreader::OpenManifest(manifestPath.c_str());
    if (!openResult) {
        logger_.LogInfo() << "AM: Failed to open \"" << manifestPath.c_str() << "\".";
        return ara::core::nullopt;
    }

    auto manifest = std::move(openResult).Value();
    const auto processName = manifest->GetValue<ara::core::String>("process_name");
    if (!processName.HasValue()) {
        logger_.LogWarn() << "AM: Unable to obtain string from for element \"process_name\"  from file \""
                          << manifestPath.c_str() << "\".";
        return ara::core::nullopt;
    }

    return std::string(processName.Value().c_str());
}

ara::core::Result<std::vector<std::unique_ptr<ara::iam::ifc::grant::Grant>>> JSONParser::ParseGrants(
    const boost::filesystem::path& manifestPath)
{
    namespace grant = ara::iam::ifc::grant;
    using res = ara::core::Result<std::vector<std::unique_ptr<grant::Grant>>>;

    if (!boost::filesystem::is_regular_file(manifestPath)) {
        logger_.LogInfo() << "AM: File \"" << manifestPath.c_str() << "\" does not exist.";
        return res::FromError(grant::GrantSerializationErrc::kFileNotFound);
    }

    std::ifstream ifs(manifestPath.c_str());

    if (ifs.fail()) {
        logger_.LogInfo() << "AM: Unable to open file stream for file \"" << manifestPath.c_str() << "\"";
        return res::FromError(grant::GrantSerializationErrc::kOpenStreamFailed);
    }

    // apd::manifest reader currently does not yet support validation
    // Validation is performed directly with rapidjson. The parsing itself
    // will be done with the apd::manifest reader
    rapidjson::IStreamWrapper isw(ifs);
    rapidjson::Document document;

    if (document.ParseStream(isw).HasParseError()) {
        logger_.LogError() << "AM: Error while loading data from manifest file at path \"" << manifestPath.c_str()
                           << "\"";
        return res::FromError(grant::GrantSerializationErrc::kError);
    }

    const ara::core::Result<void> resValidation = ValidateJson(document, false);
    if (!resValidation.HasValue()) {
        logger_.LogError() << "AM: Unable to load json validation schema";
        return res::FromError(grant::GrantSerializationErrc::kError);
    }

    auto openResult = apd::manifestreader::OpenManifest(manifestPath.c_str());
    if (!openResult) {
        logger_.LogInfo() << "AM: Failed to open \"" << manifestPath.c_str() << "\".";
        return res::FromError(grant::GrantSerializationErrc::kError);
    }

    auto manifest = std::move(openResult).Value();
    const auto processName = manifest->GetValue<ara::core::String>("process_name");

    std::vector<std::unique_ptr<grant::Grant>> result;

    // manifest->Iterate does not support error handling within
    // the callback. The error needs to be stored seperately.
    ara::core::Optional<res> parseGrantsError;

    // In order to locate errors easier the index of the grant is kept.
    // Count the number of lookup calls.
    size_t uiIndex = 0;

    const auto fctParseSingleGrant = [&](const apd::manifestreader::ManifestNode& node) {
        // Skip futher parsing if there has already been an error
        if (parseGrantsError.has_value()) {
            return;
        }

        std::unique_ptr<ara::iam::ifc::grant::Grant> tmp
            = std::move(this->JSONParser::ProcessSingleGrant(node, uiIndex, manifestPath));

        if (tmp) {
            result.emplace_back(std::move(tmp));
        } else {
            parseGrantsError = res::FromError(grant::GrantSerializationErrc::kError);
        }
        ++uiIndex;
    };

    const ara::core::Result<void> iterateResult = manifest->Iterate("grants", fctParseSingleGrant);

    if (!iterateResult.HasValue()) {
        logger_.LogInfo() << "AM: Error orccured during iteration of node grants in file \"" << manifestPath.c_str()
                          << "\".";
        return res::FromError(grant::GrantSerializationErrc::kError);
    }

    if (parseGrantsError.has_value()) {
        logger_.LogInfo() << "AM: Error orccured during parsing of a grant in file \"" << manifestPath.c_str() << "\".";
        return res::FromError(parseGrantsError->Error());
    }

    return res::FromValue(std::move(result));
}

std::unique_ptr<ara::iam::ifc::grant::Grant> JSONParser::ProcessSingleGrant(
    const apd::manifestreader::ManifestNode& value,
    const size_t index,
    const boost::filesystem::path& manifestPath) const
{
    namespace grant = ara::iam::ifc::grant;

    const auto grantType = value.GetValue<ara::core::String>(grant::Grant::kJsonTypeAttributeName);
    if (!grantType.HasValue()) {
        logger_.LogError() << "AM: Error while loading data from manifest file at path" << manifestPath.c_str()
                           << "\". Element" << (index + 1) << "of \"grants\" does not contain a string member named \""
                           << grant::Grant::kJsonTypeAttributeName << "\"";
        return nullptr;
    }

    if (grantType.Value() == grant::GrantDemoFC::kTypeStr) {
        // Grant of type GrantDemoFC
        return this->ParseSingleGrant<grant::GrantDemoFC>(value, index, manifestPath);
    } else {
        // Unsupported grant type
        logger_.LogError() << "AM: Error while loading data from manifest file at path \"" << manifestPath.c_str()
                           << "\". Element" << (index + 1) << "of \"grants\" does not contain a known "
                           << grant::Grant::kJsonTypeAttributeName << "\"" << grantType.Value() << "\"";
        return nullptr;
    }
    static_assert(1 == static_cast<std::underlying_type<grant::EGrantType>::type>(grant::EGrantType::kGrantCount),
        "Code needs to be extended to additional grants");
}

template <typename T>
std::unique_ptr<T> JSONParser::ParseSingleGrant(const apd::manifestreader::ManifestNode& value,
    const rapidjson::size_t index,
    const boost::filesystem::path& manifestPath) const
{
    ara::core::Result<T> tmp = T::ParseJson(value);

    if (!tmp.HasValue()) {
        logger_.LogError() << "AM: Error while loading data from manifest file at path \"" << manifestPath.c_str()
                           << "\". Element" << (index + 1) << "of \"grants\" does not contain a valid grant";
        return nullptr;
    }

    return std::make_unique<T>(std::move(tmp.Value()));
}

}  // namespace internal
}  // namespace iam
}  // namespace ara
