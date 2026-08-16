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

#include "parsing/software_cluster_manifest_parser.h"

#include "boost/property_tree/ptree.hpp"
#include "boost/property_tree/detail/file_parser_error.hpp"
#include "boost/property_tree/json_parser.hpp"

#include "parsing/version.h"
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

static ara::log::Logger& logger()
{
    static ara::log::Logger& loggerInstance
        = ara::log::CreateLogger("SCMP", "SoftwareClusterManifestParser context", ara::log::LogLevel::kVerbose);
    return loggerInstance;
}

ara::core::Result<SoftwareClusterManifest> SoftwareClusterManifestParser::Parse(
    const boost::property_tree::ptree& manifestTree) const noexcept
{
    const auto previousVersionOpt = manifestTree.get_optional<std::string>(json::kPreviousVersionTag);
    if (!previousVersionOpt.has_value()) {
        logger().LogError() << "previousVersion tag does not exist";
        return ara::core::Result<SoftwareClusterManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }
    libs::Version previousVersion{previousVersionOpt.value()};

    const auto versionOpt = manifestTree.get_optional<std::string>(json::kVersionTag);
    if (!versionOpt.has_value()) {
        logger().LogError() << "version tag does not exist";
        return ara::core::Result<SoftwareClusterManifest>::FromError(UcmErrc::kInvalidPackageManifest);
    }
    libs::Version version{versionOpt.value()};

    const auto filesOpt = manifestTree.get_optional<std::string>(json::kFilesTag);
    ara::core::Map<String, String> files;
    if (filesOpt.has_value()) {
        ParseFileList(manifestTree.get_child(json::kFilesTag), "", files);
    }

    ara::core::String vendorSignature;
    const auto vendorSignatureOpt = manifestTree.get_optional<std::string>(json::kVendorSignatureTag);
    if (vendorSignatureOpt.has_value()) {
        vendorSignature = vendorSignatureOpt.value();
    }

    return SoftwareClusterManifest{manifestTree.get<std::string>(json::kCategoryTag),
        manifestTree.get<std::string>(json::kChangesTag),
        manifestTree.get<std::string>(json::kLicenseTag),
        previousVersion,
        manifestTree.get<std::string>(json::kShortNameTag),
        manifestTree.get<std::string>(json::kUuidTag),
        manifestTree.get<std::string>(json::kUriTag),
        manifestTree.get<std::string>(json::kVendorIDTag),
        version,
        manifestTree.get<std::string>(json::kTypeApprovalTag),
        ParseDependsField(manifestTree, json::kShortNameTag),
        ParseStringArray(manifestTree, json::kClaimedFunctionGroupTag),
        files,
        vendorSignature};
}

ara::core::Vector<String> SoftwareClusterManifestParser::ParseStringArray(const ptree& manifestTree,
    const String& key) const noexcept
{
    ara::core::Vector<String> names;
    for (auto const& application : manifestTree.get_child(key.c_str())) {
        names.emplace_back(application.second.get_value<String>());
    }
    return names;
}

ara::core::Vector<String> SoftwareClusterManifestParser::ParseDependsField(const ptree& manifestTree,
    const String& key) const noexcept
{
    ara::core::Vector<String> names;
    for (auto const& dependency : manifestTree.get_child(json::kDependsTag)) {
        names.emplace_back(dependency.second.get_child(key.c_str()).get_value<String>());
    }
    return names;
}

void SoftwareClusterManifestParser::ParseFileList(const boost::property_tree::ptree& pt,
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
