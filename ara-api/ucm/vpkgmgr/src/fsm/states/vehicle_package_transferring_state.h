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

#ifndef ARA_UCM_VPKGMGR_FSM_STATE_VEHICLEPACKAGETRANSFERRING_
#define ARA_UCM_VPKGMGR_FSM_STATE_VEHICLEPACKAGETRANSFERRING_

#include "fsm/vpm_state_machine.h"
#include "calls.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

struct SoftwarePackageTransferringState;
struct CancellingState;

struct VehiclePackageTransferringState : sc::state<VehiclePackageTransferringState, VpmStateMachine>
{
    ara::core::String label_{"kVehiclePackageTransferring"};

    VehiclePackageTransferringState(my_context ctx)
        : my_base(ctx)
    {
        context<VpmStateMachine>().log_.LogInfo()
            << wrapped(context<VpmStateMachine>().currentStateString_) << "->" << label_;
        context<VpmStateMachine>().currentStateString_ = label_;

        /// @uptrace{SWS_VUCM_01221, 27f70c49238ed56f7b523c91b9cf1a8e635bb33e}
        context<VpmStateMachine>().SwitchTo(
            CampaignStateType::kVehiclePackageTransferring, TransferStateType::kTransferring);
        context<VpmStateMachine>().FlushPreviousCampaignValues();
    }

    using reactions = boost::mpl::list<sc::transition<EvTransferData, VehiclePackageTransferringState>,
        sc::transition<EvDeleteTransfer, IdleState>,
        sc::transition<EvCancelCampaign, CancellingState>,
        sc::custom_reaction<EvCancelCampaignFlag>,
        sc::custom_reaction<EvTransferExit>,
        sc::custom_reaction<EvGetSwProcessProgress>,
        sc::custom_reaction<EvGetSwTransferToUCMMasterProgress>,
        sc::custom_reaction<EvVehicleCheck> >;

    sc::result react(const EvTransferExit&)
    {
        auto& approvalProvider = context<VpmStateMachine>().owner_;

        const bool approvalDoesNotBlock
            = approvalProvider.NoApprovalNeeded("TRANSFER") || approvalProvider.GetApproval("transferring");

        if (context<VpmStateMachine>().GetCancellingFlag()) {
            return discard_event();
        }

        if (!context<VpmStateMachine>().IsVehiclePackageManifestValid()
            || !context<VpmStateMachine>().IsDependenciesValid() || !context<VpmStateMachine>().IsEnoughResources()
            || !approvalDoesNotBlock) {
            return transit<IdleState>();
        }
        return transit<SoftwarePackageTransferringState>();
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

    sc::result react(const EvCancelCampaignFlag& event)
    {
        context<VpmStateMachine>().SetCancellingFlag(std::move(*event.promisePtr_));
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

#endif  // ARA_UCM_VPKGMGR_FSM_STATE_VEHICLEPACKAGETRANSFERRING_
