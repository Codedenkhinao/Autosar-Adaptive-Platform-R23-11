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

#ifndef ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_BUSY_STATE_H_
#define ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_BUSY_STATE_H_

#include "fsm/package_manager_state.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

/// @brief Class representing Idle (default) state of Package Manager
/// It is designed according to the State Pattern
///
/// @uptrace{SWS_UCM_00007, 1f06ff0dbb62befd08052e7695c09b0f3a05cbbf}
/// @uptrace{SWS_UCM_00149, 61b54aa452c270fcd403583612b1f7e35f2eb6a9}
/// @uptrace{SWS_UCM_00151, d2171d66c6e68ebb5f493b817dec0c4d1b7fc4c4}
/// @uptrace{SWS_UCM_00017, c996b4c85a5e28498d0e050575af97caba0913f4}
/// @uptrace{SWS_UCM_00083, 1efd62a7a067e892f5b4b946e33f5320e0a9972d}
class PackageManagerProcessingState final : public PackageManagerState
{
public:
    /// <inheritdoc>
    ara::core::Future<void> RevertProcessedSwPackages(FsmManager& owner,
        std::unique_lock<std::mutex> lock) noexcept override;

    /// <inheritdoc>
    void OnProcessSwPackageSucceeded(FsmManager& owner) noexcept override;

    /// <inheritdoc>
    /// @uptrace{SWS_UCM_00265, 8332da78e9171e5f21b185599e1a3e24f9cbb498}
    void OnProcessSwPackageFailed(FsmManager& owner) noexcept override;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_BUSY_STATE_H_
