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

#ifndef ARA_UCM_PKGMGR_PARSING_SOFTWARE_CLUSTER_MANIFEST_H_
#define ARA_UCM_PKGMGR_PARSING_SOFTWARE_CLUSTER_MANIFEST_H_

#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/core/map.h"
#include "parsing/version.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
using String = ara::core::String;
/// @brief Data structure representing the manifest of a software cluster.
///
/// @uptrace{SWS_UCM_00112, 1bdf5fd1004174d2578b51cdd622f541992a4ecf}
struct SoftwareClusterManifest
{
    /// @brief Creates a new software cluster manifest.
    ///
    /// @param name The name of this software cluster
    /// @param version The version of this software cluster
    /// @param checksum The checksum of this software cluster
    /// @param uncompressedSize The size of this software cluster in bytes (uncompressed)
    /// @param referencedApplications The applications part of this software cluster
    /// @param requiredSoftwareClusters The names of required software clusters
    /// @param claimedFunctionGroup The names of claimed function group
    SoftwareClusterManifest(const String& category,
        const String& changes,
        const String& license,
        const libs::Version& previousVersion,
        const String& shortName,
        const String& uuid,
        const String& uri,
        const String& vendorID,
        const libs::Version& version,
        const String& typeApproval,
        const ara::core::Vector<String>& requiredSoftwareClusters,
        const ara::core::Vector<String>& claimedFunctionGroup,
        const ara::core::Map<ara::core::String, ara::core::String>& files,
        const String& vendorSignature) noexcept
        : category_(category)
        , changes_(changes)
        , license_(license)
        , previousVersion_(previousVersion)
        , shortName_(shortName)
        , uuid_(uuid)
        , uri_(uri)
        , vendorID_(vendorID)
        , version_(version)
        , typeApproval_(typeApproval)
        , requiredSoftwareClusters_(requiredSoftwareClusters)
        , claimedFunctionGroup_(claimedFunctionGroup)
        , files_(files)
        , vendorSignature_(vendorSignature)
    { }

    String category_;
    String changes_;
    String license_;
    libs::Version previousVersion_;
    String shortName_;
    String uuid_;
    String uri_;
    String vendorID_;
    libs::Version version_;
    String typeApproval_;

    /// @brief The names of software clusters that this cluster depends on.
    const ara::core::Vector<String> requiredSoftwareClusters_;
    const ara::core::Vector<String> claimedFunctionGroup_;

    const ara::core::Map<ara::core::String, ara::core::String> files_;
    String vendorSignature_;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PARSING_SOFTWARE_CLUSTER_MANIFEST_H_
