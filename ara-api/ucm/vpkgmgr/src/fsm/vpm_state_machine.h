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

#ifndef ARA_UCM_VPKGMGR_FSM_STATEMACHINE_
#define ARA_UCM_VPKGMGR_FSM_STATEMACHINE_

#include <memory>
#include <cassert>
#include <thread>

#include "boost/statechart/state_machine.hpp"
#include "boost/statechart/state.hpp"
#include "boost/statechart/transition.hpp"
#include "boost/statechart/custom_reaction.hpp"
#include "boost/mpl/list.hpp"

#include "subordinates.h"
#include "storage/ucm_master_database.h"
#include "ara/vucm/vehiclepackagemanagement_common.h"

#include "calls.h"
namespace ara
{
namespace log
{
class Logger;
}
namespace vucm
{
namespace vpkgmgr
{

namespace sc = boost::statechart;

// forward declared
struct IdleState;

// Finite State Machine, see Fig. 7.7 in SWS for details

struct VpmStateMachine : sc::state_machine<VpmStateMachine, IdleState>  // IdleState is entry point
{
    // Communication with UCM subordinates
    /// @uptrace{SWS_VUCM_01212, dd7f895c0893f90cbe025d87afb8cbf9368c62f4}
    /// @uptrace{SWS_VUCM_01240, e1819e4ae1d01c5b737d30c93d8c5ce1b0876cd7}
    void Activate()
    { }
    /// @uptrace{SWS_VUCM_01209, 7855e79e90caf5899a9684cb9d91f6b70ac15ff8}
    void ProcessSwPackage()
    { }
    void RollBack()
    { }
    /// @uptrace{SWS_VUCM_01207, 15407d225fac416a09a4e384c9677e10ed1b4bbf} // Transfer[Start/Data/Exit]
    /// @uptrace{SWS_VUCM_00210, 03960071ab18ca6437c6af2b085acda0cc10290f}
    void TransferExit()
    { }

    // Incoming calls from the VPM
    void ComputeUpdates(ara::core::Promise<ara::vucm::VehiclePackageManagement::GetSwClusterInfoOutput> promise)
    {
        // unique_ptr is checked once in constructor
        subordinates_->GetUcmSubsInfo();
        subordinates_->GetSwClusterInfo(std::move(promise));
    }

    // GetSwProcessProgress
    uint8_t RetrieveProcessProgress(void)
    {
        return 100u - ((100u * owner_.swpToProcessCounter_) / owner_.totalSwpToProcessCounter_);
    }

    void finishGetSwProcessProgress(CallId callId, uint8_t value)
    {
        GetSwProcessProgressOutput out;
        out.progress = value;

        const bool promiseIsFound = calls::vda::GetSwProcessProgress::finalizeWithSuccess(callId, out);
        ara::core::String details = calls::getText(callId);
        if (promiseIsFound) {
            context<VpmStateMachine>().log_.LogDebug() << details << "returns" << out.progress;
        } else {
            context<VpmStateMachine>().log_.LogError() << details << "failed, because promise is not available";
        }
        calls::removeText(callId);
    }

    // GetSwTransferToUCMMasterProgress
    uint8_t RetrieveTransferProgress(void)
    {
        return 100u
            - ((100u * owner_.swpToTransferToSubordinateCounter_) / owner_.totalSwpToTransferToSubordinateCounter_);
    }

    void finishGetSwTransferToUCMMasterProgress(CallId callId, uint8_t value)
    {
        GetSwTransferToUCMMasterProgressOutput out;
        out.progress = value;

        const bool promiseIsFound = calls::vda::GetSwTransferToUCMMasterProgress::finalizeWithSuccess(callId, out);
        ara::core::String details = calls::getText(callId);
        if (promiseIsFound) {
            context<VpmStateMachine>().log_.LogDebug() << details << "returns" << out.progress;
        } else {
            context<VpmStateMachine>().log_.LogError() << details << "failed, because promise is not available";
        }
        calls::removeText(callId);
    }

    void SetCancellingFlag(ara::core::Future<void>::PromiseType promise)
    {
        context<VpmStateMachine>().log_.LogInfo() << "Cancel Campaign flag setting";

        // Swithc flag
        if (owner_.cancelledCampaignFlag_) {
            context<VpmStateMachine>().log_.LogInfo() << "A Cancel Campaign request is already ongoing";
            promise.SetError(VUcmErrc::kOperationNotPermitted);
            return;
        }

        owner_.cancelledCampaignFlag_ = true;
        promise.set_value();
    }

    void UnsetCancellingFlag()
    {
        if (owner_.cancelledCampaignFlag_) {
            owner_.cancelledCampaignFlag_ = false;
            context<VpmStateMachine>().log_.LogInfo() << "Reset CancelCampaign request flag";
        }
    }

