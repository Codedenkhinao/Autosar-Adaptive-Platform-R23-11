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
#include "ara/core/promise.h"
#include "ara/log/logger.h"
// pkgmgr
#include "fsm/fsm_manager.h"
#include "fsm/package_manager_state.h"

// current
#include "executors/executor_of_cleanup.h"  // ExecutorOfCleanup

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
ara::core::Future<void> ExecutorOfCleanup::runInThread(FsmManager& fsm,
    std::unique_lock<std::mutex> lock) const noexcept
{
    ara::core::Promise<void> promise;
    auto future = promise.get_future();

    std::thread t(
        [&](ara::core::Promise<void> lambdaPromise, FsmManager& lambdaFsm, std::unique_lock<std::mutex> lambdaLock) {
            static_cast<void>(lambdaLock);

            lambdaFsm.log_.LogDebug() << "Start cleanup";

            lambdaFsm.smService_.StopUpdateSession();
            lambdaFsm.Done(std::move(lambdaPromise));
        },
        std::move(promise),
        std::ref(fsm),
        std::move(lock));
    t.detach();

    return future;
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
