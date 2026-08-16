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

#ifndef ARA_UCM_VPKGMGR_FSM_STATE_ACTIVATING_
#define ARA_UCM_VPKGMGR_FSM_STATE_ACTIVATING_

#include "fsm/vpm_state_machine.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

struct CancellingState;
struct VehicleCheckingState;

struct ActivatingState : sc::state<ActivatingState, VpmStateMachine>
{
    ara::core::String label_{"kActivating"};

    ActivatingState(my_context ctx)
        : my_base(ctx)
    {
        /// @uptrace{SWS_VUCM_01234, 6b41fab02652f7e2641d9730881daf0cefce03d4}
        /// @uptrace{SWS_VUCM_01275}
        context<VpmStateMachine>().log_.LogInfo()
            << wrapped(context<VpmStateMachine>().currentStateString_) << "->" << label_;
        context<VpmStateMachine>().currentStateString_ = label_;

        context<VpmStateMachine>().SwitchTo(CampaignStateType::kActivating);
    }
    typedef boost::mpl::list<sc::transition<EvCancelCampaign, CancellingState>,
        sc::custom_reaction<EvInternalDataChange>,
        sc::custom_reaction<EvGetSwProcessProgress>,
        sc::custom_reaction<EvGetSwTransferToUCMMasterProgress>,
        sc::custom_reaction<EvVehicleCheck> >
        reactions;
    /// @uptrace{SWS_VUCM_01239, 5fd8c94b6a7f64f60633aedad81a13bcbe347a0b}
    sc::result react(const EvInternalDataChange&)
    {
        if (context<VpmStateMachine>().IsAllCurrentStatusActivated()) {
            return transit<VehicleCheckingState>();
        }
        if (context<VpmStateMachine>().IsActivationError()) {
            return transit<CancellingState>();
        }
        return discard_event();
    }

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

    sc::result react(const EvVehicleCheck& event)
    {
        event.promise_->SetError(VUcmErrc::kOperationNotPermitted);
        return discard_event();
    }
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_FSM_STATE_ACTIVATING_
