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

#ifndef ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_MANIFEST_H_
#define ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_MANIFEST_H_

#include "ara/core/string.h"
#include "ara/core/map.h"
#include "ara/ucm/impl_type_actiontype.h"
#include "parsing/version.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

/// @brief Manifest of a software package
///
/// @uptrace{SWS_UCM_00029, ecf5c0e2ee535cac0c729d9e94a8fe61f030d132}
/// @uptrace{SWS_UCM_00245, cd7c34cab718297c1d44f03bf3651102872660bd}
struct SoftwarePackageManifest
{
    SoftwarePackageManifest(const ActionType& actionType,
        const ara::core::String& activationAction,
        const ara::core::String& category,
        const ara::core::String& compressedSoftwarePackageSize,
        const ara::core::String& diagnosticAddress,
        const ara::core::String& isDeltaPackage,
        const libs::Version& minUCMSupportedVersion,
        const ara::core::String& packagerID,
        const ara::core::String& shortName,
        const ara::core::String& typeApproval,
        const ara::core::String& ucmIdentifier,
        const ara::core::String& uncompressedSoftwarePackageSize,
        const ara::core::String& uuid,
        const ara::core::Map<ara::core::String, ara::core::String>& files,
        const ara::core::String& packagerSignature) noexcept
        : actionType_(actionType)
        , activationAction_(activationAction)
        , category_(category)
        , compressedSoftwarePackageSize_(compressedSoftwarePackageSize)
        , diagnosticAddress_(diagnosticAddress)
        , isDeltaPackage_(isDeltaPackage)
        , minUCMSupportedVersion_(minUCMSupportedVersion)
        , packagerID_(packagerID)
        , shortName_(shortName)
        , typeApproval_(typeApproval)
        , ucmIdentifier_(ucmIdentifier)
        , uncompressedSoftwarePackageSize_(uncompressedSoftwarePackageSize)
        , uuid_(uuid)
        , files_(files)
        , packagerSignature_(packagerSignature)
    { }

    const ActionType actionType_;
    const ara::core::String activationAction_;
    const ara::core::String category_;
    const ara::core::String compressedSoftwarePackageSize_;
    const ara::core::String diagnosticAddress_;
    const ara::core::String isDeltaPackage_;
    const libs::Version minUCMSupportedVersion_;
    const ara::core::String packagerID_;
    const ara::core::String shortName_;
    const ara::core::String typeApproval_;
    const ara::core::String ucmIdentifier_;
    const ara::core::String uncompressedSoftwarePackageSize_;
    const ara::core::String uuid_;
    const ara::core::Map<ara::core::String, ara::core::String> files_;
    const ara::core::String packagerSignature_;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PARSING_SOFTWARE_PACKAGE_MANIFEST_H_
