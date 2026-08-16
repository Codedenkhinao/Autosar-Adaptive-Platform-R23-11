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

#include "ucm_step.h"
#include <memory>
#include <thread>
#include <sstream>
#include "error_domain_vucm.h"
#include "vehicle_package.h"
#include <boost/variant/get.hpp>
#include "find_service.h"
#include "calls.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

constexpr std::chrono::milliseconds kServiceAvailabilitySleep = std::chrono::milliseconds(200);

void UcmStep::PostTransferStep()
{
    assert(swpToTransferToSubordinateCounter_ > 0);
    --swpToTransferToSubordinateCounter_;
    // trigger for fsm to check whether all SWPs have been transferred
    masterSubsSyncElements_.swpTransferProcessCond_.notify_all();
}

void UcmStep::PostProcessStep(PackageManagementApp<ara::ucm::proxy::PackageManagementProxy>& app)
{
    // wait for UCM subordinate to be in Ready State
    {
        std::unique_lock<std::mutex> uiLck(app.currentStatusMutex_);
        app.cond_.wait(uiLck, [&] {
            log_.LogDebug() << prefix_ << "condition_variable update" << __LINE__;
            return app.IsCorrectStatus(ara::ucm::PackageManagementStatusType::kReady);
        });
    }
    // at this stage, a SWP has finished to be processed by this UCM subordinate
    kProcessingSwitch_ = true;
    assert(swpToProcessCounter_ > 0);
    --swpToProcessCounter_;
    // trigger for fsm to check whether a SWPs has been processed
    masterSubsSyncElements_.swpTransferProcessCond_.notify_all();
}

bool UcmStep::PostActivateStep(PackageManagementApp<ara::ucm::proxy::PackageManagementProxy>& app)
{
    // wait for UCM subordinate to be in Activated State
    {
        std::unique_lock<std::mutex> uLck(app.currentStatusMutex_);
        app.cond_.wait(uLck, [&] {
            log_.LogDebug() << prefix_ << "condition_variable update" << __LINE__;
            return (app.IsCorrectStatus(ara::ucm::PackageManagementStatusType::kActivated)
                || app.IsCorrectStatus(ara::ucm::PackageManagementStatusType::kRolledBack));
        });
    }
    // at this stage, this UCM subordinate either has activated all its SWPs, or is going
    // to rollback after a failure. Trigger for fsm to check whether the Subs are in
    //  Activated or RolledBack state
    masterSubsSyncElements_.subActivatedCond_.notify_one();

    // wait until VPM is in VehicleChecking or Cancelling state
    {
        std::unique_lock<std::mutex> uLock(masterSubsSyncElements_.fsmVehCheckingMutex_);
        masterSubsSyncElements_.fsmVehCheckingCond_.wait(uLock, [&] {
            log_.LogDebug() << prefix_ << "condition_variable update" << __LINE__;
            return (CampaignStateFieldReplicaEqual(CampaignStateType::kVehicleChecking)
                || CampaignStateFieldReplicaEqual(CampaignStateType::kCancelling));
        });
    }
    if (CampaignStateFieldReplicaEqual(CampaignStateType::kCancelling)) {
        {
            if (!app.IsCorrectStatus(ara::ucm::PackageManagementStatusType::kRolledBack)
                && !app.IsCorrectStatus(ara::ucm::PackageManagementStatusType::kRollingBack)) {
                log_.LogDebug() << prefix_ << "calling Rollback on UCM";
                std::unique_lock<std::mutex> uLock(app.currentStatusMutex_);
                if (!app.Rollback()) {
                    log_.LogError() << prefix_ << "Rollback failed";
                    return false;
                }
            }
        }
        // wait for UCM subordinate to be in RolledBack State
        {
            std::unique_lock<std::mutex> uLock(app.currentStatusMutex_);
            app.cond_.wait(uLock, [&] {
                log_.LogDebug() << prefix_ << "condition_variable update" << __LINE__;
                return ((app.IsCorrectStatus(ara::ucm::PackageManagementStatusType::kRolledBack)));
            });
        }
    }

    log_.LogDebug() << prefix_ << "calling finish on UCM";
    if (!app.Finish()) {
        log_.LogError() << prefix_ << "Finish failed";
        return false;
    }
    // wait for UCM subordinate to be in Idle State
    {
        std::unique_lock<std::mutex> unqLock(app.currentStatusMutex_);
        app.cond_.wait(unqLock, [&] {
            log_.LogDebug() << prefix_ << "condition_variable update" << __LINE__;
            return app.IsCorrectStatus(ara::ucm::PackageManagementStatusType::kIdle);
        });
    }
    return true;
}

