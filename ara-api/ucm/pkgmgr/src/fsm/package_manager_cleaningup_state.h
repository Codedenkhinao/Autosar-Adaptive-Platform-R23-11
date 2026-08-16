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

#ifndef ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_CLEANINGUP_STATE_H_
#define ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_CLEANINGUP_STATE_H_

#include <memory>

#include "fsm/fsm_manager.h"
#include "fsm/package_manager_state.h"
#include "package_manager_impl/package_manager_impl.h"
#include "transfer/receive_types.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

/// @brief Class representing CleaningUp state of Package Manager
/// It is designed according to the State Pattern
///
/// @uptrace{SWS_UCM_00163, cbe17179f5d0c90b98f49d8e8dafc2ff76ffdef8}
/// @uptrace{SWS_UCM_00164, 253eae9e2b1406e3e17044ef294757b82e968f75}
/// @uptrace{SWS_UCM_00127, f66c3b914f3166d68344688c2c3485b1bf9beafc}
class PackageManagerCleaningUpState final : public PackageManagerState
{
    /// Defines, if all executed actions at the cleanup should be reverted or not.
    FinalActionType finalAction_;

public:
    PackageManagerCleaningUpState(FinalActionType finalAction) noexcept;

    /// <inheritdoc>
    /// @uptrace{SWS_UCM_00147, abc57314750fc72e7ba29bc857e4837a17abdc9d}
    /// @uptrace{SWS_UCM_00192, 615de1e9a94584457cee27a152394036d74e494d}
    /// @uptrace{SWS_UCM_00193, da80f7d428d1cdf00e646274783d2b412a4c96d8}
    /// @uptrace{SWS_UCM_00194, 8a3091556bf16725634333b3e91eec98302484e9}
    /// @uptrace{SWS_UCM_00197, 982ec6c601facd345c63970d2ab7f55d9171f866}
    /// @uptrace{SWS_UCM_00198, 1f1c6ad8f7f2ddd7d13b7d9528afc912af324125}
    /// @uptrace{SWS_UCM_00199, a8c46859aef51824bbea24f9892c3058fbdecd8e}
    void Done(FsmManager& owner, ara::core::Promise<void>) noexcept override;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_CLEANINGUP_STATE_H_
