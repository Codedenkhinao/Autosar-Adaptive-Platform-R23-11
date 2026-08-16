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

#ifndef ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_VERIFYING_STATE_H_
#define ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_VERIFYING_STATE_H_

// std
#include <memory>
// ucm-libs
#include "transfer/receive_types.h"
// current
#include "fsm/package_manager_state.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

/// @brief Class representing Verifying state of Package Manager
/// It is designed according to the State Pattern
///
/// @uptrace{SWS_UCM_00085, 8e3bf330c39d9e3efbebecfa60b2c1282e0528d0}
/// @uptrace{SWS_UCM_00107, fe5a90cd6b652044e515c9bf808ac2bb27f67001}
/// @uptrace{SWS_UCM_00155, c1d53900d0df783edff9a9acf0669e46fca4e67e}
/// @uptrace{SWS_UCM_00126, db4db1c3956f221a36ecbfe11d152ee7a9b8246a}
/// TODO: Implement AR-111662 and AR-116516
/// @uptrace{SWS_UCM_00160, 6a456ed8248f7dbdcadefcc3a881bd76d33fd7d6}
class PackageManagerVerifyingState final : public PackageManagerState
{
public:
    PackageManagerVerifyingState(FsmManager& owner) noexcept;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_VERIFYING_STATE_H_
