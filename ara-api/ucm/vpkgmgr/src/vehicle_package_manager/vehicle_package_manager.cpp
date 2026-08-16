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

#include "vehicle_package_manager.h"
#include "vehicle_package_manager_impl.h"
#include "vehicle_package_parser.h"
#include <algorithm>
#include <vector>
#include "ara/core/string.h"
#include <boost/algorithm/string.hpp>
// FSM and its parts:
#include "fsm/vpm_state_machine.h"  // VpmStateMachine
#include "fsm/vpm_fsm_events.h"  // EvGetSwClusterInfo
#include <chrono>
// ara generated
#include "ara/vucm/impl_type_campaignhistorytype.h"

#include "calls.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

using ara::ucm::proxy::PackageManagementProxy;
using Skeleton = ara::vucm::skeleton::VehiclePackageManagementSkeleton;
using SwClusterInfoVectorType = ara::core::Vector<::ara::ucm::SwClusterInfoType>;
using ara::ucm::SwClusterInfoType;
using ara::ucm::SwNameVersionType;
using SwNameVersionVectorType = ara::core::Vector<SwNameVersionType>;

ara::core::Future<void> VehiclePackageManager::AllowCampaign()
{
    log_.LogDebug() << "received AllowCampaign() [not implemented]";
    return {};
}

ara::core::Future<Skeleton::SwPackageInventoryOutput> VehiclePackageManager::SwPackageInventory(
    const ::ara::vucm::SwNameVersionVectorType& AvailableSoftwarePackages)
{
    ara::core::String requestData;
    for (auto const& item : AvailableSoftwarePackages) {
        requestData += "{" + item.name + ":" + item.version + "}";
    }
    log_.LogDebug() << "received SwPackageInventory(" << requestData << ")";

    ara::core::Promise<SwPackageInventoryOutput> promise;
    SwPackageInventoryOutput out;

    // go to VPM Syncing as per SWS_UCM_01218
    impl_->fsm_->process_event(EvSwPackageInventory());
    log_.LogDebug() << "calling its own GetSwClusterInfo()";
    const auto swInfos = GetSwClusterInfo().GetResult().Value().swInfo;

    for (auto const& availableSwPackage : AvailableSoftwarePackages) {
        // TBD: only simple <major>.<minor>.<patch> pattern can be compared. should be improved
        if (std::find_if(swInfos.begin(),
                swInfos.end(),
                [&out, availableSwPackage, swInfos](const SwClusterInfoType& swInfo) {
                    ara::core::Vector<ara::core::String> currentVer, availVar;
                    boost::split(currentVer, swInfo.version, boost::is_any_of("."));
                    boost::split(availVar, availableSwPackage.version, boost::is_any_of("."));
                    const bool result = std::lexicographical_compare(
                        currentVer.begin(), currentVer.end(), availVar.begin(), availVar.end());
                    return ((swInfo.name == availableSwPackage.name) && (result == true));
                })
            != swInfos.end()) {
            out.requiredSoftwarePackages.emplace_back(availableSwPackage);
        }
    }
    promise.set_value(out);
    // go to VPM Idle as per SWS_UCM_01219
    impl_->fsm_->process_event(EvSyncingDone());
    return promise.get_future();
}

ara::core::Future<Skeleton::GetSwClusterInfoOutput> VehiclePackageManager::GetSwClusterInfo()
{
    log_.LogDebug() << "received GetSwClusterInfo()";
    ara::core::Promise<GetSwClusterInfoOutput> promise;
    auto future = promise.get_future();

    impl_->GetSwClusterInfo(std::move(promise));

    return future;
}

ara::core::Future<Skeleton::GetVehicleUCMInfoOutput> VehiclePackageManager::GetVehicleUCMInfo()
{
    log_.LogDebug() << "received GetVehicleUCMInfo()";
    ara::core::Promise<GetVehicleUCMInfoOutput> promise;
    auto future = promise.get_future();

    // TODO: implement
    return future;
}

ara::core::Future<Skeleton::GetSwPackagesOutput> VehiclePackageManager::GetSwPackages()
{
    log_.LogDebug() << "received GetSwPackages()";
    ara::core::Promise<GetSwPackagesOutput> promise;
    GetSwPackagesOutput out;
    out.packages = impl_->GetSwPackages();
    promise.set_value(out);
    return promise.get_future();
}

