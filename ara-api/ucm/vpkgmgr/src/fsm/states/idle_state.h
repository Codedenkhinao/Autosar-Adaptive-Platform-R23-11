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

#ifndef ARA_UCM_VPKGMGR_FSM_STATE_IDLE_
#define ARA_UCM_VPKGMGR_FSM_STATE_IDLE_

#include "fsm/vpm_state_machine.h"
#include "fsm/vpm_fsm_events.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

struct VehiclePackageTransferringState;
struct SyncingState;

struct IdleState : sc::state<IdleState, VpmStateMachine>
{
    ara::core::String label_{"kIdle"};

    IdleState(my_context ctx)
        : my_base(ctx)
    {
        context<VpmStateMachine>().log_.LogInfo()
            << wrapped(context<VpmStateMachine>().currentStateString_) << "->" << label_;
        context<VpmStateMachine>().currentStateString_ = label_;

        /// @uptrace{SWS_VUCM_01219, 95cf9241a31f3addb63a635758a3f2e27f17d789}
        /// @uptrace{SWS_VUCM_01242, 41b24e89bdf58f424a6b6dcbc14d1a7885784bd8}
        context<VpmStateMachine>().SwitchTo(CampaignStateType::kIdle, TransferStateType::kIdle);
        context<VpmStateMachine>().TakeCampaignResolutionTimeStamp();
        context<VpmStateMachine>().PersistHistoryOfThisCampaign();
        context<VpmStateMachine>().UnsetCancellingFlag();
    }

    using reactions = boost::mpl::list<sc::transition<EvSwPackageInventory, SyncingState>,
        sc::transition<EvTransferVehiclePackage, VehiclePackageTransferringState>,
        sc::custom_reaction<EvCancelCampaignFlag>,
        sc::custom_reaction<EvGetSwClusterInfo>,
        sc::custom_reaction<EvGetSwProcessProgress>,
        sc::custom_reaction<EvGetSwTransferToUCMMasterProgress>,
        sc::custom_reaction<EvVehicleCheck> >;

    sc::result react(const EvGetSwClusterInfo& event)
    {
        // // this event is duplicated (sent once again) to make its data visible in Syncing state,
        // // see the following link for details:
        // //
        // https://stackoverflow.com/questions/6968841/boost-statechart-pass-arguments-with-transition/9943498#9943498
        post_event(event);
        context<VpmStateMachine>().log_.LogInfo() << wrapped(label_) << "-> kSyncing";
        return transit<SyncingState>();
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

#endif  // ARA_UCM_VPKGMGR_FSM_STATE_IDLE_
