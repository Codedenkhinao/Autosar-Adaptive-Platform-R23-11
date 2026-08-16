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

#ifndef ARA_UCM_PKGMGR_STORAGE_BASE_ACTION_H_
#define ARA_UCM_PKGMGR_STORAGE_BASE_ACTION_H_

#include <algorithm>
#include <chrono>
#include <iterator>
#include <utility>

#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/ucm/impl_type_historytype.h"
#include "ara/ucm/impl_type_resulttype.h"
#include "ara/ucm/impl_type_transferidtype.h"
#include "error_domain_ucm.h"

#include "extraction/filesystem.h"
#include "parsing/software_package.h"
#include "json_helper.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class SoftwareCluster;

/// @brief Base class for all swcl actions.
///
/// An action may perform either installation, update or uninstall of a software package.
/// Subclasses of ReversibleAction implement actions
/// by moving files on a filesystem within a single partition.
/// Regardless of the result of the execution the action can be undone
///
/// @uptrace{SWS_UCM_00001, 9da6dc21e02d92b81d6f3b264ab6b54301c0811b}
/// @uptrace{SWS_UCM_00024, 3e3e68affee1f49ba5bf5aea475c42221d27d3e1}
class ReversibleAction
{
public:
    ReversibleAction() = delete;

    ReversibleAction(const ReversibleAction&) = delete;
    ReversibleAction& operator=(const ReversibleAction&) = delete;

    ReversibleAction(ReversibleAction&&) = delete;
    ReversibleAction& operator=(ReversibleAction&&) = delete;

    /// @brief Common constructor for all swcl-based actions.
    ///
    /// @param destinationPath The location, where the package is supposed to be located
    /// @param log caller's log
    ReversibleAction(const libs::Filesystem& fs,
        ara::core::StringView destinationPath,
        ara::core::StringView extractionPath,
        const SoftwarePackageManifest& manifest,
        const HistoryType& snapshot,
        ara::core::StringView actionPurposeForLog,
        TransferIdType const& id,
        ara::core::String const& pathToListOfAllProcesses,
        ara::log::Logger& log,
        std::unique_ptr<JsonHelper> jsonHelper) noexcept
        : finalDestinationPath_(destinationPath)
        , extractionPath_{extractionPath}
        , swclParentDir_{finalDestinationPath_.substr(0, finalDestinationPath_.find_last_of("/"))}
        , manifest_{manifest}
        , snapshot_{snapshot}
        , id_{id}
        , actionPurposeForLog_(actionPurposeForLog)
        , allowCommitOrRevert_{false}
        , fs_{fs}
        , pathToListOfAllProcesses_{pathToListOfAllProcesses}
        , log_(log)
        , jsonHelper_{std::move(jsonHelper)}
        , jsonToReadFrom_{pathToListOfAllProcesses_}
        , jsonToWriteTo_{}
    {
        jsonToWriteTo_ =  // new file:
            fs_.GetFilePrefix(pathToListOfAllProcesses_) + "/" +  // old path
            fs_.ExtractFileName(pathToListOfAllProcesses_);  // new filename

        if (fs_.DoesFileExist(jsonToWriteTo_)) {
            jsonToReadFrom_ = jsonToWriteTo_;
        }
    }

    virtual ~ReversibleAction() = default;

    /// @brief Execute the action defined by the provided package.
    ///
    /// @returns no value if execution was successful, else see UcmErrc
    virtual ara::core::Result<void> Execute(const ara::core::Vector<SoftwareCluster>& swcls) noexcept = 0;

    /// @brief Revert modifications and cleanup temporary or obsolete artifacts created by the action.
    ///
    /// @returns no value if cleanup was successful, else see UcmErrc
    virtual ara::core::Result<void> RevertChanges() noexcept = 0;

    /// @brief Commit modifications and cleanup temporary or obsolete artifacts created by the action.
    ///
    /// @returns no value if cleanup was successful, else see UcmErrc
    virtual ara::core::Result<void> CommitChanges() noexcept = 0;

