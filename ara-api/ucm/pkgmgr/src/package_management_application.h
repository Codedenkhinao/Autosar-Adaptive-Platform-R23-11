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

#ifndef ARA_UCM_PKGMGR_PACKAGE_MANAGEMENT_APPLICATION_H_
#define ARA_UCM_PKGMGR_PACKAGE_MANAGEMENT_APPLICATION_H_

#include <memory>

#include "adaptive_application.h"
#include "ara/core/string.h"
#include "ara/log/logger.h"
#include "ara/ucm/packagemanagement_skeleton.h"
#include "crypto/crypto.h"
#include "extraction/filesystem.h"
#include "parsing/software_cluster_manifest_parser.h"
#include "parsing/software_package_manifest_parser.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class FsmManager;
class PackageManagerImpl;

/// @brief This class represents
/// Package Management Application
// class PackageManagementApplication final : public AdaptiveApplication
class PackageManagementApplication : public AdaptiveApplication
{
public:
    PackageManagementApplication() noexcept;

    PackageManagementApplication(const PackageManagementApplication&) = delete;
    PackageManagementApplication& operator=(const PackageManagementApplication&) = delete;

    PackageManagementApplication(PackageManagementApplication&&) = delete;
    PackageManagementApplication& operator=(PackageManagementApplication&&) = delete;

    ~PackageManagementApplication() = default;

    /// @brief Parses the given Manifest file and returns the value of the ucm ID
    ara::core::Result<ara::core::String> GetUcmId(const ara::core::String& ManifestPath) const noexcept;

protected:
    /// @uptrace{SWS_UCM_00080, 991ce631c160135b0b6a340af2953b565a2706de}
    bool OnInitialize() noexcept override;
    /// @uptrace{SWS_UCM_00274}
    void Run() const noexcept override;
    void OnTerminate() const noexcept override;

private:
    /// @brief The location of the Machine Manifest including UCM instance info
    /// File to parse
    const ara::core::String machineManifestPath_ = "/sysroot/etc/system/machine_manifest.json";

    /// @brief Softare Cluster Manifest Parser for SoftwarePackageParserImpl
    const SoftwareClusterManifestParser scmp_;
    /// @brief Software Package Manifest Parser for SoftwarePackageParserImpl
    const SoftwarePackageManifestParser spmp_;

    /// @brief Pointer to Package Management service skeleton
    std::unique_ptr<ara::ucm::skeleton::PackageManagementSkeleton> service_;
    const libs::Filesystem fs_;
    ara::log::Logger& log_;
    const libs::Crypto cr_;
    /// @brief A reference to logger, which is used to log app lifetime info
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PACKAGE_MANAGEMENT_APPLICATION_H_