bool UcmStep::ExecuteActionSteps(PackageManagementApp<ara::ucm::proxy::PackageManagementProxy>& app)
{
    // Parse all Software Package Steps
    for (SwpStep SwpStepObject : swpStepVector_) {
        // Execute all Action Steps from Software Package Steps
        for (auto& ActionStep : SwpStepObject.actionStepVector_) {
            Result<void, ErrorCode> ResultExec;
            if (ActivationStep* activStep = boost::get<ActivationStep>(&ActionStep)) {
                ResultExec = activStep->Execute(ucmIdentifier_,
                    app,
                    masterSubsSyncElements_.fsmActivatingCond_,
                    std::ref(masterSubsSyncElements_.fsmActivatingMutex_),
                    std::ref(masterSubsSyncElements_.campaignStateFieldReplicaMutex_),
                    campaignStateFieldReplica_,
                    prefix_,
                    log_,
                    campaignSnapshot_,
                    activatingError_);
            } else if (ProcessStep* processStep = boost::get<ProcessStep>(&ActionStep)) {
                ResultExec = processStep->Execute(
                    ucmIdentifier_, swpNameToTidForProcess_, app, prefix_, log_, campaignSnapshot_, processingError_);
            } else if (TransferStep* transferStep = boost::get<TransferStep>(&ActionStep)) {
                ResultExec = transferStep->Execute(ucmIdentifier_,
                    swpNameToTidForTransfer_,
                    swpNameToTidForProcess_,
                    app,
                    prefix_,
                    log_,
                    campaignSnapshot_,
                    transferringError_);
            }

            if (!ResultExec.HasValue()) {
                log_.LogError() << prefix_ << "ActionStep failed";
                // wait for UCM subordinate to land properly in Idle State
                {
                    std::unique_lock<std::mutex> uiLck(app.currentStatusMutex_);
                    app.cond_.wait(
                        uiLck, [&] { return app.IsCorrectStatus(ara::ucm::PackageManagementStatusType::kIdle); });
                }
                // notifies VPM main thread
                if (ActionStep.which() == 0) {  // Activation_step
                    masterSubsSyncElements_.subActivatedCond_.notify_one();
                } else {  // Transfer_step or Process_step
                    masterSubsSyncElements_.swpTransferProcessCond_.notify_all();
                }
                return false;
            }

            if (ActionStep.which() == 2) {  // Transfer_step
                PostTransferStep();
            } else if (ActionStep.which() == 1) {  // Process_step
                PostProcessStep(app);
            } else if (ActionStep.which() == 0) {  // Activate_step
                if (!PostActivateStep(app))
                    return false;
            }
        }
        SwpStep::swpStepCount_ -= 1;
    }
    log_.LogInfo() << prefix_ << "all ActionSteps were executed successfully";
    return true;
}

