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

#include "ara/phm/global_supervision_status_state_machine.h"

namespace ara
{
namespace phm
{

GlobalSupervisionStatusStateMachine::GlobalSupervisionStatusStateMachine(std::uint32_t supervisionCycle,
    std::uint32_t expiredSupervisionCyclesTolerance)
    : supervisionCycle_{supervisionCycle}
    , expiredSupervisionCyclesTolerance_{expiredSupervisionCyclesTolerance}
    , expiredSupervisionCyclesCounter_{0}
    , status_{GlobalSupervisionStatus::kDeactivated}
///< @uptrace{SWS_PHM_00218, 7dd26b739f6a693ea6eb4591a06b695656df742b}
{ }

ara::core::Result<GlobalSupervisionStatus> GlobalSupervisionStatusStateMachine::UpdateGlobalSupervisionStatus(
    std::uint32_t localStatusCounterFAILED,
    std::uint32_t localStatusCounterEXPIRED)
{
    switch (status_) {
    case GlobalSupervisionStatus::kDeactivated:
        if (localStatusCounterFAILED == 0 && localStatusCounterEXPIRED == 0)
            status_ = GlobalSupervisionStatus::kOK;
        break;

    case GlobalSupervisionStatus::kOK:
        /// @uptrace{SWS_PHM_00221, 57e24eff83cfb00d845174d28d3edea53e736df5}
        if (localStatusCounterFAILED == 0 && localStatusCounterEXPIRED == 0)
            status_ = GlobalSupervisionStatus::kOK;

        /// @uptrace{SWS_PHM_00223, 9f02b6d8c16e2eb1b5dc934e896581ef83ae9850}
        else if (localStatusCounterFAILED >= 1 && localStatusCounterEXPIRED == 0)
            status_ = GlobalSupervisionStatus::kFailed;

        /// @uptrace{SWS_PHM_00224, a43382b4656ab4192bcb87c6406435c1daaf15fb}
        else if (localStatusCounterEXPIRED >= 1 && expiredSupervisionCyclesTolerance_ > 0) {
            status_ = GlobalSupervisionStatus::kExpired;
            expiredSupervisionCyclesCounter_++;
        }

        /// @uptrace{SWS_PHM_00225, 5409d08519a32d3212638a93e5b775522f5c5c5a}
        else if (localStatusCounterEXPIRED >= 1 && expiredSupervisionCyclesTolerance_ == 0)
            status_ = GlobalSupervisionStatus::kStopped;

        else {
            // nothing, stay in OK
        }
        break;

    case GlobalSupervisionStatus::kFailed:
        /// @uptrace{SWS_PHM_00226, 22d06c41c97959db5bd1337dfe340820ef67bc24}
        if (localStatusCounterFAILED >= 1 && localStatusCounterEXPIRED == 0)
            status_ = GlobalSupervisionStatus::kFailed;

        /// @uptrace{SWS_PHM_00227, ea3d4a14a3fe670f291b52f4ff13377406e8da24}
        else if (localStatusCounterFAILED == 0 && localStatusCounterEXPIRED == 0)
            status_ = GlobalSupervisionStatus::kOK;

        /// @uptrace{SWS_PHM_00228, 3ef33e5562af4dc6d323d502edceb9474a70ee5e}
        else if (localStatusCounterEXPIRED >= 1 && expiredSupervisionCyclesTolerance_ > 0) {
            status_ = GlobalSupervisionStatus::kExpired;
            expiredSupervisionCyclesCounter_++;
        }
        /// @uptrace{SWS_PHM_00229, a566c6108db5aef3de1e0ffbebc58f42a10a10dd}
        else if (localStatusCounterEXPIRED >= 1 && expiredSupervisionCyclesTolerance_ == 0)
            status_ = GlobalSupervisionStatus::kStopped;

        else {
            // nothing, stay in STOPPED
        }
        break;

    case GlobalSupervisionStatus::kExpired:
        /// @uptrace{SWS_PHM_00230, 8653ea9d9499aab43717e8ccb1e648e21a556000}
        if (localStatusCounterEXPIRED >= 1 && (expiredSupervisionCyclesCounter_ < expiredSupervisionCyclesTolerance_)) {
            status_ = GlobalSupervisionStatus::kExpired;
            expiredSupervisionCyclesCounter_++;
        }
        /// @uptrace{SWS_PHM_00231, e449be9910d506cc904f976f09966e226e1ec60a}
        else if (localStatusCounterEXPIRED >= 1
            && (expiredSupervisionCyclesCounter_ == expiredSupervisionCyclesTolerance_))
            status_ = GlobalSupervisionStatus::kStopped;

        break;

    case GlobalSupervisionStatus::kStopped:
        break;

    default:
        // undefined state, should never happen
        break;
    }
    return status_;
}

void GlobalSupervisionStatusStateMachine::ResetExpiredSupervisionCycleCounter()
{
    expiredSupervisionCyclesCounter_ = 0;
}

}  // namespace phm
}  // namespace ara
