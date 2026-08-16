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

#ifndef ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_PARSER_H_
#define ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_PARSER_H_

#include "ara/core/string.h"
#include <memory>
#include "parsing/software_package.h"
#include "ara/core/result.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

/// @brief Parser for a software package.
///
/// This class encodes how a software package is represented on the filesystem
/// which is implementation specific (not specified).
///
/// @uptrace{SWS_UCM_00001, 9da6dc21e02d92b81d6f3b264ab6b54301c0811b}
class SoftwarePackageParser
{
public:
    virtual ~SoftwarePackageParser() = default;

    /// @brief Parse the extracted software package
    ///
    /// @param extractionDirectory Full file path to the extraction directory
    ///
    /// @returns The parsed SoftwarePackage
    /// @returns kInvalidPackageManifest error if the actionType parameter has an invalid value
    ///
    /// @uptrace{SWS_UCM_00029, ecf5c0e2ee535cac0c729d9e94a8fe61f030d132}
    virtual ara::core::Result<SoftwarePackage> Parse(const ara::core::String& extractionDirectory) const noexcept = 0;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_PARSER_H_
