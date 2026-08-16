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

// std
#include <algorithm>
// ara
#include "ara/core/promise.h"  // Promise
// pkgmgr
#include "error_domain_ucm.h"
#include "package_manager_impl/package_manager_impl.h"
// current
#include "filesystem_swcl_manager.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

FileSystemSWCLManager::FileSystemSWCLManager(const core::StringView historyFile,
    const core::StringView installDirectory,
    const core::StringView temporaryDirectory,
    const core::StringView processesListFile,
    const libs::Filesystem& fs,
    const ManifestParser<SoftwareClusterManifest>& parser) noexcept
    : owner_{nullptr}
    , fs_{fs}
    , processesListFile_(processesListFile)
    , historyFile_{historyFile}
    , installDirectory_(installDirectory)
    , temporaryDirectory_(temporaryDirectory)
    , parser_{parser}
{ }

ara::core::Result<void> FileSystemSWCLManager::CommitAllActions() noexcept
{
    std::lock_guard<std::mutex> lock(owner_->mutexForActions_);
    ara::core::Result<void> finalResult;
    ara::core::String previousErrorMessage;
    for (auto const& action : owner_->actions_) {
        const ara::core::Result<void> intermediateResult = action->CommitChanges();
        if (intermediateResult.HasValue()) {
            continue;
        }

        if (!finalResult.HasValue()) {
            log_.LogWarn() << "CommitAllActions:" << previousErrorMessage
                           << "is discarded, because the new error happened.";
        }

        const ara::core::String currentErrorMessage = ara::core::String(intermediateResult.Error().Message());
        log_.LogWarn() << ara::core::String("CommitAllActions: in SWCL=") + action->manifest_.shortName_
                + " located in " + action->extractionPath_
                + ":" << currentErrorMessage;

        previousErrorMessage = currentErrorMessage;
        finalResult = intermediateResult;
    }
    return finalResult;
}

ara::core::Result<void> FileSystemSWCLManager::RevertAllActions() noexcept
{
    std::lock_guard<std::mutex> lock(owner_->mutexForActions_);
    ara::core::Result<void> finalResult;
    ara::core::String previousErrorMessage;
    for (auto const& action : owner_->actions_) {
        const ara::core::Result<void> intermediateResult = action->RevertChanges();
        if (intermediateResult.HasValue()) {
            continue;
        }

        if (!finalResult.HasValue()) {
            log_.LogWarn() << "RevertAllActions:" << previousErrorMessage
                           << "is discarded, because the new error happened.";
        }

        const ara::core::String currentErrorMessage = ara::core::String(intermediateResult.Error().Message());
        log_.LogWarn() << ara::core::String("RevertAllActions: in SWCL=") + action->manifest_.shortName_
                + " located in " + action->extractionPath_
                + ":" << currentErrorMessage;

        previousErrorMessage = currentErrorMessage;
        finalResult = intermediateResult;
    }
    return finalResult;
}

static ara::core::String ToString(::ara::ucm::SwClusterStateType state) noexcept
{
    switch (state) {
    case ara::ucm::SwClusterStateType::kPresent:
        return "Present";
        break;
    case ara::ucm::SwClusterStateType::kAdded:
        return "Added";
        break;
    case ara::ucm::SwClusterStateType::kUpdating:
        return "Updating";
        break;
    case ara::ucm::SwClusterStateType::kRemoved:
        return "Removed";
        break;
    default:
        return "UNKNOWN";
    }
}

