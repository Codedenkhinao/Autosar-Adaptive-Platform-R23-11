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

#include "parsing/software_package_parser_impl.h"

#include "ara/core/string.h"
#include "ara/core/vector.h"

#include "crypto/crypto.h"
#include "extraction/filesystem.h"

#include "parsing/software_package.h"
#include "parsing/software_package_manifest.h"
#include "parsing/software_cluster_manifest.h"
#include "parsing/software_cluster_manifest_parser.h"
#include "parsing/software_package_manifest_parser.h"
#include "error_domain_ucm.h"
#include "ara/log/logger.h"

#include <memory>
#include <algorithm>

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

static constexpr const char* const kSwpManifest = "SWPKG_MANIFEST.json";
static constexpr const char* const kSwpSignature = "SWPKG_MANIFEST.sig";
static constexpr const char* const kSwclManifest = "SWCL_MANIFEST.json";
static constexpr const char* const kSwclSignature = "SWCL_MANIFEST.sig";
static constexpr const char* const kSeparator = "/";

static ara::log::Logger& logger()
{
    static ara::log::Logger& loggerInstance
        = ara::log::CreateLogger("SPPI", "SoftwarePackageParserImpl context", ara::log::LogLevel::kVerbose);
    return loggerInstance;
}

SoftwarePackageParserImpl::SoftwarePackageParserImpl(const libs::Crypto& cr,
    const ManifestParser<SoftwareClusterManifest>& swclManifestParser,
    const ManifestParser<SoftwarePackageManifest>& swPackageManifestParser) noexcept
    : cr_(cr)
    , fs_(cr_.fs_)
    , swclManifestParser_(swclManifestParser)
    , swPackageManifestParser_(swPackageManifestParser)
{ }

ara::core::Result<SoftwarePackage> SoftwarePackageParserImpl::Parse(
    const ara::core::String& extractionDirectory) const noexcept
{
    const auto swclManifestPath = extractionDirectory + kSeparator + kSwclManifest;
    const auto swpManifestPath = extractionDirectory + kSeparator + kSwpManifest;
    const auto swpSignaturePath = extractionDirectory + kSeparator + kSwpSignature;

    const auto swpkgParseResult = swPackageManifestParser_.ParseFromFile(swpManifestPath, fs_);
    if (!swpkgParseResult.HasValue()) {
        logger().LogError() << "Parsing manifest at:" << swpManifestPath << "failed";
        return ara::core::Result<SoftwarePackage>::FromError(swpkgParseResult.Error());
    }

    if (!fs_.DoesFileExist(swpSignaturePath)) {
        return ara::core::Result<SoftwarePackage>::FromError(UcmErrc::kAuthenticationFailed);
    }

    const SoftwarePackageManifest& swpkgManifest{swpkgParseResult.Value()};
    if (!cr_.VerifyMessage(swpkgManifest.packagerSignature_, swpManifestPath, swpSignaturePath)) {
        return ara::core::Result<SoftwarePackage>::FromError(UcmErrc::kAuthenticationFailed);
    }

    const auto swclSignaturePath = extractionDirectory + kSeparator + kSwclSignature;
    const auto swclParseResult = swclManifestParser_.ParseFromFile(swclManifestPath, fs_);
    if (!swclParseResult.HasValue()) {
        return ara::core::Result<SoftwarePackage>::FromError(swclParseResult.Error());
    }

    if (!fs_.DoesFileExist(swclSignaturePath)) {
        return ara::core::Result<SoftwarePackage>::FromError(UcmErrc::kAuthenticationFailed);
    }

    if (!cr_.VerifyMessage(swclParseResult.Value().vendorSignature_, swclManifestPath, swclSignaturePath)) {
        return ara::core::Result<SoftwarePackage>::FromError(UcmErrc::kAuthenticationFailed);
    }

    SoftwareCluster swCluster(swclParseResult.Value(), swclManifestPath);
    const ara::core::Vector<ara::core::String> files = fs_.GetFilesRecursive(extractionDirectory);

    if (files.empty()) {
        return ara::core::Result<SoftwarePackage>::FromError(UcmErrc::kPackageInconsistent);
    }

    // Check if all files in swpkg_manifest exist
    const auto isAnyMissing = std::any_of(
        swpkgManifest.files_.begin(), swpkgManifest.files_.end(), [this, files, extractionDirectory](const auto& pair) {
            return std::find(files.begin(), files.end(), extractionDirectory + kSeparator + pair.first) == files.end();
        });

    if (isAnyMissing) {
        return ara::core::Result<SoftwarePackage>::FromError(UcmErrc::kPackageInconsistent);
    }

    const ara::core::Vector<ara::core::String> filesRelative = fs_.GetFilesRecursiveRelative(extractionDirectory);
    // Check if files in the extractionDirectory are listed on SWPKG_MANIFEST.json
    for (const ara::core::String& filePath : filesRelative) {
        const ara::core::String file = fs_.ExtractFileName(filePath);
        if (file != kSwpManifest && file != kSwpSignature
            && swpkgManifest.files_.find(filePath) == swpkgManifest.files_.cend()) {
            return ara::core::Result<SoftwarePackage>::FromError(UcmErrc::kPackageInconsistent);
        }
    }

    return SoftwarePackage{swpkgManifest, extractionDirectory, swCluster};
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