ara::core::Future<Skeleton::TransferStartOutput> VehiclePackageManager::TransferStart(
    const SwNameType& SoftwarePackageName)
{
    log_.LogDebug() << "received TransferStart(" << SoftwarePackageName << ")";
    return impl_->TransferStart(SoftwarePackageName);
}

ara::core::Future<Skeleton::TransferVehiclePackageOutput> VehiclePackageManager::TransferVehiclePackage(
    const std::uint64_t& size)
{
    // reset fields for new campaign and set starting time
    impl_->campaignSnapshot_.campaignResolution.clear();
    impl_->campaignSnapshot_.UCMStepError.clear();
    impl_->campaignSnapshot_.campaignResolutionTime = 0;
    impl_->campaignSnapshot_.driverNotified = false;

    using namespace std::chrono;
    auto startTime = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
    impl_->campaignSnapshot_.campaignStartTime = startTime;
    log_.LogDebug() << "The campaign has started at:" << unsigned(impl_->campaignSnapshot_.campaignStartTime);
    // will switch VPM state like: IDLE -> SYNCING -> IDLE
    log_.LogDebug() << "received TransferVehiclePackage(" << size << ")";
    return impl_->TransferVehiclePackage(size);
}

// Complete campaign
/*
@startuml
    note right OTAC: Before each step check if state is CampaignStateType::kCancelling.\
    If so, then stop the execution
    note right OTAC: If any call to the UCM Sub fails, cancel the campaign
    note right OTAC: if any transfer from the client provides wrong data, cancel the campaign

    == receive vehicle package ==

    OTAC->VPM:TransferVehiclePackage
    activate VPM
    create control Campaign
    VPM->Campaign:start the campaign
    return
    activate Campaign

    Campaign->VPM:switch
    note left: kTransferring
    Campaign->VDI:switch
    note left: kVehiclePackage_Transferring

    OTAC->VPM:TransferData
    note right: maybe many times

    opt#pink
        OTAC->VPM:deleteTransfer
        activate VPM
        VPM->Campaign:stop the campaign
        return
    end

    OTAC->VPM:TransferExit
    activate VPM

    == unzip vehicle package ==

    opt#pink
        note over Campaign:check the package\nand in case of any error\nstop the Campaign
    end

    VPM->Campaign:create the campaign structure\nfrom the vehicle package manifest\nand provide it to the Campaign
    return
    deactivate VPM

    == transfer of software packages ==

    opt #lightgreen If *transfer-approval* is needed
        Campaign->VDI:ApprovalRequired=true
        note left:request
        alt
            VDI->Campaign:DriverApproval(true)
            note left:response
            note over Campaign:continue
        else #pink
            VDI->Campaign:DriverApproval(false)
            note over Campaign:stop the campaign
        end
    end

    Campaign->VDI:switch
    note left: kSoftwarePackage_Transferring

    loop over rolloutQualification
        par#yellow over ucmProcessing
            loop over softwarePackageStep
                opt If in *current-SoftwarePackageStep* the transfer is needed:

                    Campaign->VPM:set RequestedPackage
                    note left: request

                    OTAC->VPM:transferStart(requested package)
                    note left: response
                    OTAC->VPM:transferData
                    note right: maybe many times
                    OTAC->VPM:transferExit

                    Campaign->UCMSubs: transferStart
                    Campaign->UCMSubs: transferData
                    note left: maybe many times
                    Campaign->UCMSubs: transferExit
                end

                == processing ==

                opt if in *current-SoftwarePackageStep* the processing is needed
                    opt #lightgreen If *processing-approval* is needed\nand was never given
                        Campaign->VDI: ApprovalRequired=true
                        note left:request
                        alt
                            VDI->Campaign:DriverApproval(true)
                            note left:response
                            note over Campaign:continue
                        else #pink
                            VDI->Campaign:DriverApproval(false)
                            note over Campaign:stop the campaign
                        end
                    end
                    opt if this was not done yet
                        Campaign->VDI:switch
                        note left: kProcessing
                        Campaign->VPM: switch
                        note left:kUpdating
                    end
                    Campaign->UCMSubs: Process(current-id)
                end
            end
        end
    end

    Campaign<->UCMSubs:wait for kReady for\nevery relevant UCMSub
    Campaign->UCMSubs:check that all *packages*\nare kProcessed\n(this is questionable!!!)

    == activation ==

    opt #lightgreen if *activation-approval* is needed
        Campaign->VDI: ApprovalRequired=true
        note left:request

        alt
            VDI->Campaign:DriverApproval(true)
            note left:response
            note over Campaign:continue
        else #pink
            VDI->Campaign:DriverApproval(false)
            note over Campaign:stop the campaign
        end
    end
    loop for every relevant *UCMSub*
        Campaign->UCMSubs:Activate()
    end
    Campaign<->UCMSubs:wait for kActivated for\nevery relevant UCMSub

    note over Campaign: Vehicle sanity check

    loop for every relevant *UCMSub*
        Campaign->UCMSubs:Finish()
    end

    Campaign<->UCMSubs:wait for kIdle for\nevery relevant UCMSub
    note over Campaign: end of campaign

@enduml
*/

