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

// ucm-libs
#include "parsing/version.h"
#include "extraction/filesystem.h"

// pkgmgr
#include "executors/executor_of_verify.h"
#include "fsm/package_manager_activated_state.h"
#include "fsm/package_manager_activating_state.h"
#include "fsm/package_manager_cleaningup_state.h"
#include "fsm/package_manager_idle_state.h"
#include "fsm/package_manager_processing_state.h"
#include "fsm/package_manager_ready_state.h"
#include "fsm/package_manager_rolledback_state.h"
#include "fsm/package_manager_rollingback_state.h"
#include "fsm/package_manager_state.h"
#include "fsm/package_manager_verifying_state.h"
#include "software_package_manager.h"
#include "storage/filesystem_swcl_manager.h"
#include "ucm_internal_info.h"
// current
#include "fsm/fsm_manager.h"

namespace ara
{
namespace ucm
{

namespace pkgmgr
{

namespace
{
// Helper for logging
static ara::core::String statusToString(PackageManagementStatusType state)
{
    switch (state) {
    case PackageManagementStatusType::kIdle:
        return "\"Idle\"";
    case PackageManagementStatusType::kReady:
        return "\"Ready\"";
    case PackageManagementStatusType::kProcessing:
        return "\"Processing\"";
    case PackageManagementStatusType::kActivating:
        return "\"Activating\"";
    case PackageManagementStatusType::kActivated:
        return "\"Activated\"";
    case PackageManagementStatusType::kRollingBack:
        return "\"Rolling Back\"";
    case PackageManagementStatusType::kRolledBack:
        return "\"Rolled Back\"";
    case PackageManagementStatusType::kCleaningUp:
        return "\"Cleaning Up\"";
    case PackageManagementStatusType::kVerifying:
        return "\"Verifying\"";
    case PackageManagementStatusType::kRollingBackFailed:
        return "\"Rolling Back Failed\"";
    default:
        return "\"UNKNOWN\"";
    }
}
}  // namespace

std::unique_ptr<PackageManagerState> FsmManager::createState(PackageManagementStatusType status,
    FinalActionType finalActionIfCleaningUp) noexcept
{
    switch (status) {
    case PackageManagementStatusType::kIdle:
        return std::make_unique<PackageManagerIdleState>();
    case PackageManagementStatusType::kReady:
        return std::make_unique<PackageManagerReadyState>();
    case PackageManagementStatusType::kProcessing:
        return std::make_unique<PackageManagerProcessingState>();
    case PackageManagementStatusType::kActivating:
        return std::make_unique<PackageManagerActivatingState>();
    case PackageManagementStatusType::kActivated:
        return std::make_unique<PackageManagerActivatedState>();
    case PackageManagementStatusType::kRollingBack:
        return std::make_unique<PackageManagerRollingBackState>();
    case PackageManagementStatusType::kRolledBack:
        return std::make_unique<PackageManagerRolledBackState>();
    case PackageManagementStatusType::kCleaningUp:
        return std::make_unique<PackageManagerCleaningUpState>(finalActionIfCleaningUp);
    case PackageManagementStatusType::kVerifying:
        return std::make_unique<PackageManagerVerifyingState>(*this);
    default:
        return std::make_unique<PackageManagerIdleState>();
    }
}

FsmManager::FsmManager(const libs::Filesystem& fs,
    std::function<void(PackageManagementStatusType const& newStatus)> updateServiceInterfaceField,
    CurrentStatusKvs currentStatusKVS,
    PackageManagementStatusType statusFromPersistence,
    FinalActionType cleanupActionFromPersistence,
    // managers
    FileSystemSWCLManager& swclManager,
    SoftwarePackageManager& swpManager,
    // executors (fat callbacks)
    ExecutorOfActivate& executorOfActivate,
    ExecutorOfCleanup& executorOfCleanup,
    ExecutorOfProcessSwPackage& executorOfProcessSwPackage,
    ExecutorOfRollback& executorOfRollback,
    ExecutorOfVerify& executorOfVerify,
    // sm service
    UpdateRequestAdapter& smService) noexcept
    : swclManager_{swclManager}
    , swpManager_{swpManager}

    , executorOfActivate_{executorOfActivate}
    , executorOfCleanup_{executorOfCleanup}
    , executorOfProcessSwPackage_{executorOfProcessSwPackage}
    , executorOfRollback_{executorOfRollback}
    , executorOfVerify_{executorOfVerify}