ara::core::Optional<ara::vucm::vpkgmgr::ServiceProxyPtr> UcmStep::FindService()
{
    if (ucmIdentifier_.empty()) {
        log_.LogError() << prefix_ << "no UCM subordinate ID found";
        return {};
    }

    std::mutex& subsMutex = GetSubordinatesAccessMutex();
    subsMutex.lock();
    // can't use lock guards here as we need to unlock in the for loop
    auto foundService = ara::vucm::vpkgmgr::GetPackageManagementServiceUnlocked(ucmIdentifier_);
    uint32_t numberOfCalls = 0;
    uint32_t numberOfCallsToSkip = 1;
    while (!foundService.has_value()) {
        numberOfCalls++;
        if (numberOfCalls >= numberOfCallsToSkip) {
            log_.LogWarn() << prefix_ << "UCM subordinate"
                           << ara::core::String("\"") + ucmIdentifier_ + ara::core::String("\"")  //
                           << "not found after" << numberOfCallsToSkip << "retries";
            numberOfCallsToSkip *= 2;
        }
        // unlock so that the discovery has a chance to modify
        subsMutex.unlock();
        std::this_thread::sleep_for(kServiceAvailabilitySleep);
        subsMutex.lock();
        foundService = ara::vucm::vpkgmgr::GetPackageManagementServiceUnlocked(ucmIdentifier_);
    }
    subsMutex.unlock();

    log_.LogDebug() << prefix_ << "UCM subordinate service found";

    return *foundService;
}

std::unique_ptr<PackageManagementApp<ara::ucm::proxy::PackageManagementProxy>> UcmStep::CreateApp()
{
    auto service = FindService();
    if (!service.has_value()) {
        return nullptr;
    }

    auto app = std::make_unique<PackageManagementApp<PackageManagementProxy>>(
        masterSubsSyncElements_.currentStatusMutex_, currentStatusBuffer_, prefix_);
    log_.LogInfo() << prefix_ << "created PackageManagementApp";

    if (!app->Init(*service)) {
        log_.LogError() << prefix_ << "proxy App failed to initialize";
        campaignSnapshot_.campaignResolution.push_back(UCMMasterResolutionType::kSubordinateNotAvailableOnTheNetwork);
        return nullptr;
    }

    app->SetSubscriptionStateChangeHandler([&](ara::com::SubscriptionState substate) {
        switch (substate) {
        case ara::com::SubscriptionState::kNotSubscribed: {
            log_.LogDebug() << prefix_ << "UCM subordinate not subscribed!";
            break;
        }
        case ara::com::SubscriptionState::kSubscriptionPending: {
            log_.LogDebug() << prefix_ << "UCM subordinate subscription pending...";
            break;
        }
        case ara::com::SubscriptionState::kSubscribed: {
            log_.LogDebug() << prefix_ << "UCM subordinate subscribed!";
            break;
        }

        default:
            break;
        }
    });

    if (!app->UpdateStatus()) {
        log_.LogError() << prefix_ << "proxy App failed to update the status";
        campaignSnapshot_.campaignResolution.push_back(UCMMasterResolutionType::kSubordinateNotAvailableOnTheNetwork);
        return nullptr;
    }

    log_.LogInfo() << prefix_ << "proxy App initialised for UCM subordinate";
    return app;
}

bool UcmStep::UcmTask()
{
    using ara::ucm::UcmErrc;
    using ara::core::Result;
    using ara::core::ErrorCode;

    auto app = CreateApp();
    if (!app) {
        return false;
    }

    std::transform(softwarePackageSteps_.begin(),
        softwarePackageSteps_.end(),
        std::back_inserter(swpStepVector_),
        [](const auto& swPackageStep) { return SwpStep{swPackageStep.second}; });
    log_.LogDebug() << prefix_ << "number of SWP Steps in the pipe :" << SwpStep::swpStepCount_;

    return ExecuteActionSteps(*app);
}

bool UcmStep::CampaignStateFieldReplicaEqual(const CampaignStateType state)
{
    std::lock_guard<std::mutex> lock(masterSubsSyncElements_.campaignStateFieldReplicaMutex_);
    return (campaignStateFieldReplica_ == state);
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