    bool GetCancellingFlag()
    {
        return owner_.cancelledCampaignFlag_;
    }

    /// @uptrace{SWS_VUCM_01207, 15407d225fac416a09a4e384c9677e10ed1b4bbf}
    void DistributeSoftwarePackages()
    { }
    void DriverNotification()
    { }
    /// @uptrace{SWS_VUCM_01209, 7855e79e90caf5899a9684cb9d91f6b70ac15ff8}
    void ProcessingSoftwarePackages()
    { }

    void SafetyConditionsSetting()
    { }
    /// @uptrace{SWS_VUCM_01220, 65be82c8cc82ed0cfd77c1b535ac62439558ec7f}
    void VehiclePackageReceiving()
    { }
    /// @uptrace{SWS_VUCM_01240, e1819e4ae1d01c5b737d30c93d8c5ce1b0876cd7}
    void VehicleSanityCheck()
    { }

    void Cancelling(ara::core::String prefix)
    {
        log_.LogDebug() << wrapped(prefix) + "Stub for \"Cancelling\"";
    }

    bool StorageCleanup()
    {
        return owner_.DeleteAllTransfers();
    }
    /// @uptrace{SWS_VUCM_01205}
    void SwitchTo(CampaignStateType newCampaignState)
    {
        owner_.CampaignStateFieldTransition(newCampaignState);
    }
    /// @uptrace{SWS_VUCM_01205}
    void SwitchTo(CampaignStateType newCampaignState, TransferStateType newTransferState)
    {
        owner_.CampaignStateFieldTransition(newCampaignState);
        owner_.TransferStateFieldTransition(newTransferState);
    }

    // Predicates
    /// @uptrace{SWS_VUCM_01242, 41b24e89bdf58f424a6b6dcbc14d1a7885784bd8}
    /// @uptrace{SWS_VUCM_01243, 6cf5145a599d701ca6336ae44fb04f531f0b4a2e}
    bool IsAllCurrentStatusIdle() const
    {
        return (subordinates_->IsAllCurrentStatusIdle());
    }
    /// @uptrace{SWS_VUCM_01234, 6b41fab02652f7e2641d9730881daf0cefce03d4}
    bool IsAllCurrentStatusReady() const
    {
        return (subordinates_->IsAllCurrentStatusReady());
    }
    bool IsAllCurrentStatusActivated() const
    {
        return (subordinates_->IsAllCurrentStatusActivated());
    }
    /// @uptrace{SWS_VUCM_01234, 6b41fab02652f7e2641d9730881daf0cefce03d4}
    bool IsAllSoftwarePackageStatesProcessed() const
    {
        return (owner_.swpToProcessCounter_ == 0);
    }

    /// @uptrace{SWS_VUCM_01228, ec62da030e1ce617259df601fb85732376fa773f}
    bool IsProcessingStarted() const
    {
        return owner_.IsProcessingStarted();
    }

    /// @uptrace{SWS_VUCM_01214}
    bool IsCampaignSuccess() const
    {
        return true;
    }

    /// @uptrace{SWS_VUCM_01209, 7855e79e90caf5899a9684cb9d91f6b70ac15ff8}
    /// @uptrace{SWS_VUCM_01212, dd7f895c0893f90cbe025d87afb8cbf9368c62f4}
    bool IsCurrentStatusReady() const
    {
        return true;
    }
    /// @uptrace{SWS_VUCM_01222, 9d44016b7b909a19b57fd51418b68d1f09def75a}
    bool IsDependenciesValid() const
    {
        return true;
    }

    bool Timeout() const
    {
        std::this_thread::sleep_for(kItmGeneralTimeout);
        return true;
    }

    /// @uptrace{SWS_VUCM_01222, 9d44016b7b909a19b57fd51418b68d1f09def75a}
    bool IsEnoughResources() const
    {
        return true;
    }
    /// @uptrace{SWS_VUCM_01109}
    bool IsSafeToUpdate() const
    {
        return true;
    }
    /// @uptrace{SWS_VUCM_01229}
    bool IsSafetyConditionsRequired() const
    {
        return true;
    }
    /// @uptrace{SWS_VUCM_01219, 95cf9241a31f3addb63a635758a3f2e27f17d789}
    bool IsSyncingDone() const
    {
        return true;
    }
    /// @uptrace{SWS_VUCM_01220, 65be82c8cc82ed0cfd77c1b535ac62439558ec7f}
    /// @uptrace{SWS_VUCM_01222, 9d44016b7b909a19b57fd51418b68d1f09def75a}
    bool IsVehiclePackageManifestValid() const
    {
        return true;
    }
    /// @uptrace{SWS_VUCM_01214}
    bool IsVehicleChecksFailing() const
    {
        return owner_.IsVehicleChecksFailing();
    }
    /// @uptrace{SWS_VUCM_01228, ec62da030e1ce617259df601fb85732376fa773f}
    bool IsAllSoftwarePackageStatesTransferred() const
    {
        return (owner_.swpToTransferToSubordinateCounter_ == 0 ? true : false);
    }
    bool IsProcessingStream() const
    {
        return true;
    }

