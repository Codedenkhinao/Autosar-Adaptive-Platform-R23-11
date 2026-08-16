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

#ifndef ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_READY_STATE_H_
#define ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_READY_STATE_H_

#include <memory>

#include "fsm/package_manager_state.h"
#include "transfer/receive_types.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class UcmInternalInfo;

/// @brief Class representing Ready (default) state of Package Manager
///
/// @uptrace{SWS_UCM_00007, 1f06ff0dbb62befd08052e7695c09b0f3a05cbbf}
/// @uptrace{SWS_UCM_00084, f0365d6575e3f545d04d2738901bf4c91fe0986b}
/// @uptrace{SWS_UCM_00081, e728a83c3a7ec27687eccd6704c3f8e7d013f17f}
/// @uptrace{SWS_UCM_00162, 99250e0ee138c2630bcd884681fbc9a9c72dd61a}
class PackageManagerReadyState final : public PackageManagerState
{
public:
    /// <inheritdoc>
    ara::core::Future<void> ProcessSwPackage(FsmManager& owner,
        const TransferIdType& id,
        const UcmInternalInfo& info,
        std::unique_lock<std::mutex> lock) noexcept override;

    /// <inheritdoc>
    ara::core::Future<void> Activate(FsmManager& owner, std::unique_lock<std::mutex> lock) noexcept override;

    /// <inheritdoc>
    ara::core::Future<void> RevertProcessedSwPackages(FsmManager& owner,
        std::unique_lock<std::mutex> lock) noexcept override;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_READY_STATE_H_
