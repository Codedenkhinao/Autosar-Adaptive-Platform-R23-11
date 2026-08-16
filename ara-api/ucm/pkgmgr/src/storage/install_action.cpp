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
#include "extraction/filesystem.h"
#include "parsing/software_cluster.h"
#include "parsing/software_package.h"
#include "storage/install_action.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
using String = ara::core::String;

ara::core::Result<void> InstallAction::Execute(const ara::core::Vector<SoftwareCluster>& swcls) noexcept
{
    static_cast<void>(swcls);
    currentFunction_ = __func__;  // is also used by nested calls
    // File operations
    const auto result = PutSwpToSwclDirectory();
    if (!result.HasValue()) {
        log_.LogDebug() << actionPurposeForLog_ << currentFunction_
                        << "failed because could not put software package files into software cluster directory";
        return result;
    }

    // Snapshot operations
    using namespace std::chrono;
    snapshot_.time = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
    log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "snapshot TimeStamp =" << snapshot_.time;

    allowCommitOrRevert_ = true;
    snapshot_.resolution = ResultType::kActivated;

    // Process list operations
    if (!AppendCurrentSwclToProcesses()) {
        log_.LogError() << actionPurposeForLog_ << currentFunction_ << "failed to add new SWCL to process list";
        snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kProcessedSoftwarePackageInconsistent);
        return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "succeeded";
    return {};
}

ara::core::Result<void> InstallAction::RevertChanges() noexcept
{
    currentFunction_ = __func__;  // is also used by nested calls
    snapshot_.resolution = ResultType::kVerificationFailed;

    if (!allowCommitOrRevert_) {
        log_.LogError() << actionPurposeForLog_ << currentFunction_ << "failed because Execute failed previously";
        snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kProcessedSoftwarePackageInconsistent);
        return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    // File operations
    if (!RemoveDirectory(finalDestinationPath_)) {
        log_.LogError() << actionPurposeForLog_ << currentFunction_ << "failed because could not remove"
                        << finalDestinationPath_;
        snapshot_.failureError = static_cast<uint64_t>(UcmErrc::kProcessedSoftwarePackageInconsistent);
        return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    // Snapshot operations
    allowCommitOrRevert_ = false;
    snapshot_.resolution = ResultType::kActivatedAndRolledBack;

    log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "succeeded";
    return {};
}

ara::core::Result<void> InstallAction::CommitChanges() noexcept
{
    currentFunction_ = __func__;
    snapshot_.resolution = ResultType::kActivated;
    log_.LogDebug() << actionPurposeForLog_ << currentFunction_ << "succeeded";
    return {};
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