ara::core::Result<ara::core::Vector<SoftwareCluster>> FileSystemSWCLManager::IndexActionsAndSWCLs() const noexcept
{
    const ara::core::Vector<String> manifestsPaths = fs_.GetFilesRecursive(installDirectory_);
    if (manifestsPaths.empty()) {
        log_.LogError() << "No SWCL manifests at:" << installDirectory_;
        return ara::core::Vector<SoftwareCluster>{};
    }

    ara::core::Vector<SoftwareCluster> swcls;
    for (const auto& manifestPath : manifestsPaths) {
        if (manifestPath.find("SWCL_MANIFEST") != ara::core::String::npos
            && manifestPath.find(".sig") == ara::core::String::npos) {
            const auto manifestParseResult = parser_.ParseFromFile(manifestPath, fs_);
            if (!manifestParseResult.HasValue()) {
                log_.LogError() << "Failed to parse SWCL manifest at:" << manifestPath
                                << ", Error:" << manifestParseResult.Error().Value();
                return ara::core::Result<ara::core::Vector<SoftwareCluster>>::FromError(manifestParseResult.Error());
            }
            swcls.emplace_back(manifestParseResult.Value(), manifestPath);
        }
    }

    for (auto& swcl : swcls) {
        const auto& swclName = swcl.swclManifest_.shortName_;
        const auto& swclVersion = swcl.swclManifest_.version_.ToString();

        // if swcl info can be found in swclChangeInfo_, it must be install/update/remove
        // or otherwise it's present by default.
        const auto& cachedSwclChangeInfo = std::find_if(swclChangeInfo_.cbegin(),
            swclChangeInfo_.cend(),
            [swclName, swclVersion](const SwClusterInfoType& swclInfo) {
                return swclInfo.name == swclName && swclInfo.version == swclVersion;
            });

        if (cachedSwclChangeInfo != swclChangeInfo_.end()) {
            swcl.swclState_ = (*cachedSwclChangeInfo).state;
        }
    }

    return swcls;
}

ara::core::Vector<SoftwareCluster> FileSystemSWCLManager::GetSwclsWhichWillExistAfterActivation() const noexcept
{
    const auto swClustersResult = IndexActionsAndSWCLs();
    if (!swClustersResult.HasValue()) {
        log_.LogError() << "index actions and swcls failed, error:" << swClustersResult.Error().Value();
        return {};
    }

    if ((*swClustersResult).empty()) {
        return {};
    }

    ara::core::Vector<SoftwareCluster> activeClusters;
    std::copy_if((*swClustersResult).begin(),
        (*swClustersResult).end(),
        std::back_inserter(activeClusters),
        [](SoftwareCluster const& swcl) {
            // anything but kRemove => means the cluster will be present in the system
            return swcl.swclState_ != SwClusterStateType::kRemoved;
        });

    return activeClusters;
}  // namespace pkgmgr

ara::core::Vector<SoftwareCluster> FileSystemSWCLManager::GetSwclsThatWillChangeAfterActivation() const noexcept
{
    const auto swClustersResult = IndexActionsAndSWCLs();
    if (!swClustersResult.HasValue()) {
        log_.LogError() << "index actions and swcls failed, error:" << swClustersResult.Error().Value();
        return {};
    }

    if ((*swClustersResult).empty()) {
        return {};
    }

    ara::core::Vector<SoftwareCluster> activeClusters;
    std::copy_if((*swClustersResult).begin(),
        (*swClustersResult).end(),
        std::back_inserter(activeClusters),
        [](SoftwareCluster const& swcl) {
            // anything but kPresent => means there is a change to a SWCL
            return (swcl.swclState_ != SwClusterStateType::kPresent);
        });

    return activeClusters;
}

// TODO: wrong filter, wrong ownership
ara::core::Vector<SoftwarePackageManifest> FileSystemSWCLManager::GetSWPKGManifestsForActivation() const noexcept
{
    ara::core::Vector<SoftwarePackageManifest> swPkgManifests;
    std::transform(
        owner_->actions_.begin(), owner_->actions_.end(), std::back_inserter(swPkgManifests), [](const auto& action) {
            return action->manifest_;
        });
    return swPkgManifests;
}

bool FileSystemSWCLManager::IsRebootNeeded() const noexcept
{
    const auto& swPkgManifests = GetSWPKGManifestsForActivation();
    return std::any_of(swPkgManifests.begin(), swPkgManifests.end(), [](const auto& swPkgManifest) {
        return swPkgManifest.activationAction_ == "reboot";
    });
}

