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

// pkgmgr
#include "fsm/fsm_manager.h"  // FsmManager
#include "fsm/package_manager_processing_state.h"
#include "software_package_manager.h"
#include "storage/filesystem_swcl_manager.h"
// local
#include "fsm/package_manager_state.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

// This group of helper methods is not pure, because not all descendant states have each method.
void PackageManagerState::OnProcessSwPackageSucceeded(FsmManager&) noexcept
{ }

void PackageManagerState::OnProcessSwPackageFailed(FsmManager&) noexcept
{ }

void PackageManagerState::Done(FsmManager&, ara::core::Promise<void> promise) noexcept
{
    promise.SetError(UcmErrc::kOperationNotPermitted);
}

void PackageManagerState::RollbackDone(FsmManager&) noexcept
{ }

static ara::core::Future<void> notPermitted() noexcept
{
    ara::core::Promise<void> promise;
    promise.SetError(UcmErrc::kOperationNotPermitted);
    return promise.get_future();
}

ara::core::Future<void> PackageManagerState::Activate(FsmManager&, std::unique_lock<std::mutex> lock) noexcept
{
    static_cast<void>(lock);
    return notPermitted();
}

ara::core::Future<void> PackageManagerState::Finish(FsmManager&, std::unique_lock<std::mutex> lock) noexcept
{
    static_cast<void>(lock);
    return notPermitted();
}

ara::core::Future<void> PackageManagerState::RevertProcessedSwPackages(FsmManager&,
    std::unique_lock<std::mutex> lock) noexcept
{
    static_cast<void>(lock);
    return notPermitted();
}

ara::core::Future<void> PackageManagerState::Rollback(FsmManager&, std::unique_lock<std::mutex> lock) noexcept
{
    static_cast<void>(lock);
    return notPermitted();
}

ara::core::Future<void> PackageManagerState::ProcessSwPackage(FsmManager&,
    const TransferIdType&,
    const UcmInternalInfo&,
    std::unique_lock<std::mutex> lock) noexcept
{
    static_cast<void>(lock);
    return notPermitted();
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
