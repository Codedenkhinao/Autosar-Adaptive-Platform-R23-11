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

#include <memory>
#include <thread>

#include "executors/executor_of_process_sw_package.h"
#include "fsm/fsm_manager.h"
#include "fsm/package_manager_idle_state.h"
#include "fsm/package_manager_processing_state.h"
#include "package_manager_impl/package_manager_impl.h"
#include "package_manager/package_manager.h"
#include "ucm_internal_info.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

ara::core::Future<void> PackageManagerIdleState::ProcessSwPackage(FsmManager& owner,
    const TransferIdType& id,
    const UcmInternalInfo& info,
    std::unique_lock<std::mutex> lock) noexcept
{
    owner.switchTo(PackageManagementStatusType::kProcessing);

    return owner.executorOfProcessSwPackage_.runInThread(owner, id, info, std::move(lock));
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