ara::core::Future<GetSwClusterChangeInfoOutput> FileSystemSWCLManager::GetSwClusterChangeInfo() const noexcept
{
    ara::core::Promise<GetSwClusterChangeInfoOutput> promise;
    promise.set_value({swclChangeInfo_});
    return promise.get_future();
}

void FileSystemSWCLManager::AddSWCLChangeInfo(SoftwarePackage const& softwarePackage) noexcept
{
    SwClusterInfoType swclInfo;
    swclInfo.name = softwarePackage.softwareCluster_.swclManifest_.shortName_;
    swclInfo.version = softwarePackage.softwareCluster_.swclManifest_.version_.ToString();

    // Once SWCL state is completely implemented, swclState_ should be used instead.
    switch (softwarePackage.swpManifest_.actionType_) {
    case ActionType::kUpdate:
        swclInfo.state = SwClusterStateType::kUpdating;
        break;
    case ActionType::kInstall:
        swclInfo.state = SwClusterStateType::kAdded;
        break;
    case ActionType::kRemove:
        swclInfo.state = SwClusterStateType::kRemoved;
        break;
    default:
        // Added to fix the compilation warning
        break;
    }

    swclChangeInfo_.emplace_back(std::move(swclInfo));
}

void FileSystemSWCLManager::ResetSWCLChangeInfo() noexcept
{
    swclChangeInfo_.clear();
}

core::String FileSystemSWCLManager::GetInstallDirectory() const noexcept
{
    return installDirectory_;
}

ara::core::Result<bool> FileSystemSWCLManager::IsSWCLOldVersion(const SoftwareCluster& softwareCluster) const noexcept
{
    const auto& newName = softwareCluster.swclManifest_.shortName_;
    const auto& newVersion = softwareCluster.swclManifest_.version_;

    // Check all previously installed versions
    UcmDatabase uDTB(historyFile_, fs_);
    const ara::core::Result<HistoryVectorType> fullHistory = uDTB.RetrieveUcmFullHistory();

    if (fullHistory.HasValue()) {
        bool isNewerVersionOfThisSwcl
            = std::any_of((*fullHistory).begin(), (*fullHistory).end(), [newName, newVersion](const auto& history) {
                  return newName == history.name && newVersion < libs::Version(history.version);
              });
        if (isNewerVersionOfThisSwcl) {
            return true;
        }
    }

    // Check currently installed version
    const auto swClustersResult = IndexActionsAndSWCLs();
    if (!swClustersResult.HasValue()) {
        log_.LogError() << "index actions and swcls failed, error:" << swClustersResult.Error().Value();
        return ara::core::Result<bool>::FromError(swClustersResult.Error());
    }

    if ((*swClustersResult).empty()) {
        log_.LogWarn() << "No software clusters are present";
        return false;
    }

    const auto isSWCLOldVersion = std::any_of(
        (*swClustersResult).begin(), (*swClustersResult).end(), [this, newName, newVersion](const auto& swCluster) {
            return (newName == swCluster.swclManifest_.shortName_ && newVersion < swCluster.swclManifest_.version_);
        });

    log_.LogDebug() << "isSWCLOldVersion" << isSWCLOldVersion;
    return isSWCLOldVersion;
}

HistoryVectorType FileSystemSWCLManager::GetReversibleActionsInfo() const noexcept
{
    HistoryVectorType actionsInfo;
    /// collect all action related information of the current update sequence
    std::transform(
        owner_->actions_.begin(), owner_->actions_.end(), std::back_inserter(actionsInfo), [](const auto& action) {
            return action->snapshot_;
        });
    return actionsInfo;
}

ara::core::Future<PackageManagement::GetSwClusterManifestInfoOutput> FileSystemSWCLManager::GetSwClusterManifestInfo(
    const SwNameType& swName) const noexcept
{
    ara::core::Promise<PackageManagement::GetSwClusterManifestInfoOutput> promise;
    (void)swName;
    return promise.get_future();
}

