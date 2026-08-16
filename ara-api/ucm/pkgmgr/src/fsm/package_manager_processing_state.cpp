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

#include "executors/executor_of_cleanup.h"  // ExecutorOfCleanup
#include "fsm/fsm_manager.h"  // FsmManager
#include "fsm/package_manager_cleaningup_state.h"
#include "fsm/package_manager_idle_state.h"
#include "fsm/package_manager_processing_state.h"
#include "fsm/package_manager_ready_state.h"
#include "package_manager/package_manager.h"
#include "software_package_manager.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

void PackageManagerProcessingState::OnProcessSwPackageSucceeded(FsmManager& owner) noexcept
{
    owner.switchTo(PackageManagementStatusType::kReady);
}

void PackageManagerProcessingState::OnProcessSwPackageFailed(FsmManager& owner) noexcept
{
    if (owner.swpManager_.ThereAreNoProcessedPackages()) {
        owner.switchTo(PackageManagementStatusType::kIdle);
    } else {
        owner.switchTo(PackageManagementStatusType::kReady);
    }
}

ara::core::Future<void> PackageManagerProcessingState::RevertProcessedSwPackages(FsmManager& owner,
    std::unique_lock<std::mutex> lock) noexcept
{
    owner.switchTo(PackageManagementStatusType::kCleaningUp, FinalActionType::Revert);
    ara::core::Promise<void> promise;
    ara::core::Future<void> future{promise.get_future()};

    const auto cleanupResult{owner.executorOfCleanup_.runInThread(owner, std::move(lock)).GetResult()};
    if (cleanupResult.HasValue()) {
        promise.set_value();
    } else {
        promise.SetError(UcmErrc::kNotAbleToRevertPackages);
    }
    return future;
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