// The very minimal campaign with transfer and processing (no approvals etc.)
/*
@startuml
    OTAC->VPM:transfer the vehicle package
    activate VPM
    create control Campaign
    VPM->Campaign:start the campaign
    activate Campaign
    VPM-->OTAC
    deactivate VPM

    deactivate VPM

    loop over rolloutQualification / ucmProcessing / softwarePackageStep
        Campaign->VPM:set RequestedPackage
        activate VPM
        VPM->OTAC
        deactivate VPM

        OTAC->VPM:requested software package
        activate VPM
        VPM->Campaign
        deactivate VPM

        Campaign->UCMSubs: transfer software package

        Campaign->UCMSubs: Process(current-id)
        note left:optional
    end

    Campaign<-o UCMSubs:CurrentStatus=kReady
    Campaign<-o UCMSubs:*packages* are kProcessed

    Campaign->UCMSubs:Activate()
    UCMSubs o->Campaign:CurrentStatus=kActivated

    note over Campaign: Vehicle sanity check

    Campaign->UCMSubs:Finish()

    UCMSubs->Campaign:CurrentStatus=kIdle
@enduml
*/

void VehiclePackageManager::RunCampaign(ara::core::Future<void>::PromiseType promise, const TransferIdType& id)
{
	impl_->allSwpsReceived_ = false;
    const auto transferExitReturn = impl_->TransferExit(id).GetResult();

    /// TODO: Here, before setting the RequestedPackage field to get SWP from OTA Client,
    /// UCM Master shall normally check whether Safety Policy and Driver Approval are OK

    /// Before returning VehiclePackage.TransferExit() call, UCM Master shall update its RequestedPackage
    /// field so that OTA Client might react accordingly by sending the corresponding Software Packages
    if (!transferExitReturn) {
        // Campaign Aborted
        promise.SetError(transferExitReturn.Error());
        return;
    }

    if (!impl_->allSwpsReceived_) {
        // update the field so that OTA Client can request the needed packages
        log_.LogInfo() << "Requesting Software packages";
        // Remove from the list after request
        for (auto it = impl_->listOfSwpToBeTransferred_.begin(); it != impl_->listOfSwpToBeTransferred_.end();) {
            RequestedPackage.Update(*it);
            it = impl_->listOfSwpToBeTransferred_.erase(it);
        }
        promise.set_value();
        return;
    }
    // All Software Packages have been received by VPM
    log_.LogInfo() << "Starting campaign.";
    std::thread campaignStepsThread(&VehiclePackageManagerImpl::StartUpdateCampaign, &(*impl_));
    if (impl_->fsm_) {
        std::unique_lock<std::mutex> uniLck(impl_->masterSubsSyncElements_.swpTransferProcessMutex_);
        impl_->masterSubsSyncElements_.swpTransferProcessCond_.wait(uniLck, [this] {
            impl_->fsm_->process_event(EvInternalDataChange());
            return (impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kProcessing)
                || impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kIdle));
        });
    }
    // this will wait until all UCM subs are Ready (swp process is done)
    // and then go to VPM Activating state as per SWS_UCM_01234 or kCancelling as per SWS_UCM_01236
    if (impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kProcessing)) {
        std::unique_lock<std::mutex> uniLck(impl_->masterSubsSyncElements_.swpTransferProcessMutex_);
        impl_->masterSubsSyncElements_.swpTransferProcessCond_.wait(uniLck, [this] {
            impl_->fsm_->process_event(EvInternalDataChange());
            return (impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kActivating)
                || impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kCancelling));
        });
    }
    if (impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kActivating)) {
        // notify activation step that VPM Activating state has been reached
        impl_->masterSubsSyncElements_.fsmActivatingCond_.notify_all();
        // this will wait until all UCM subs are in Activated state or an activation failure occurs
        {
            std::unique_lock<std::mutex> uLck(impl_->masterSubsSyncElements_.subActivatedMutex_);
            impl_->masterSubsSyncElements_.subActivatedCond_.wait(uLck, [this] {
                impl_->fsm_->process_event(EvInternalDataChange());
                return (impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kVehicleChecking)
                    || impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kCancelling));
            });
        }
    }
    // If one sub doesn't go to Activated but Rollback, we have to Rollback all of them
    if (impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kVehicleChecking)) {
        // notify UCM step that VehicleChecking state has been reached
        impl_->masterSubsSyncElements_.fsmVehCheckingCond_.notify_all();

        // this will wait until all UCM subs are in Idle or the VehicleChecks failed
        {
            std::unique_lock<std::mutex> uniqLock(impl_->masterSubsSyncElements_.subIdleMutex_);
            impl_->masterSubsSyncElements_.subIdleCond_.wait(uniqLock, [this] {
                return (impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kIdle)
                    || impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kCancelling));
            });
        }
        /// @uptrace{SWS_VUCM_01248, 9270d4f5c3c8a75c5733c1fa690f953c13c0a955}
        impl_->campaignSnapshot_.campaignResolution.push_back(UCMMasterResolutionType::kSuccess);
        log_.LogInfo() << "The current camapign has been completed successfully";
    }
    if (impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kCancelling)) {
        // Campaign failed or cancelled
        /// TODO: Rollback all UCM subordinates
        impl_->campaignSnapshot_.campaignResolution.push_back(UCMMasterResolutionType::kCampaignCancelled);
        // this will wait until all UCM subs are in Idle and then go to VPM Idle state as per SWS_UCM_01243
        std::unique_lock<std::mutex> uniqLock(impl_->masterSubsSyncElements_.subIdleMutex_);
        impl_->masterSubsSyncElements_.subIdleCond_.wait(uniqLock, [this] {
            impl_->fsm_->process_event(EvInternalDataChange());
            return (impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kIdle));
        });
    }
    if (!impl_->CampaignStateFieldReplicaEqual(CampaignStateType::kIdle)) {
        log_.LogDebug() << "VPM is in a wrong state";
        campaignStepsThread.join();
        promise.SetError(transferExitReturn.Error());
        return;
    }
    campaignStepsThread.join();
    // at this stage, VPM must be in kIdle no matter wich path it took
    // some optional calls
    impl_->fsm_->subordinates_->GetUcmSubsInfo();
    // will switch VPM state like: IDLE -> SYNCING -> IDLE
    GetSwClusterInfo().GetResult().Value().swInfo;
    // after campaign completed,
    // return transfer exit of the last software package to OTA Client
    promise.set_value();
}