    , smService_(smService)
    , fs_{fs}
    , log_{ara::log::CreateLogger("FSM", "UCM State", ara::log::LogLevel::kVerbose)}
    , currentStatusKVS_{currentStatusKVS}
    , updateServiceInterfaceField_{std::move(updateServiceInterfaceField)}
{
    switchTo(statusFromPersistence, cleanupActionFromPersistence);
    smService_.Init();
}

void FsmManager::switchTo(PackageManagementStatusType status, FinalActionType cleanupAction) noexcept
{
    state_ = createState(status, cleanupAction);

    {
        std::lock_guard<std::mutex> lock(mutexForCurrentStatus_);
        currentStatus_ = status;
    }

    SaveCurrentStatusToPersistence();

    log_.LogInfo() << "---------- STATE: " << statusToString(currentStatus_) << "----------";
    updateServiceInterfaceField_(currentStatus_);
}

void FsmManager::SaveCurrentStatusToPersistence() noexcept
{
    currentStatusKVS_.StoreStatus<PackageManagementStatusType>(currentStatusKVS_.currentStatusKey, currentStatus_);
}

ara::core::Future<void> FsmManager::Cancel(const TransferIdType& id) noexcept
{
    {
        std::lock_guard<std::mutex> lock(mutexForCurrentStatus_);

        if (currentStatus_ != PackageManagementStatusType::kProcessing) {
            ara::core::Promise<void> promise;
            promise.SetError(UcmErrc::kOperationNotPermitted);
            log_.LogDebug() << "Cancel() is only accepted during PROCESSING state";
            return promise.get_future();
        }
    }

    const auto markedPackage = swpManager_.getPackages().GetItem(id);
    if (markedPackage) {
        markedPackage->markToBeCancelled();
    } else {
        ara::core::Promise<void> promise;
        promise.SetError(UcmErrc::kInvalidTransferId);
        return promise.get_future();
    }

    log_.LogDebug() << "Cancel() starts the synchronous execution";
    std::lock_guard<std::mutex> synchronousExecution(mutexForSynchronousActions_);

    const auto checkedPackage = swpManager_.getPackages().GetItem(id);
    if (checkedPackage && (checkedPackage.get() == markedPackage.get()) && (checkedPackage->isMarkedAsCancelled())) {
        log_.LogInfo() << "Cancel for id" << id << "succeeded";
    } else {
        log_.LogInfo() << "Cancel for id" << id << "was too late to interrupt the ProcessingSwPackage";
    }
    ara::core::Promise<void> promise;
    promise.set_value();
    return promise.get_future();
}

ara::core::Future<void> FsmManager::Activate() noexcept
{
    std::unique_lock<std::mutex> lockOfActivateCall(mutexForSynchronousActions_);
    return state_->Activate(*this, std::move(lockOfActivateCall));
}

ara::core::Future<void> FsmManager::Finish() noexcept
{
    std::unique_lock<std::mutex> lockOfFinishCall(mutexForSynchronousActions_);
    return state_->Finish(*this, std::move(lockOfFinishCall));
}

ara::core::Future<void> FsmManager::RevertProcessedSwPackages() noexcept
{
    std::unique_lock<std::mutex> lockOfRevertCall(mutexForSynchronousActions_);
    return state_->RevertProcessedSwPackages(*this, std::move(lockOfRevertCall));
}

ara::core::Future<void> FsmManager::Rollback() noexcept
{
    // exceptional async behaviour which goes before the normal operation
    {
        std::lock_guard<std::mutex> lock(mutexForCurrentStatus_);

        if (PackageManagementStatusType::kVerifying == currentStatus_) {
            std::shared_ptr<ara::core::Promise<void>> promisePtr = std::make_shared<ara::core::Promise<void>>();
            rollbackPromises_.push_back(promisePtr);
            // now even if the rollback is executed in background and the promise is removed from the container,
            // it is still guaranteed to be held by promisePtr variable
            return promisePtr->get_future();
        }
    }

    // normal operation
    std::unique_lock<std::mutex> lockOfRollbackCall(mutexForSynchronousActions_);
    return state_->Rollback(*this, std::move(lockOfRollbackCall));
}

void FsmManager::Verify(std::unique_ptr<ara::core::Promise<void>> activatePromise,
    std::unique_lock<std::mutex> lock) noexcept
{
    executorOfVerify_.runInThread(std::move(activatePromise), *this, std::move(lock));
}

void FsmManager::VerifyIfNecessary() noexcept
{
    if (currentStatus_ == PackageManagementStatusType::kVerifying) {

        std::unique_lock<std::mutex> lockOfVerification(mutexForSynchronousActions_);
        executorOfVerify_.runInThreadAfterReboot(*this, std::move(lockOfVerification));
    }
}
void FsmManager::RollbackIfNecessary() noexcept
{
    // std::unique_lock<std::mutex> syncCallIsOngoing(mutexForSynchronousActions_);
    // TODO: lock here

    if (currentStatus_ == PackageManagementStatusType::kRollingBack) {
        ara::core::Promise<void> promise;
        auto future = promise.get_future();
        Done(std::move(promise));
        future.wait();  // if anything async happens behind the scenes, synchronize it.
    }
}

ara::core::Future<void> FsmManager::ProcessSwPackage(const ::ara::ucm::TransferIdType& id,
    const UcmInternalInfo& info) noexcept
{
    {
        std::lock_guard<std::mutex> lock(mutexForCurrentStatus_);
        if (currentStatus_ == PackageManagementStatusType::kProcessing) {
            ara::core::Promise<void> promise;
            promise.SetError(UcmErrc::kServiceBusy);
            return promise.get_future();
        }
    }

    std::unique_lock<std::mutex> lockOfProcessCall(mutexForSynchronousActions_);
    return state_->ProcessSwPackage(*this, id, info, std::move(lockOfProcessCall));
}

// internal messages
void FsmManager::Done(ara::core::Promise<void> promise) noexcept
{
    state_->Done(*this, std::move(promise));
}
void FsmManager::OnProcessSwPackageSucceeded() noexcept
{
    state_->OnProcessSwPackageSucceeded(*this);
}
void FsmManager::OnProcessSwPackageFailed() noexcept
{
    state_->OnProcessSwPackageFailed(*this);
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
