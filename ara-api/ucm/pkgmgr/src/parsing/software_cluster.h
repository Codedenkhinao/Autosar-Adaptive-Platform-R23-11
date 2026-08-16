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

#ifndef ARA_UCM_PKGMGR_PARSING_SOFTWARE_CLUSTER_H_
#define ARA_UCM_PKGMGR_PARSING_SOFTWARE_CLUSTER_H_

#include "ara/core/string.h"
#include "ara/core/vector.h"

#include "parsing/version.h"
#include "parsing/parsing_types.h"
#include "parsing/software_cluster_manifest.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
/// @brief This class represents an adaptive platform Software Cluster
struct SoftwareCluster
{
    /// @brief Initializes a new Software Cluster.
    ///
    /// @param swclManifest The Manifest of this SoftwareCluster
    /// @param manifestPath The absolte path to the manifest file
    SoftwareCluster(const SoftwareClusterManifest& swclManifest, const ara::core::StringView& manifestPath) noexcept
        : swclState_(SwClusterStateType::kPresent)
        , swclManifest_(swclManifest)
        , swclManifestPath_(manifestPath)
    { }

    /// @brief List of dependencies for this Software Cluster.
    ///
    /// This list is filled when parsing the manifest file
    ara::core::Vector<SoftwareCluster> dependencies_;

    /// @brief The state of Software Cluster
    SwClusterStateType swclState_;

    /// @brief parsed Software Cluster manifest of this Software Cluster
    const SoftwareClusterManifest swclManifest_;

    /// @brief Absolute path to this Software Cluster's manifest file
    const ara::core::String swclManifestPath_;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PARSING_SOFTWARE_CLUSTER_H_
