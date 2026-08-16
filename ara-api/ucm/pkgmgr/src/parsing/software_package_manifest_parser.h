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

#ifndef ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_MANIFEST_PARSER_H_
#define ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_MANIFEST_PARSER_H_

#include "ara/core/string.h"
#include "ara/core/map.h"
#include "boost/property_tree/ptree.hpp"
#include "parsing/software_package_manifest.h"
#include "parsing/manifest_parser.h"
#include "ara/ucm/impl_type_actiontype.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
using String = ara::core::String;
/// @brief Parser for a software package manifest
class SoftwarePackageManifestParser : public ManifestParser<SoftwarePackageManifest>
{
public:
    virtual ~SoftwarePackageManifestParser() = default;
    /// <inheritdoc>
    ara::core::Result<SoftwarePackageManifest> Parse(
        const boost::property_tree::ptree& manifest) const noexcept override;

private:
    /// @brief Helper method to parse the actionType attribute
    ///
    /// @param manifest The software package manifest loaded as a ptree
    ///
    /// @throw ptree_error if any errors occured during accessing the ptree
    /// @returns kInvalidPackageManifest error if the actionType parameter has an invalid value
    /// @returns The parsed ActionType attribute
    ara::core::Result<ActionType> ParseActionType(const boost::property_tree::ptree& manifest) const noexcept;

    /// @brief a recursive helper method to parse the files attribute
    ///
    /// @param manifest The software package manifest loaded as a ptree
    ///        key for getting value from ptree
    ///
    /// @throw ptree_error if any errors occured during accessing the ptree
    void ParseFileList(const boost::property_tree::ptree& pt,
        const String& key,
        ara::core::Map<String, String>& files) const noexcept;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_MANIFEST_PARSER_H_