ara::core::Future<void> VehiclePackageManager::TransferData(const TransferIdType& id,
    const ByteVectorType& data,
    const std::uint64_t& blockCounter)
{
    log_.LogDebug() << "received TransferData(" + std::to_string(id) + ", [data]," << blockCounter << ")";
    return impl_->TransferData(id, data, blockCounter);
}

ara::core::Future<void> VehiclePackageManager::TransferExit(const TransferIdType& id)
{
    log_.LogDebug() << "received TransferExit(" + std::to_string(id) + ")";
    ara::core::Future<void>::PromiseType promise;
    auto future = promise.get_future();

    std::thread campaign(&VehiclePackageManager::RunCampaign, this, std::move(promise), id);
    campaign.detach();

    return future;
}

ara::core::Future<void> VehiclePackageManager::DeleteTransfer(const TransferIdType& id)
{
    log_.LogDebug() << "received DeleteTransfer(" + std::to_string(id) + ")";
    return impl_->DeleteTransfer(id);
}

ara::core::Future<void> VehiclePackageManager::CancelCampaign(const bool& disableCampaign)
{
    log_.LogDebug() << "received CancelCampaign(" << (disableCampaign ? "true" : "false") << ")";
    static_cast<void>(disableCampaign);
    ara::core::Future<void>::PromiseType promise;
    ara::core::Future<void> future = promise.get_future();

    impl_->CancelCampaign(std::move(promise), disableCampaign);

    return future;
}

ara::core::Future<Skeleton::GetCampaignHistoryOutput> VehiclePackageManager::GetCampaignHistory(
    const std::uint64_t& timestampGE,
    const std::uint64_t& timestampLT)
{
    log_.LogDebug() << "received GetCampaignHistory(" << timestampGE << ".." << timestampLT << ")";
    return impl_->GetCampaignHistory(timestampGE, timestampLT);
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
