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

#ifndef ARA_UCM_VPKGMGR_FSM_STATE_SYNCING_
#define ARA_UCM_VPKGMGR_FSM_STATE_SYNCING_

#include "fsm/vpm_state_machine.h"
#include "fsm/vpm_fsm_events.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

namespace sc = boost::statechart;

struct IdleState;

struct SyncingState : sc::state<SyncingState, VpmStateMachine>
{
    ara::core::String label_{"kSyncing"};

    SyncingState(my_context ctx)
        : my_base(ctx)
    {
        context<VpmStateMachine>().log_.LogInfo()
            << wrapped(context<VpmStateMachine>().currentStateString_) << "->" << label_;
        context<VpmStateMachine>().currentStateString_ = label_;

        /// @uptrace{SWS_VUCM_01218, 408d45c994de8038c2b19f4f51990baf77392cb2}
        context<VpmStateMachine>().SwitchTo(CampaignStateType::kSyncing, TransferStateType::kSyncing);
    }

    using reactions = boost::mpl::list<sc::transition<EvSyncingDone, IdleState>,
        sc::custom_reaction<EvCancelCampaignFlag>,
        sc::custom_reaction<EvGetSwClusterInfo>,
        sc::custom_reaction<EvGetSwProcessProgress>,
        sc::custom_reaction<EvGetSwTransferToUCMMasterProgress>,
        sc::custom_reaction<EvVehicleCheck> >;

    sc::result react(const EvGetSwClusterInfo& event)
    {
        // it is a duplicated event, coming initially from IdleState, see the following link for details:
        // https://stackoverflow.com/questions/6968841/boost-statechart-pass-arguments-with-transition/9943498#9943498
        context<VpmStateMachine>().ComputeUpdates(std::move(*event.promisePtr_));
        return transit<IdleState>();
    }

    sc::result react(const EvGetSwProcessProgress& event)
    {
        context<VpmStateMachine>().finishGetSwProcessProgress(  //
            event.callId_,
            255);
        return discard_event();
    }

    sc::result react(const EvGetSwTransferToUCMMasterProgress& event)
    {
        context<VpmStateMachine>().finishGetSwTransferToUCMMasterProgress(  //
            event.callId_,
            255);
        return discard_event();
    }

    /// @uptrace{SWS_VUCM_01274, 5639894ee857e26ef20332fa016cc442d3c7ed33}
    sc::result react(const EvCancelCampaignFlag& event)
    {
        event.promisePtr_->SetError(VUcmErrc::kOperationNotPermitted);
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

#endif  // ARA_UCM_VPKGMGR_FSM_STATE_SYNCING_
