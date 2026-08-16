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

#ifndef ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_PARSER_IMPL_H_
#define ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_PARSER_IMPL_H_

#include "ara/core/string.h"
#include "parsing/software_package_parser.h"
#include "parsing/software_cluster_manifest_parser.h"
#include "parsing/software_package_manifest_parser.h"
#include <memory>

namespace ara
{
namespace ucm
{
namespace libs
{
class Filesystem;
class Crypto;
}  // namespace libs

namespace pkgmgr
{

/// @copydoc SoftwarePackageParser
class SoftwarePackageParserImpl : public SoftwarePackageParser
{
public:
    /// @brief Creates an instance of the SoftwarePackageParser.
    ///
    /// @param cr Interface to the ucm libs crypto specific operations
    /// @param swclManifestParser Parser for software cluster manifest file
    /// @param swPackageManifestParser Parser for softwware package manifest file
    SoftwarePackageParserImpl(const libs::Crypto& cr,
        const ManifestParser<SoftwareClusterManifest>& swclManifestParser,
        const ManifestParser<SoftwarePackageManifest>& swPackageManifestParser) noexcept;

    /// <inheritdoc>
    ///
    /// @uptrace{SWS_UCM_00098, 90daab0a614ce45eee3e7414b0a6ec20f16c4e6d}
    ara::core::Result<SoftwarePackage> Parse(const ara::core::String& extractionDirectory) const noexcept override;

private:
    /// @brief Crypto library
    const libs::Crypto& cr_;
    /// @brief Interface for accessing the filesystem
    const libs::Filesystem& fs_;
    /// @brief Parser for the software cluster manifest file
    const ManifestParser<SoftwareClusterManifest>& swclManifestParser_;
    /// @brief Parser for the software package manifest file
    const ManifestParser<SoftwarePackageManifest>& swPackageManifestParser_;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_PARSER_IMPL_H_
