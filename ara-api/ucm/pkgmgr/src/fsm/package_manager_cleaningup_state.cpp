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

#include "fsm/fsm_manager.h"  // FsmManager
#include "package_manager_impl/package_manager_impl.h"
#include "fsm/package_manager_idle_state.h"
#include "package_manager/package_manager.h"
#include "storage/filesystem_swcl_manager.h"
// current
#include "fsm/package_manager_cleaningup_state.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

PackageManagerCleaningUpState::PackageManagerCleaningUpState(FinalActionType finalAction) noexcept
    : finalAction_{finalAction}
{ }

void PackageManagerCleaningUpState::Done(FsmManager& owner, ara::core::Promise<void> promise) noexcept
{
    owner.log_.LogInfo() << "Performing the cleanup";

    if (finalAction_ == FinalActionType::Revert) {
        const ara::core::Result<void> result = owner.swclManager_.RevertAllActions();
        if (result.HasValue()) {
            promise.set_value();
        } else {
            promise.SetError(result.Error());
        }
    } else {
        const ara::core::Result<void> result = owner.swclManager_.CommitAllActions();
        if (result.HasValue()) {
            promise.set_value();
        } else {
            promise.SetError(result.Error());
        }
    }

    /// copy of the actions realized by UCM during this update sequence
    /// write those actions and related information into the UCM History file
    UcmDatabase ucmDtb(owner.swclManager_.historyFile_, owner.fs_);
    ucmDtb.SaveLastSnapshot(owner.swclManager_.GetReversibleActionsInfo(), owner.SwclActivationTimeStamp());

    owner.swclManager_.owner_->actions_.clear();  // finish the campaign
    owner.currentStatusKVS_.CleanStatus();
    owner.swclManager_.ResetSWCLChangeInfo();

    owner.switchTo(PackageManagementStatusType::kIdle);
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
