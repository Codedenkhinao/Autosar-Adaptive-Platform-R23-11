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

#ifndef ARA_UCM_VPKGMGR_CONSTANTS_H_
#define ARA_UCM_VPKGMGR_CONSTANTS_H_

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

namespace arxml
{
constexpr static const char* const kActivationSwitchTag = "ACTIVATION-SWITCH";
constexpr static const char* const kApprovalRequiredTag = "APPROVAL-REQUIRED";
constexpr static const char* const kCompressedSoftwarePackageSizeTag = "COMPRESSED-SOFTWARE-PACKAGE-SIZE";
constexpr static const char* const kIdentifierTag = "IDENTIFIER";
constexpr static const char* const kLicenseRefsTag = "LICENSE-REFS";
constexpr static const char* const kLicenseRefTag = "LICENSE-REF";
constexpr static const char* const kNoSafetyConditionsTag = "NONE";
constexpr static const char* const kNotificationStateTag = "NOTIFICATION-STATE";
constexpr static const char* const kProcessRefTag = "PROCESS-REF";
constexpr static const char* const kReleseNotesRefTag = "RELEASE-NOTES-REF";
constexpr static const char* const kSafetyConditionsTag = "SAFETY-CONDITIONS";
constexpr static const char* const kShortNameTag = "SHORT-NAME";
constexpr static const char* const kSoftwareClusterTag = "SOFTWARE-CLUSTER";
constexpr static const char* const kSoftwarePackageStepsTag = "SOFTWARE-PACKAGE-STEPS";
constexpr static const char* const kSoftwarePackageStepTag = "SOFTWARE-PACKAGE-STEP";
constexpr static const char* const kSoftwarePackageStoringTag = "SOFTWARE-PACKAGE-STORING";
constexpr static const char* const kSoftwarePackageTag = "SOFTWARE-PACKAGE";
constexpr static const char* const kTransferRefsTag = "TRANSFER-REFS";
constexpr static const char* const kTransferRefTag = "TRANSFER-REF";
constexpr static const char* const kTransfersTag = "TRANSFERS";
constexpr static const char* const kTypeApprovalTag = "TYPE-APPROVAL";
constexpr static const char* const kUcmDescriptionTag = "UCM-DESCRIPTION";
constexpr static const char* const kUcmProcessingsTag = "UCM-PROCESSINGS";
constexpr static const char* const kUcmStepsTag = "UCM-STEP";
constexpr static const char* const kUcmRefTag = "UCM-REF";
constexpr static const char* const kVehicleDriverNotificationTag = "VEHICLE-DRIVER-NOTIFICATION";
constexpr static const char* const kVehicleRolloutStepTag = "VEHICLE-ROLLOUT-STEP";
constexpr static const char* const kVersionTag = "VERSION";
constexpr static const char* const kSoftwareClusterRefTag = "SOFTWARE-CLUSTER-REF";
constexpr static const char* const kDependsTag = "DEPENDS-ON";
constexpr static const char* const kConflictsTag = "CONFLICTS-TO";
constexpr static const char* const kCompareTypeTag = "COMPARE-TYPE";
constexpr static const char* const kOperatorTag = "OPERATOR";
constexpr static const char* const kPartsTag = "PARTS";
constexpr static const char* const kDependentSoftwareCluster = "SOFTWARE-ACTIVATION-DEPENDENCY-REF";
constexpr static const char* const kSoftwareClusterDependencyFormulaTag = "SOFTWARE-CLUSTER-DEPENDENCY-FORMULA";
constexpr static const char* const kSoftwareClusterDependencyCompareConditionTag
    = "SOFTWARE-CLUSTER-DEPENDENCY-COMPARE-CONDITION";
}  // namespace arxml

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif
