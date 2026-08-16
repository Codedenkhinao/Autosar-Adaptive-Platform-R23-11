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

#ifndef ARA_UCM_VPKGMGR_FSM_STATE_SOFTWAREPACKAGETRANSFERRING_
#define ARA_UCM_VPKGMGR_FSM_STATE_SOFTWAREPACKAGETRANSFERRING_

#include "fsm/vpm_state_machine.h"
#include "calls.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

struct ProcessingState;
struct CancellingState;

struct SoftwarePackageTransferringState : sc::state<SoftwarePackageTransferringState, VpmStateMachine>
{
    ara::core::String label_{"kSoftwarePackage_Transferring"};

    SoftwarePackageTransferringState(my_context ctx)
        : my_base(ctx)
    {
        context<VpmStateMachine>().log_.LogInfo()
            << wrapped(context<VpmStateMachine>().currentStateString_) << "->" << label_;
        context<VpmStateMachine>().currentStateString_ = label_;

        /// @uptrace{SWS_VUCM_01222, 9d44016b7b909a19b57fd51418b68d1f09def75a}
        context<VpmStateMachine>().SwitchTo(CampaignStateType::kSoftwarePackage_Transferring);
    }

    /// @uptrace{SWS_VUCM_01227, 1d0d0080f31f1f961cc05850a2a52837f461744e}
    using reactions = boost::mpl::list<sc::transition<EvTransferData, SoftwarePackageTransferringState>,
        sc::transition<EvCancelCampaign, CancellingState>,
        sc::custom_reaction<EvCancelCampaignFlag>,
        sc::custom_reaction<EvInternalDataChange>,
        sc::custom_reaction<EvGetSwProcessProgress>,
        sc::custom_reaction<EvGetSwTransferToUCMMasterProgress>,
        sc::custom_reaction<EvVehicleCheck> >;

    sc::result react(const EvInternalDataChange&)
    {
        if (context<VpmStateMachine>().IsTransferringError()) {
            return transit<IdleState>();
        }

        auto& approvalProvider = context<VpmStateMachine>().owner_;

        const bool approvalDoesNotBlock
            = approvalProvider.NoApprovalNeeded("PROCESS") || approvalProvider.GetApproval("processing");

        const bool transferProcessDoesNotBlock = context<VpmStateMachine>().IsProcessingStarted()
            || context<VpmStateMachine>().IsAllSoftwarePackageStatesTransferred()
            || context<VpmStateMachine>().IsProcessingStream();

        if (approvalDoesNotBlock && transferProcessDoesNotBlock) {
            return transit<ProcessingState>();
        }
        return discard_event();
    }

    sc::result react(const EvGetSwProcessProgress& event)
    {
        context<VpmStateMachine>().finishGetSwProcessProgress(  //
            event.callId_,
            0);
        return discard_event();
    }

    sc::result react(const EvGetSwTransferToUCMMasterProgress& event)
    {
        context<VpmStateMachine>().finishGetSwTransferToUCMMasterProgress(  //
            event.callId_,
            0);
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

#endif  // ARA_UCM_VPKGMGR_FSM_STATE_SOFTWAREPACKAGETRANSFERRING_