    bool IsTransferringError() const
    {
        return owner_.transferringError_;
    }

    bool IsProcessingError() const
    {
        return owner_.processingError_;
    }

    bool IsActivationError() const
    {
        const bool activationError = subordinates_->IsAnyRollback() || owner_.activatingError_;
        return (activationError);
    }

    void TakeCampaignResolutionTimeStamp() const
    {
        if (owner_.newCampaign_) {
            using namespace std::chrono;
            owner_.campaignSnapshot_.campaignResolutionTime
                = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
            log_.LogDebug() << "The campaign has finished at:"
                            << unsigned(owner_.campaignSnapshot_.campaignResolutionTime);
            return;
        }
        // case where VPM enters Idle from Syncing state
        return;
    }

    /// TODO: This might be related to AR-111662 and AR-116516
    /// @uptrace{SWS_VUCM_01248, 9270d4f5c3c8a75c5733c1fa690f953c13c0a955}
    void PersistHistoryOfThisCampaign() const
    {
        if (!owner_.newCampaign_) {
            // case where VPM enters Idle from Syncing state
            log_.LogDebug() << logPrefix_ << "nothing to persist as the campaign has not been started yet";
            return;
        }

        // saves campaign history to persistent memory
        const CampaignHistoryVectorType campaignHistoryCurrentSnapshot
            = owner_
                  .GetCampaignHistory(
                      owner_.campaignSnapshot_.campaignStartTime, owner_.campaignSnapshot_.campaignResolutionTime)
                  .GetResult()
                  .Value()
                  .campaignHistory;
        const VpmDatabase vpmDtb(vpmHistoryFile_, owner_.fs_);

        if (vpmDtb.SaveLastSnapshot(campaignHistoryCurrentSnapshot)) {
            log_.LogDebug() << logPrefix_ << "the history of this campaign has been persisted successfully";
        } else {
            log_.LogDebug() << logPrefix_ << "the history of this campaign could not be persisted";
        }

        owner_.newCampaign_ = false;
        return;
    }

    void SetCampaignResolution(UCMMasterResolutionType resolution) const
    {
        owner_.campaignSnapshot_.campaignResolution.push_back(resolution);
        return;
    }

    void FlushPreviousCampaignValues() const
    {
        if (owner_.newCampaign_ == false) {
            log_.LogDebug() << logPrefix_ << "Flushing previous campaign values.";
            owner_.newCampaign_ = true;
        }
        return;
    }

    VpmStateMachine() = delete;
    VpmStateMachine(VehiclePackageManagerImpl& owner,  //
        ara::core::String const& logPrefix,
        log::Logger& log,
        bool itm)
        : owner_{owner}
        , logPrefix_{logPrefix}  // , log_{log}
        , itm_{itm}
        , subordinates_{std::make_unique<Subordinates>(*this, logPrefix + " Subordinates:", log)}
    {
        assert(subordinates_);
    }
    // for testing purpose
    VpmStateMachine(VehiclePackageManagerImpl& owner,
        ara::core::String const& logPrefix,
        log::Logger& log,
        std::unique_ptr<Subordinates> subMock)
        : owner_{owner}
        , logPrefix_{logPrefix}  // , log_{log}
        , subordinates_{std::move(subMock)}
    {
        static_cast<void>(log);
    }

    void SetSubordinates(std::unique_ptr<Subordinates> subordinates)
    {
        subordinates_ = std::move(subordinates);
    }

    VpmStateMachine(const VpmStateMachine&) = delete;
    VpmStateMachine& operator=(const VpmStateMachine&) = delete;

    VpmStateMachine(VpmStateMachine&&) = delete;
    VpmStateMachine& operator=(VpmStateMachine&&) = delete;

    ~VpmStateMachine() = default;

    /// @brief Allow fsm instance to access members of vpm_impl instance
    VehiclePackageManagerImpl& owner_;

    ara::core::String currentStateString_{"undefined"};

    /// @brief Logger for logging errors
    ara::core::String const logPrefix_;
    log::Logger& log_ = ara::log::CreateLogger("FSM", "Final state machine", ara::log::LogLevel::kVerbose);

    /// @brief Stores Itm Mode switch
    bool itm_;

    /// @brief The UCM subordinates of the campaign
    std::unique_ptr<Subordinates> subordinates_;

    /// @brief The file where applications stores the VPM history
    const ara::core::String vpmHistoryFile_{"/sysroot/var/lib/apd_ucm/UCM_MASTER_HISTORY.json"};

    const std::chrono::seconds kItmGeneralTimeout = std::chrono::seconds(10);
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_FSM_STATEMACHINE_
