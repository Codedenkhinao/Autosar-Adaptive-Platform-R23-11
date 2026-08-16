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
// current
#include "executors/executor_of_verify.h"
#include "executors/executor_of_rollback.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
void ExecutorOfVerify::runInThread(std::unique_ptr<ara::core::Promise<void>> activatePromise,
    FsmManager& fsm,
    std::unique_lock<std::mutex> lock) noexcept
{
    assert(activatePromise.get() != nullptr);

    std::thread t(
        [&](std::unique_ptr<ara::core::Promise<void>> lambdaPromise,
            FsmManager& lambdaFsm,
            std::unique_lock<std::mutex> lambdaLock) {
            assert(lambdaPromise.get() != nullptr);

            lambdaFsm.log_.LogDebug() << "Verification started";

            const bool needToReboot = lambdaFsm.swclManager_.IsRebootNeeded();

            const auto verify_result
                = Verify(needToReboot, lambdaFsm.swclManager_, lambdaFsm.smService_, lambdaFsm.log_);

            if (verify_result.HasValue()) {
                if (needToReboot == false) {
                    lambdaFsm.log_.LogDebug() << "Verification does not need to reboot";
                    if (lambdaFsm.rollbackPromises_.empty()) {
                        lambdaFsm.switchTo(PackageManagementStatusType::kActivated);
                        lambdaFsm.log_.LogDebug() << "Verification succeeded";
                        lambdaPromise->set_value();
                        lambdaPromise = nullptr;
                    } else {
                        lambdaFsm.log_.LogDebug() << "Rollback was triggered during verification";
                        lambdaFsm.switchTo(PackageManagementStatusType::kRollingBack);

                        // TODO: clarify what to return to Activate()
                        lambdaPromise->SetError(UcmErrc::kVerificationFailed);
                        lambdaPromise = nullptr;
                        lambdaFsm.executorOfRollback_.runInThread(lambdaFsm, std::move(lambdaLock));
                    }
                } else {
                    lambdaFsm.log_.LogDebug() << "Verification reboots now";
                    // TODO: rebooting here
                    lambdaFsm.log_.LogDebug() << "Verification succeeded";
                    lambdaPromise->set_value();
                    lambdaPromise = nullptr;
                }
            } else {
                lambdaFsm.switchTo(PackageManagementStatusType::kRollingBack);

                lambdaFsm.log_.LogDebug() << "Verification failed";
                lambdaPromise->SetError(verify_result.Error());
                lambdaPromise = nullptr;

                lambdaFsm.executorOfRollback_.runInThread(lambdaFsm, std::move(lambdaLock));
            }
            assert(lambdaPromise.get() == nullptr);
        },
        std::move(activatePromise),
        std::ref(fsm),
        std::move(lock));
    t.detach();
}

void ExecutorOfVerify::runInThreadAfterReboot(FsmManager& fsm, std::unique_lock<std::mutex> lock) noexcept
{
    std::thread t(
        [&](FsmManager& lambdaFsm, std::unique_lock<std::mutex> lambdaLock) {
            lambdaFsm.log_.LogDebug() << "Start verification after reboot";

            const auto verify_result = VerifyAfterRestart(lambdaFsm.swclManager_, lambdaFsm.smService_, lambdaFsm.log_);
            if (verify_result.HasValue()) {
                lambdaFsm.log_.LogDebug() << "Verification succeeded";
                lambdaFsm.switchTo(PackageManagementStatusType::kActivated);
            } else {
                lambdaFsm.log_.LogDebug() << "Verification failed";
                lambdaFsm.switchTo(PackageManagementStatusType::kRollingBack);
                lambdaFsm.executorOfRollback_.runInThread(lambdaFsm, std::move(lambdaLock));
            }
        },
        std::ref(fsm),
        std::move(lock));
    t.detach();
}

ara::core::Result<void> ExecutorOfVerify::Verify(bool needToReboot,
    FileSystemSWCLManager& swclManager,
    UpdateRequestAdapter& smservice,
    ara::log::Logger& log) const noexcept
{
    log.LogDebug() << "Verify before restart (change symlinks or A/B switch)";
    const auto verifybefore_result = VerifyBeforeRestart();
    if (!verifybefore_result.HasValue())
        return verifybefore_result;
    const auto verifyon_result = VerifyOnRestart(needToReboot, smservice, log);
    if (!verifyon_result.HasValue())
        return verifyon_result;

    if (!needToReboot) {
        const auto verifyafter_result = VerifyAfterRestart(swclManager, smservice, log);
        if (!verifyafter_result.HasValue()) {
            return verifyafter_result;
        }
    }
    return {};
}

ara::core::Result<void> ExecutorOfVerify::VerifyBeforeRestart() const noexcept
{
    /// TODO: Change Symlinks or A/B switch

    return {};
}

ara::core::Result<void> ExecutorOfVerify::VerifyOnRestart(bool needToReboot,
    UpdateRequestAdapter& smservice,
    ara::log::Logger& log) const noexcept
{
    log.LogDebug() << "Verify on restart";
    if (needToReboot) {
        log.LogDebug() << "ResetMachine (reboot) is required";
        const auto reset_result = smservice.ResetMachine().GetResult();
        if (reset_result.HasValue()) {
            log.LogInfo() << "ResetMachine was successful";
        } else {
            log.LogError() << "ResetMachine failed:" << reset_result.Error().Message();
            return ara::core::Result<void>::FromError(UcmErrc::kVerificationFailed);
        }
    } else {
        log.LogDebug() << "ResetMachine (reboot) is not required";
        /// TODO: 1) See how to reparse manifests (request em to do it?)
        //         or just manage to call ProcessesListManager.UpdateProcessesList()? though it doesn't support "remove"
        //         case
        //        2) call ReparseManifests from fsm?
        // return ReparseManifests();
    }
    return {};
}

ara::core::Result<void> ExecutorOfVerify::VerifyAfterRestart(FileSystemSWCLManager& swclManager,
    UpdateRequestAdapter& smservice,
    ara::log::Logger& log) const noexcept
{
    log.LogDebug() << "Verify after restart";
    for (auto const& swcl : swclManager.GetSwclsThatWillChangeAfterActivation()) {
        const auto FGs = swcl.swclManifest_.claimedFunctionGroup_;
        const auto prepare_reuslt = smservice.VerifyUpdate(FGs).GetResult();
        if (prepare_reuslt.HasValue()) {
            log.LogInfo() << swcl.swclManifest_.shortName_ << " - VerifyUpdate was successful";
        } else {
            log.LogError() << "VerifyUpdate failed:" << prepare_reuslt.Error().Message();
            return ara::core::Result<void>::FromError(UcmErrc::kVerificationFailed);
        }
    }
    return {};
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
