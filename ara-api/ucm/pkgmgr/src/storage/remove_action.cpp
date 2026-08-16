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

#include "ara/ucm/impl_type_resulttype.h"
#include "parsing/software_cluster.h"
#include "storage/remove_action.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

ara::core::Result<void> RemoveAction::Execute(const ara::core::Vector<SoftwareCluster>& swcls) noexcept
{
    currentFunction_ = __func__;

    // File operations
    for (auto const& swcl : swcls) {
        if (manifest_.shortName_ == swcl.swclManifest_.shortName_) {
            pathToPreviousSwclToRemove_ = fs_.GetFilePrefix(swcl.swclManifestPath_);
            log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "pathToPreviousSwclToRemove_"
                            << pathToPreviousSwclToRemove_;
            break;
        }
    }

    if (pathToPreviousSwclToRemove_.empty()) {
        log_.LogError() << actionPurposeForLog_ << currentFunction_ << "failed because the software cluster"
                        << manifest_.shortName_ << "is not available";
        snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kOperationNotPermitted);
        return ara::core::Result<void>::FromError(UcmErrc::kOperationNotPermitted);
    }

    if (!fs_.DoesDirectoryExist(swclParentDir_)) {
        log_.LogError() << actionPurposeForLog_ << currentFunction_
                        << "failed because software cluster is not available";
        snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kProcessedSoftwarePackageInconsistent);
        return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    // Snapshot operations
    snapshot_.time
        = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
              .count();
    log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "Timestamp = " << snapshot_.time;

    allowCommitOrRevert_ = true;
    snapshot_.resolution = ResultType::kActivated;

    // Process list operations

    // remove the old SWCL from the list of all processes
    if (!RemoveAllVersionsOfCurrentSwclFromProcesses()) {
        log_.LogError() << actionPurposeForLog_ << currentFunction_ << "failed to remove SWCLs from process list";
        snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kProcessedSoftwarePackageInconsistent);
        return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "succeeded";
    return {};
}

ara::core::Result<void> RemoveAction::RevertChanges() noexcept
{
    currentFunction_ = __func__;
    snapshot_.resolution = ResultType::kVerificationFailed;

    if (!allowCommitOrRevert_) {
        log_.LogError() << actionPurposeForLog_ << currentFunction_ << "failed because Execute failed previously";
        snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kProcessedSoftwarePackageInconsistent);
        return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    // Here snapshot_.resolution is treated as a total result, i.e. that "SWCL was removed".
    // Thus if Revert succeeds, snapshot_.resolution becomes "kActivatedAndRolledBack".

    // File operations
    if (!RemoveDirectory(extractionPath_)) {
        snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kProcessedSoftwarePackageInconsistent);
        return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    // Snapshot operations
    allowCommitOrRevert_ = false;
    snapshot_.resolution = ResultType::kActivatedAndRolledBack;

    // Process list operations
    // use original PROCESSES.json file

    log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "succeeded";
    return {};
}

ara::core::Result<void> RemoveAction::CommitChanges() noexcept
{
    currentFunction_ = __func__;

    snapshot_.resolution = ResultType::kVerificationFailed;

    if (!allowCommitOrRevert_) {
        log_.LogError() << actionPurposeForLog_ << currentFunction_ << "failed because Execute failed previously";
        snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kProcessedSoftwarePackageInconsistent);
        return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    // File operations
    if (!RemoveDirectory(pathToPreviousSwclToRemove_)) {
        snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kOperationNotPermitted);
        return ara::core::Result<void>::FromError(UcmErrc::kOperationNotPermitted);
    }

    if (fs_.GetSubdirectories(swclParentDir_).empty()) {
        if (!RemoveDirectory(swclParentDir_)) {
            snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kOperationNotPermitted);
            return ara::core::Result<void>::FromError(UcmErrc::kOperationNotPermitted);
        }
    }
    if (!RemoveDirectory(extractionPath_)) {
        snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kOperationNotPermitted);
        return ara::core::Result<void>::FromError(UcmErrc::kOperationNotPermitted);
    }

    // Snapshot operations
    allowCommitOrRevert_ = false;
    snapshot_.resolution = ResultType::kActivated;

    // Process list operations
    // use new PROCESSES.json file

    log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "succeeded";
    return {};
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
