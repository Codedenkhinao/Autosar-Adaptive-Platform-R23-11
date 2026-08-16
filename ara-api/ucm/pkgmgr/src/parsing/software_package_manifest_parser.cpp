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

#include "parsing/software_package_manifest_parser.h"

#include "boost/property_tree/ptree.hpp"
#include "boost/property_tree/detail/file_parser_error.hpp"
#include "ara/core/string.h"
#include <memory>
#include "ara/core/string.h"
#include "ara/log/logger.h"
#include "helper.h"
#include "parsing/constants.h"

using boost::property_tree::ptree;
using boost::property_tree::ptree_error;
using boost::property_tree::file_parser_error;

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
using String = ara::core::String;

static ara::log::Logger& logger()
{
    static ara::log::Logger& loggerInstance
        = ara::log::CreateLogger("SPMP", "SoftwarePackageManifestParser context", ara::log::LogLevel::kVerbose);
    return loggerInstance;
}

ara::core::Result<SoftwarePackageManifest> SoftwarePackageManifestParser::Parse(
    const boost::property_tree::ptree& manifestTree) const noexcept
{
    ara::core::Map<String, String> files;
    const auto filesGetResult = manifestTree.get_child_optional(json::kFilesTag);
    if (!filesGetResult.has_value()) {
        logger().LogError() << "No \"files\" tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }
    ParseFileList(filesGetResult.value(), "", files);

    const auto packagerSignatureGetResult = manifestTree.get_optional<std::string>(json::kPackagerSignatureTag);
    if (!packagerSignatureGetResult.has_value()) {
        logger().LogError() << "No \"packagerSignature\" tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }
    const ara::core::String packagerSignature{packagerSignatureGetResult.value()};

    const auto actionTypeParseResult = ParseActionType(manifestTree);
    if (!actionTypeParseResult.HasValue()) {
        return ara::core::Result<SoftwarePackageManifest>::FromError(actionTypeParseResult.Error());
    }

    // do not force tag in case ActionType != Remove
    if (actionTypeParseResult.Value() == ActionType::kRemove) {
        const auto installationBehavior = manifestTree.get_optional<std::string>(json::kInstallationBehaviorTag);
        if (!installationBehavior || *installationBehavior == json::kCannotBeRemoved) {
            logger().LogError() << "Software cluster removal denied";
            return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kSwclRemovalDenied);
        }
    }

    const auto activationActionResult = manifestTree.get_optional<std::string>(json::kActivationActionTag);
    if (!activationActionResult.has_value()) {
        logger().LogError() << "No" << json::kActivationActionTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    const auto categoryResult = manifestTree.get_optional<std::string>(json::kCategoryTag);
    if (!categoryResult.has_value()) {
        logger().LogError() << "No" << json::kCategoryTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    const auto compressedPackageSizeResult
        = manifestTree.get_optional<std::string>(json::kCompressedSoftwarePackageSizeTag);
    if (!compressedPackageSizeResult.has_value()) {
        logger().LogError() << "No" << json::kCompressedSoftwarePackageSizeTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    const auto diagnosticAddressResult = manifestTree.get_optional<std::string>(json::kDiagnosticAddressTag);
    if (!diagnosticAddressResult.has_value()) {
        logger().LogError() << "No" << json::kDiagnosticAddressTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    const auto isDeltaPackageResult = manifestTree.get_optional<std::string>(json::kIsDeltaPackageTag);
    if (!isDeltaPackageResult.has_value()) {
        logger().LogError() << "No" << json::kIsDeltaPackageTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    const auto minUcmSupportedVersionResult = manifestTree.get_optional<std::string>(json::kMinUCMSupportedVersionTag);
    if (!minUcmSupportedVersionResult.has_value()) {
        logger().LogError() << "No" << json::kMinUCMSupportedVersionTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    const auto packagerIDResult = manifestTree.get_optional<std::string>(json::kPackagerIDTag);
    if (!packagerIDResult.has_value()) {
        logger().LogError() << "No" << json::kPackagerIDTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    const auto shortNameResult = manifestTree.get_optional<std::string>(json::kShortNameTag);
    if (!shortNameResult.has_value()) {
        logger().LogError() << "No" << json::kShortNameTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    const auto typeApprovalResult = manifestTree.get_optional<std::string>(json::kTypeApprovalTag);
    if (!typeApprovalResult.has_value()) {
        logger().LogError() << "No" << json::kTypeApprovalTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    const auto ucmIdentifierResult = manifestTree.get_optional<std::string>(json::kUcmIdentifierTag);
    if (!ucmIdentifierResult.has_value()) {
        logger().LogError() << "No" << json::kUcmIdentifierTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    const auto uncompressedPackageSizeResult
        = manifestTree.get_optional<std::string>(json::kUncompressedSoftwarePackageSizeTag);
    if (!uncompressedPackageSizeResult.has_value()) {
        logger().LogError() << "No" << json::kUncompressedSoftwarePackageSizeTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    const auto uuidResult = manifestTree.get_optional<std::string>(json::kUuidTag);
    if (!uuidResult.has_value()) {
        logger().LogError() << "No" << json::kUuidTag << "tag present in the manifest";
        return ara::core::Result<SoftwarePackageManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    return SoftwarePackageManifest{// all fields are required
        actionTypeParseResult.Value(),
        activationActionResult.value(),
        categoryResult.value(),
        compressedPackageSizeResult.value(),
        diagnosticAddressResult.value(),
        isDeltaPackageResult.value(),
        libs::Version(minUcmSupportedVersionResult.value()),
        packagerIDResult.value(),
        shortNameResult.value(),
        typeApprovalResult.value(),
        ucmIdentifierResult.value(),
        uncompressedPackageSizeResult.value(),
        uuidResult.value(),
        files,
        packagerSignature};
}

ara::core::Result<ActionType> SoftwarePackageManifestParser::ParseActionType(
    const boost::property_tree::ptree& manifest) const noexcept
{
    const String actionTypeString = manifest.get<String>("actionType");

    if (actionTypeString == "Update") {
        return ActionType::kUpdate;
    }
    if (actionTypeString == "Install") {
        return ActionType::kInstall;
    }
    if (actionTypeString == "Remove") {
        return ActionType::kRemove;
    }

    logger().LogError() << "No valid action present in the manifest, action type:" << actionTypeString;
    return ara::core::Result<ActionType>::FromError(UcmErrc::kInvalidPackageManifest);
}

void SoftwarePackageManifestParser::ParseFileList(const boost::property_tree::ptree& pt,
    const ara::core::String& key,
    ara::core::Map<String, String>& files) const noexcept
{
    ara::core::String next_key;
    if (!key.empty()) {
        if (pt.empty()) {
            files[key] = pt.data().c_str();
        } else
            next_key = key + "/";
    }
    for (boost::property_tree::ptree::const_iterator it = pt.begin(); it != pt.end(); ++it) {
        ParseFileList(it->second, next_key + it->first, files);
    }
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
