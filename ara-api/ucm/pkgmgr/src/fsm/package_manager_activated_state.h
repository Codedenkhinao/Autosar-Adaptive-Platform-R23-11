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

#ifndef ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_ACTIVATED_STATE_H_
#define ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_ACTIVATED_STATE_H_

#include <memory>

#include "fsm/package_manager_state.h"
#include "transfer/receive_types.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

/// @brief Class representing Activated state of Package Manager
///
/// @uptrace{SWS_UCM_00126, db4db1c3956f221a36ecbfe11d152ee7a9b8246a}
/// @uptrace{SWS_UCM_00146, 6350321288af77e0e40a0399ec6800c1d25705fb}
class PackageManagerActivatedState final : public PackageManagerState
{
public:
    /// <inheritdoc>
    ara::core::Future<void> Finish(FsmManager& owner, std::unique_lock<std::mutex> lock) noexcept override;

    /// <inheritdoc>
    /// @uptrace{SWS_UCM_00126, db4db1c3956f221a36ecbfe11d152ee7a9b8246a}
    ara::core::Future<void> Rollback(FsmManager& owner, std::unique_lock<std::mutex> lock) noexcept override;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_ACTIVATED_STATE_H_
