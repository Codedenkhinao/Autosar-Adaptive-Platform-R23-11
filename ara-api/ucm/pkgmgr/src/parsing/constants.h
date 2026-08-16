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

#ifndef ARA_UCM_PKGMGR_PARSING_CONSTANTS_H_
#define ARA_UCM_PKGMGR_PARSING_CONSTANTS_H_

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
namespace json
{
constexpr static const char* const kCanBeRemoved = "canBeRemoved";
constexpr static const char* const kCannotBeRemoved = "cannotBeRemoved";

constexpr static const char* const kActivationActionTag = "activationAction";
constexpr static const char* const kCategoryTag = "category";
constexpr static const char* const kChangesTag = "changes";
constexpr static const char* const kClaimedFunctionGroupTag = "claimedFunctionGroup";
constexpr static const char* const kCompressedSoftwarePackageSizeTag = "compressedSoftwarePackageSize";
constexpr static const char* const kDependsTag = "depends";
constexpr static const char* const kDiagnosticAddressTag = "diagnosticAddress";
constexpr static const char* const kFilesTag = "files";
constexpr static const char* const kInstallationBehaviorTag = "installationBehavior";
constexpr static const char* const kIsDeltaPackageTag = "isDeltaPackage";
constexpr static const char* const kLicenseTag = "license";
constexpr static const char* const kMinUCMSupportedVersionTag = "minUCMSupportedVersion";
constexpr static const char* const kPackagerIDTag = "packagerID";
constexpr static const char* const kPackagerSignatureTag = "packagerSignature";
constexpr static const char* const kPlatformCoreTag = "PLATFORM_CORE";
constexpr static const char* const kPreviousVersionTag = "previousVersion";
constexpr static const char* const kShortNameTag = "shortName";
constexpr static const char* const kTypeApprovalTag = "typeApproval";
constexpr static const char* const kUcmIdentifierTag = "ucmIdentifier";
constexpr static const char* const kUncompressedSoftwarePackageSizeTag = "uncompressedSoftwarePackageSize";
constexpr static const char* const kUuidTag = "uuid";
constexpr static const char* const kUriTag = "uri";
constexpr static const char* const kVendorIDTag = "vendorID";
constexpr static const char* const kVendorSignatureTag = "vendorSignature";
constexpr static const char* const kVersionTag = "version";

}  // namespace json
}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PARSING_CONSTANTS_H_
