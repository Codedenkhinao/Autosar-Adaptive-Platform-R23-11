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

#include "executors/executor_of_cleanup.h"
#include "executors/executor_of_rollback.h"
#include "fsm/fsm_manager.h"
#include "fsm/package_manager_activated_state.h"
#include "fsm/package_manager_cleaningup_state.h"
#include "fsm/package_manager_rollingback_state.h"
#include "package_manager_impl/package_manager_impl.h"
#include "package_manager/package_manager.h"

#include <memory>

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

ara::core::Future<void> PackageManagerActivatedState::Finish(FsmManager& owner,
    std::unique_lock<std::mutex> lock) noexcept
{
    owner.switchTo(PackageManagementStatusType::kCleaningUp, FinalActionType::Commit);

    return owner.executorOfCleanup_.runInThread(owner, std::move(lock));
}

ara::core::Future<void> PackageManagerActivatedState::Rollback(FsmManager& owner,
    std::unique_lock<std::mutex> lock) noexcept
{
    owner.switchTo(PackageManagementStatusType::kRollingBack);

    std::shared_ptr<ara::core::Promise<void>> promisePtr = std::make_shared<ara::core::Promise<void>>();
    owner.rollbackPromises_.push_back(promisePtr);

    // now even if the rollback is executed in background and the promise is removed from the container,
    // it is still guaranteed to be held by promisePtr variable

    owner.executorOfRollback_.runInThread(owner, std::move(lock));

    return promisePtr->get_future();
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
