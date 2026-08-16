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

// ara
#include "ara/log/logger.h"
// pkgmgr
#include "fsm/fsm_manager.h"
#include "fsm/package_manager_state.h"
#include "storage/filesystem_swcl_manager.h"
// current
#include "executors/executor_of_rollback.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
void ExecutorOfRollback::runInThread(FsmManager& fsm, std::unique_lock<std::mutex> lock) const noexcept
{
    std::thread t(
        [&](FsmManager& lambdaFsm, std::unique_lock<std::mutex> lambdaLock) {
            static_cast<void>(lambdaLock);
            const bool needToReboot = lambdaFsm.swclManager_.IsRebootNeeded();

            if (SmPrepareRollback(lambdaFsm.swclManager_, lambdaFsm.smService_, lambdaFsm.log_)
                && SmResetMachine(needToReboot, lambdaFsm.smService_, lambdaFsm.log_)) {
                if (!needToReboot) {
                    lambdaFsm.log_.LogInfo() << "Rollback does not need to reboot";
                    lambdaFsm.switchTo(PackageManagementStatusType::kRolledBack);
                    for (auto& item : lambdaFsm.rollbackPromises_) {
                        item->set_value();
                    }
                    lambdaFsm.log_.LogInfo() << "Rollback succeeded";
                    lambdaFsm.rollbackPromises_.clear();
                } else {
                    lambdaFsm.log_.LogInfo() << "Rollback reboots here";
                    // TODO: rebooting here
                }
            } else {
                lambdaFsm.switchTo(PackageManagementStatusType::kRollingBackFailed);
                // for (auto& item : lambdaFsm.rollbackPromises_) {
                //     item->SetError(UcmErrc::kNotAbleToRollback); TODO: check
                // }
                lambdaFsm.rollbackPromises_.clear();
                lambdaFsm.log_.LogInfo() << "Rollback failed";
            }
        },
        std::ref(fsm),
        std::move(lock));
    t.detach();
}

bool ExecutorOfRollback::SmPrepareRollback(FileSystemSWCLManager& swclManager,
    UpdateRequestAdapter& smservice,
    ara::log::Logger& log) const noexcept
{
    for (auto const& swcl : swclManager.GetSwclsThatWillChangeAfterActivation()) {
        const auto FGs = swcl.swclManifest_.claimedFunctionGroup_;
        const auto prepare_result = smservice.PrepareRollback(FGs).GetResult();
        if (prepare_result.HasValue()) {
            log.LogInfo() << swcl.swclManifest_.shortName_ << " - PrepareRollback succeeded";
        } else {
            log.LogError() << "PrepareRollback failed:" << prepare_result.Error().Message();
            return false;
        }
    }

    /// TODO: Change Symlinks or A/B switch

    return true;
}

bool ExecutorOfRollback::SmResetMachine(bool needToReboot,
    UpdateRequestAdapter& smservice,
    ara::log::Logger& log) const noexcept
{
    if (needToReboot) {
        const auto reset_result = smservice.ResetMachine().GetResult();
        if (reset_result.HasValue()) {
            log.LogInfo() << "ResetMachine succeeded";
        } else {
            log.LogError() << "ResetMachine failed:" << reset_result.Error().Message();
            return false;
        }
    }
    // else
    //{
    /// TODO: 1) See how to reparse manifests (request em to do it?)
    //         or just manage to call ProcessesListManager.UpdateProcessesList()? though it doesn't support "remove"
    //         case
    //        2) call ReparseManifests from fsm?
    // return ReparseManifests();

    //}
    return true;
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
