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

#ifndef ARA_UCM_PKGMGR_STORAGE_FILESYSTEMSWCLMANAGER_H_
#define ARA_UCM_PKGMGR_STORAGE_FILESYSTEMSWCLMANAGER_H_

// ara
#include "ara/core/future.h"  // Future
#include "ara/core/vector.h"  // Vector
#include "ara/log/logger.h"  // ara::log::...
// generated
#include "ara/ucm/impl_type_historyvectortype.h"  // HistoryVectorType
#include "ara/ucm/packagemanagement_skeleton.h"  // skeleton::PackageManagementSkeleton
// pkgmgr
#include "storage/ucm_database.h"
#include "parsing/manifest_parser.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

using Skeleton = ara::ucm::skeleton::PackageManagementSkeleton;
using GetSwClusterChangeInfoOutput = Skeleton::GetSwClusterChangeInfoOutput;
using GetSwClusterInfoOutput = Skeleton::GetSwClusterInfoOutput;
using GetHistoryOutput = Skeleton::GetHistoryOutput;

class PackageManagerImpl;

/// @brief software cluster manager working with the filesystem directly
/// @brief Manager of software packages in the system
///
/// @uptrace{SWS_UCM_00122, c20c83f2721fad1fe6db460b54819b2d3ff4e498}
struct FileSystemSWCLManager
{
    FileSystemSWCLManager(const core::StringView historyFile,
        const core::StringView installDirectory,
        const core::StringView temporaryDirectory,
        const core::StringView processesListFile,
        const libs::Filesystem& fs,
        const ManifestParser<SoftwareClusterManifest>& parser) noexcept;

    virtual ~FileSystemSWCLManager() = default;

    /// @brief Parse system software packages' data and cache it
    virtual ara::core::Result<ara::core::Vector<SoftwareCluster>> IndexActionsAndSWCLs() const noexcept;

    /// @brief Return all processes that exist in SWCLs in state kPresent, kAdded and kUpdating.
    ///
    /// @returns vector of swcl
    virtual ara::core::Vector<SoftwareCluster> GetSwclsWhichWillExistAfterActivation() const noexcept;

    /// @brief Return all processes that exist in SWCLs in state kRemoved, kAdded and kUpdating.
    ///
    /// @returns vector of swcl
    virtual ara::core::Vector<SoftwareCluster> GetSwclsThatWillChangeAfterActivation() const noexcept;

    /// @brief Return all swpkg manifest which are added for activation
    ///
    /// @returns vector of swpkg manifest
    virtual ara::core::Vector<SoftwarePackageManifest> GetSWPKGManifestsForActivation() const noexcept;

    /// @brief Check if any SWP needs a reboot for activation
    ///
    /// @returns true if the reboot is needed, false otherwise
    virtual bool IsRebootNeeded() const noexcept;

    virtual ara::core::Result<void> CommitAllActions() noexcept;

    ara::core::Future<GetSwClusterChangeInfoOutput> GetSwClusterChangeInfo() const noexcept;

    virtual ara::core::Result<void> RevertAllActions() noexcept;

    /// @brief Adds new software cluster change info
    ///
    /// @returns nothing
    virtual void AddSWCLChangeInfo(SoftwarePackage const& softwarePackage) noexcept;

    /// @brief Resets the software clusters change info. vector
    ///
    /// @returns nothing
    virtual void ResetSWCLChangeInfo() noexcept;

    /// @brief Checks if the version of a software cluster is older than the existing one.
    ///
    /// @param softwareCluster The software cluster to be checked.
    ///
    /// @returns True if the version of the software cluster is downgraded, false otherwise.
    ///
    /// @uptrace{SWS_UCM_00103, 973496ab86ae72c751c5168d45a8789016c0369b}
    /// @uptrace{SWS_UCM_00190, bbf375cf22b0c88ab53d5dd16a46dce0016d9b85}
    virtual ara::core::Result<bool> IsSWCLOldVersion(const SoftwareCluster& softwareCluster) const noexcept;

    /// @brief getter returning action related information of this update sequence
    ///
    /// @return action related information, not the actual actions' ownership
    HistoryVectorType GetReversibleActionsInfo() const noexcept;

    ara::core::Future<PackageManagement::GetSwClusterManifestInfoOutput> GetSwClusterManifestInfo(
        const SwNameType& swName) const noexcept;

    virtual ara::core::Vector<core::String> GetMissingDependencies() const noexcept;

    ara::core::Future<Skeleton::GetSwClusterInfoOutput> GetSwClusterInfo() const noexcept;

    ara::core::Future<GetHistoryOutput> GetHistory(const std::uint64_t& timestampGE,
        const std::uint64_t& timestampLT) const noexcept;

    bool IsSWCLPresent(core::StringView swclName) const noexcept;

    core::String GetInstallDirectory() const noexcept;

    mutable PackageManagerImpl* owner_;  // used only to access actions

    const libs::Filesystem& fs_;

    // This manager controls the SWCLs and its processes and changes the processes list
    const ara::core::String processesListFile_;

    /// @brief Storage for software clusters change info
    SwClusterInfoVectorType swclChangeInfo_;

    /// @brief The file where applications stores the history
    const core::String historyFile_;

    /// @brief The directory where SWCLs are installed
    core::String installDirectory_;

    /// @brief The directory where transferred and unpacked packages are stored
    const core::String temporaryDirectory_;

    const ManifestParser<SoftwareClusterManifest>& parser_;

    /// @brief Logger for logging errors
    const ara::log::Logger& log_{
        ara::log::CreateLogger("FSSM", "Filesystem SWCL Manager", ara::log::LogLevel::kVerbose)};
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_STORAGE_FILESYSTEMSWCLMANAGER_H_
