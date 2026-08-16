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
#include "ara/core/promise.h"  // ara::core::Promise
#include "ara/log/logger.h"  // ara::log::...
// pkgmgr
#include "fsm/fsm_manager.h"
#include "fsm/package_manager_state.h"
// current
#include "executors/executor_of_activate.h"
#include "executors/executor_of_verify.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
ara::core::Future<void> ExecutorOfActivate::runInThread(FsmManager& fsm,
    std::unique_lock<std::mutex> lock) const noexcept
{
    std::unique_ptr<ara::core::Promise<void>> promise = std::make_unique<ara::core::Promise<void>>();
    assert(!!promise);

    auto future = promise->get_future();

    std::thread t(
        [&](std::unique_ptr<ara::core::Promise<void>> lambdaPromise,
            FsmManager& lambdaFsm,
            std::unique_lock<std::mutex> lambdaLock) {
            const auto ActivateResult = Activate(lambdaFsm.swclManager_, lambdaFsm.smService_, lambdaFsm.log_);
            if (ActivateResult.HasValue()) {
                lambdaFsm.log_.LogDebug() << "Activate() continues to Verification";
                lambdaFsm.switchTo(PackageManagementStatusType::kVerifying);

                lambdaFsm.Verify(std::move(lambdaPromise), std::move(lambdaLock));
            } else {
                lambdaFsm.log_.LogDebug() << "Activate() failed";
                lambdaFsm.switchTo(PackageManagementStatusType::kReady);

                lambdaPromise->SetError(ActivateResult.Error());
            }
        },
        std::move(promise),
        std::ref(fsm),
        std::move(lock));
    t.detach();

    return future;
}

static ara::core::String join(ara::core::Vector<ara::core::String> const& strings, const char c)
{
    ara::core::String result;

    for (auto it = strings.begin(); it != strings.end(); ++it) {
        if (it != strings.begin()) {
            result += c;
        }
        result += *it;
    }
    return result;
}

ara::core::Result<void> ExecutorOfActivate::Activate(FileSystemSWCLManager& swclManager,
    UpdateRequestAdapter& smService,
    ara::log::Logger& log) const noexcept
{
    // DependencyCheck

    const auto namesOfMissingSwcls = swclManager.GetMissingDependencies();
    if (!namesOfMissingSwcls.empty()) {
        log.LogError() << __func__ << "DependencyCheck failed because of missing:" << join(namesOfMissingSwcls, ' ');
        return ara::core::Result<void>::FromError(UcmErrc::kMissingDependencies);
    }
    log.LogDebug() << __func__ << "DependencyCheck succeeded";

    // SM interaction: StartUpdateSession and then all PrepareUpdate(function group...)

    auto startUpdateFuture = smService.StartUpdateSession();

    constexpr auto startUpdateTimeout = std::chrono::milliseconds(200);  // TODO: read this value from configuration
    constexpr int startUpdateWaitingRetries = 3;  // TODO: read this value from configuration

    if (!startUpdateFuture.is_ready()) {
        for (int i = 0; i < startUpdateWaitingRetries; i++) {
            if (startUpdateFuture.wait_for(startUpdateTimeout) == ara::core::future_status::ready) {
                log.LogDebug() << __func__ << "startUpdateFuture.is_ready ="  //
                               << std::boolalpha << startUpdateFuture.is_ready();
                break;
            } else {
                log.LogDebug() << __func__ << "startUpdateFuture waited" << startUpdateTimeout << "ms...";
            }
        }
        if (!startUpdateFuture.is_ready()) {
            log.LogError() << __func__ << "failed because SM->StartUpdateSession did not respond in time";
            return ara::core::Result<void>::FromError(UcmErrc::kUpdateSessionRejected);
        }
    }
    auto startUpdateResult = startUpdateFuture.GetResult();

    if (!startUpdateResult.HasValue()) {
        log.LogError() << __func__ << "SM->StartUpdateSession failed:" << startUpdateResult.Error().Message();
        return ara::core::Result<void>::FromError(UcmErrc::kUpdateSessionRejected);
    }
    log.LogDebug() << __func__ << "SM->StartUpdateSession succeeded";

    for (auto const& swcl : swclManager.GetSwclsThatWillChangeAfterActivation()) {
        const auto FGs = swcl.swclManifest_.claimedFunctionGroup_;

        const auto prepareUpdateResult
            = smService.PrepareUpdate(FGs).GetResult();  // TODO: add a timeout and a number of retries

        const ara::core::String what
            = ara::core::String("SM->PrepareUpdate(") + join(FGs, ',') + ") for " + swcl.swclManifest_.shortName_;

        if (prepareUpdateResult.HasValue()) {
            log.LogDebug() << __func__ << "succeeded" << what;
        } else {
            log.LogError() << __func__ << "failed" << what << "because of" << prepareUpdateResult.Error().Message();
            return ara::core::Result<void>::FromError(UcmErrc::kPrepareUpdateFailed);
        }
    }

    log.LogDebug() << __func__ << "succeeded";
    return {};
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
