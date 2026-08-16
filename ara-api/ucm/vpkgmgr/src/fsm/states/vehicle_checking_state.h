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

#ifndef ARA_UCM_VPKGMGR_FSM_STATE_VEHICLE_CHECKING_
#define ARA_UCM_VPKGMGR_FSM_STATE_VEHICLE_CHECKING_

#include "fsm/vpm_state_machine.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

struct RollingBackState;

struct VehicleCheckingState : sc::state<VehicleCheckingState, VpmStateMachine>
{
    ara::core::String label_{"kVehicleChecking"};

    VehicleCheckingState(my_context ctx)
        : my_base(ctx)
    {
        context<VpmStateMachine>().log_.LogInfo()
            << wrapped(context<VpmStateMachine>().currentStateString_) << "->" << label_;
        context<VpmStateMachine>().currentStateString_ = label_;

        /// @uptrace{SWS_VUCM_01240, e1819e4ae1d01c5b737d30c93d8c5ce1b0876cd7}
        context<VpmStateMachine>().SwitchTo(CampaignStateType::kVehicleChecking);
        context<VpmStateMachine>().VehicleSanityCheck();
    }

    using reactions = boost::mpl::list<sc::transition<EvCancelCampaign, CancellingState>,
        sc::custom_reaction<EvGetSwProcessProgress>,
        sc::custom_reaction<EvGetSwTransferToUCMMasterProgress>,
        sc::custom_reaction<EvVehicleCheck> >;

    sc::result react(const EvGetSwProcessProgress& event)
    {
        context<VpmStateMachine>().finishGetSwProcessProgress(  //
            event.callId_,
            context<VpmStateMachine>().RetrieveProcessProgress());
        return discard_event();
    }

    sc::result react(const EvGetSwTransferToUCMMasterProgress& event)
    {
        context<VpmStateMachine>().finishGetSwTransferToUCMMasterProgress(  //
            event.callId_,
            context<VpmStateMachine>().RetrieveTransferProgress());
        return discard_event();
    }

    /// @uptrace{SWS_VUCM_01241, 10505bfda7c0549dab54709a4eb93d331710e546}
    /// @uptrace{SWS_VUCM_01242, 41b24e89bdf58f424a6b6dcbc14d1a7885784bd8}
    /// @uptrace{SWS_VUCM_01272, 05f83d1fdc5e8d62eda3564fb45d5197fb426370}
    sc::result react(const EvVehicleCheck& event)
    {
        if (event.vehicleCheckResolution_ && context<VpmStateMachine>().IsAllCurrentStatusIdle()) {
            event.promise_->set_value();
            return transit<IdleState>();
        } else {
            event.promise_->SetError(VUcmErrc::kVerificationFailed);
            return transit<CancellingState>();
        }
        return discard_event();
    }
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_FSM_STATE_VEHICLE_CHECKING_