ara::core::Vector<core::String> FileSystemSWCLManager::GetMissingDependencies() const noexcept
{
    ara::core::Vector<core::String> result;
    ara::core::Vector<core::String> namesOfAllSWCLs;
    // Get all available SWCLs which will exist after activation
    const auto swClustersAfterActivation = GetSwclsWhichWillExistAfterActivation();
    std::transform(swClustersAfterActivation.begin(),
        swClustersAfterActivation.end(),
        std::back_inserter(namesOfAllSWCLs),
        [](const auto& swCluster) { return swCluster.swclManifest_.shortName_; });

    // Build the list of dependencies from the manifest data
    for (auto const& swcl : swClustersAfterActivation) {
        for (auto const& dependency : swcl.swclManifest_.requiredSoftwareClusters_) {
            // Check if dependent SWCL is in SWCLs which would exist after activation
            if (std::find(namesOfAllSWCLs.begin(), namesOfAllSWCLs.end(), dependency) == namesOfAllSWCLs.end()) {
                // prevent duplicates in the result
                if (find(result.begin(), result.end(), dependency) == result.end()) {
                    result.emplace_back(dependency);  // add the SWCL which is required yet not available
                }
            }
        }
    }
    return result;
}

ara::core::Future<Skeleton::GetSwClusterInfoOutput> FileSystemSWCLManager::GetSwClusterInfo() const noexcept
{
    const auto swClustersResult = IndexActionsAndSWCLs();
    if (!swClustersResult.HasValue()) {
        log_.LogError() << "index actions and swcls failed, error:" << swClustersResult.Error().Value();
        return {};
    }

    if ((*swClustersResult).empty()) {
        return {};
    }

    SwClusterInfoVectorType allSwclsInfo;
    ara::core::String s;
    std::transform((*swClustersResult).begin(),
        (*swClustersResult).end(),
        std::back_inserter(allSwclsInfo),
        [&](SoftwareCluster const& swcl) {
            SwClusterInfoType swclInfo;
            swclInfo.name = swcl.swclManifest_.shortName_;
            swclInfo.version = swcl.swclManifest_.version_.ToString();
            swclInfo.state = swcl.swclState_;
            s += swclInfo.name + "/" + swclInfo.version + ":";
            s += ToString(swclInfo.state);
            s += " ";
            return swclInfo;
        });

    log_.LogDebug() << "RETURN TO CLIENT:" << __func__ << s;
    ara::core::Promise<GetSwClusterInfoOutput> promise;
    promise.set_value({allSwclsInfo});

    return promise.get_future();
}

ara::core::Future<GetHistoryOutput> FileSystemSWCLManager::GetHistory(const std::uint64_t& timestampGE,
    const std::uint64_t& timestampLT) const noexcept
{
    GetHistoryOutput historyOutput;
    UcmDatabase uDTB(historyFile_, fs_);
    /// access the UCM database file and get the entire UCM history out of it
    const ara::core::Result<HistoryVectorType> fullHistory = uDTB.RetrieveUcmFullHistory();

    if (fullHistory.HasValue()) {
        /// keep only the actions (and related info) that have been performed by UCM between timestampGE and
        /// timestampLT
        std::copy_if((*fullHistory).begin(),
            (*fullHistory).end(),
            std::back_inserter(historyOutput.history),
            [timestampGE, timestampLT](
                const auto& item) { return item.time >= timestampGE && item.time < timestampLT; });
    }
    ara::core::Promise<GetHistoryOutput> promise;
    promise.set_value(historyOutput);
    return promise.get_future();
}

bool FileSystemSWCLManager::IsSWCLPresent(core::StringView swclName) const noexcept
{
    const auto swClustersResult = IndexActionsAndSWCLs();
    if (!swClustersResult.HasValue()) {
        log_.LogError() << "index actions and swcls failed, error:" << swClustersResult.Error().Value();
        return {};
    }

    if ((*swClustersResult).empty()) {
        return {};
    }

    // Check SWCL is installed or not
    return std::find_if((*swClustersResult).begin(),
               (*swClustersResult).end(),
               [swclName](const SoftwareCluster& swInfo) { return (swInfo.swclManifest_.shortName_ == swclName); })
        != (*swClustersResult).end();
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
