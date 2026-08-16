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

#ifndef ARA_UCM_VPKGMGR_FSM_STATE_PROCESSING_
#define ARA_UCM_VPKGMGR_FSM_STATE_PROCESSING_

#include "fsm/vpm_state_machine.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

struct ActivatingState;
struct CancellingState;

struct ProcessingState : sc::state<ProcessingState, VpmStateMachine>
{
    ara::core::String label_{"kProcessing"};

    ProcessingState(my_context ctx)
        : my_base(ctx)
    {
        context<VpmStateMachine>().log_.LogInfo()
            << wrapped(context<VpmStateMachine>().currentStateString_) << "->" << label_;
        context<VpmStateMachine>().currentStateString_ = label_;

        /// @uptrace{SWS_VUCM_01228, ec62da030e1ce617259df601fb85732376fa773f}
        context<VpmStateMachine>().SwitchTo(CampaignStateType::kProcessing, TransferStateType::kUpdating);
        context<VpmStateMachine>().ProcessingSoftwarePackages();
    }

    using reactions = boost::mpl::list<sc::transition<EvCancelCampaign, CancellingState>,
        sc::transition<EvTransferData, ProcessingState>,
        sc::custom_reaction<EvInternalDataChange>,
        sc::custom_reaction<EvGetSwProcessProgress>,
        sc::custom_reaction<EvGetSwTransferToUCMMasterProgress>,
        sc::custom_reaction<EvVehicleCheck> >;

    /// @uptrace{SWS_VUCM_01236, c08f53de98c49e07aaca0fc793d4e0f5d383bb13}
    sc::result react(const EvInternalDataChange&)
    {
        auto& approvalProvider = context<VpmStateMachine>().owner_;

        bool approvalDoesNotBlock
            = approvalProvider.NoApprovalNeeded("ACTIVATE") || approvalProvider.GetApproval("activation");

        if (approvalDoesNotBlock  //
            && context<VpmStateMachine>().IsAllSoftwarePackageStatesProcessed()
            && context<VpmStateMachine>().IsAllCurrentStatusReady()) {
            return transit<ActivatingState>();
        }
        if (context<VpmStateMachine>().IsProcessingError()) {
            return transit<CancellingState>();
        }
        // Below check is mandatory as we can still be transferring SWPs while being in Processing State
        if (context<VpmStateMachine>().IsTransferringError()) {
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

#endif  // ARA_UCM_VPKGMGR_FSM_STATE_PROCESSING_