    const ara::core::String finalDestinationPath_;
    const ara::core::String extractionPath_;
    const ara::core::String swclParentDir_;
    const SoftwarePackageManifest manifest_;
    HistoryType snapshot_;
    const TransferIdType id_;
    const ara::core::String actionPurposeForLog_;

    /// @brief allows to forbid the call to RevertChanges() and CommitChanges() if
    /// Execute(ara::core::Vector<SoftwareCluster> swcls) has not been successfully called on that instance
    bool allowCommitOrRevert_;

protected:
    const libs::Filesystem& fs_;

    // absolute path to PROCESSES.json
    const ara::core::String pathToListOfAllProcesses_;

    /// @brief Logger for logging errors
    ara::log::Logger& log_;

    mutable ara::core::String currentFunction_;

    ara::core::Result<void> CreateAndCheckSwclDirectory() noexcept
    {
        currentFunction_ = __func__;
        const String pathToSwclWithoutVersion
            = finalDestinationPath_.substr(0, finalDestinationPath_.find_last_of("/"));

        if (!fs_.CreateDirectory(pathToSwclWithoutVersion)) {
            if (!fs_.DoesDirectoryExist(pathToSwclWithoutVersion)) {
                log_.LogError() << actionPurposeForLog_ << currentFunction_ << "failed to create"
                                << pathToSwclWithoutVersion;
                snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kProcessedSoftwarePackageInconsistent);
                return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
            }
        }

        log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "created" << pathToSwclWithoutVersion;
        return {};
    }

    ara::core::Result<void> PutSwpToSwclDirectory() noexcept
    {
        currentFunction_ = __func__;
        const auto result = CreateAndCheckSwclDirectory();
        if (!result.HasValue()) {
            return result;
        }

        if (!fs_.CopyDirectory(extractionPath_, finalDestinationPath_).HasValue()) {
            log_.LogError() << actionPurposeForLog_ << currentFunction_ << "failed to copy" << extractionPath_ << "to"
                            << finalDestinationPath_;
            snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kProcessedSoftwarePackageInconsistent);
            return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
        }
        log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "copied" << extractionPath_ << "to"
                        << finalDestinationPath_;
        return {};
    }

    bool RemoveDirectory(ara::core::String const& path) const noexcept
    {
        currentFunction_ = __func__;
        const ara::core::Result<void> removeDirError = fs_.RemoveDirectory(path);
        if (removeDirError.CheckError(libs::UcmFilesystemErrc::kRemoveDirectory)) {
            log_.LogError() << actionPurposeForLog_ << currentFunction_ << "failed to remove" << path;
            return false;
        }
        log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "removed" << path;
        return true;
    }

    bool AppendCurrentSwclToProcesses() noexcept
    {
        currentFunction_ = __func__;
        return jsonHelper_->appendItemsToProcesses(  //
            jsonToReadFrom_,
            jsonToWriteTo_,
            fs_.GetSubdirectories(finalDestinationPath_),
            actionPurposeForLog_ + " " + currentFunction_,
            log_);
    }

    bool RemoveAllVersionsOfCurrentSwclFromProcesses() noexcept
    {
        currentFunction_ = __func__;
        const String swclWithoutVersionPath = finalDestinationPath_.substr(0, finalDestinationPath_.find_last_of("/"));
        return jsonHelper_->removeAllElementsStartingWithPrefix(  //
            jsonToReadFrom_,
            jsonToWriteTo_,
            swclWithoutVersionPath,
            actionPurposeForLog_ + " " + currentFunction_,
            log_);
    }

private:
    std::unique_ptr<JsonHelper> jsonHelper_;
    ara::core::String jsonToReadFrom_;
    ara::core::String jsonToWriteTo_;
};  // namespace pkgmgr

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_STORAGE_SWCL_BASE_ACTION_H_
