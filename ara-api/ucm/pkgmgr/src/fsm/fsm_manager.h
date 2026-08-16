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

#ifndef PACKAGE_MANAGER_FSM_MANAGER_H
#define PACKAGE_MANAGER_FSM_MANAGER_H

// ara
#include "ara/log/logger.h"
// current
#include "ara/ucm/packagemanagement_skeleton.h"
#include "storage/per_current_status_storage.h"
// sm service
#include "sm/sm_adapter.h"

namespace ara
{
namespace ucm
{
namespace libs
{
class Filesystem;
}

namespace pkgmgr
{

class ExecutorOfActivate;
class ExecutorOfCleanup;
class ExecutorOfRollback;
class ExecutorOfVerify;
class ExecutorOfProcessSwPackage;

class FileSystemSWCLManager;
class PackageManagerState;
class SoftwarePackageManager;

class UcmInternalInfo;

enum class FinalActionType : uint8_t
{
    Revert,
    Commit
};
class FsmManager
{
public:
    FsmManager(const libs::Filesystem& fs,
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
        UpdateRequestAdapter& smService) noexcept;

    FsmManager() = delete;
    ~FsmManager() = default;
    FsmManager(const FsmManager&) = delete;
    FsmManager& operator=(const FsmManager&) = delete;
    FsmManager(FsmManager&&) = delete;
    FsmManager& operator=(FsmManager&&) = delete;

    ara::core::Future<void> Activate() noexcept;
    /// @uptrace{SWS_UCM_00234, 073a683e80d91fa15120ffdc43e0fcfeaa112153}
    /// @uptrace{SWS_UCM_00235, 7b5d6d06113b42a4db3f4aa3d45e18699dfe7a20}
    /// @uptrace{SWS_UCM_00278, 79be2be82a28270656c30cf5dfead81365108540}
    ara::core::Future<void> Cancel(const TransferIdType& id) noexcept;
    /// @uptrace{SWS_UCM_00286, 46712a7aa117960870d28e78cb635ba4df4a79b2}
    /// @uptrace{SWS_UCM_00287, db3dec35dc8887fb77a6742e73d2a8a4031b9c86}
    ara::core::Future<void> Finish() noexcept;
    ara::core::Future<void> ProcessSwPackage(const ::ara::ucm::TransferIdType& id,
        const UcmInternalInfo& info) noexcept;
    /// @uptrace{SWS_UCM_00279, 60451a958a14cc02588d9c2c196f58572435975c}
    ara::core::Future<void> RevertProcessedSwPackages() noexcept;
    ara::core::Future<void> Rollback() noexcept;

    void Verify(std::unique_ptr<ara::core::Promise<void>> activatePromise, std::unique_lock<std::mutex> lock) noexcept;
    void VerifyIfNecessary() noexcept;
    void RollbackIfNecessary() noexcept;

    /// Internal messages
    void Done(ara::core::Promise<void>) noexcept;
    void OnProcessSwPackageSucceeded() noexcept;
    void OnProcessSwPackageFailed() noexcept;

    FileSystemSWCLManager& swclManager_;
    SoftwarePackageManager& swpManager_;

    ExecutorOfActivate& executorOfActivate_;
    ExecutorOfCleanup& executorOfCleanup_;
    ExecutorOfProcessSwPackage& executorOfProcessSwPackage_;
    ExecutorOfRollback& executorOfRollback_;
    ExecutorOfVerify& executorOfVerify_;

    UpdateRequestAdapter& smService_;

    const libs::Filesystem& fs_;
    /// @brief Logger for logging errors
    ara::log::Logger& log_;

    /// @brief Handler for CurrentStatusKVS
    ara::ucm::pkgmgr::CurrentStatusKvs currentStatusKVS_;

    void switchTo(PackageManagementStatusType status, FinalActionType cleanupAction = FinalActionType::Commit) noexcept;

    ara::core::Vector<std::shared_ptr<ara::core::Promise<void>>> rollbackPromises_;

    /// @brief accessor to the timestamp when the SWCL has been activated
    ///
    /// @return the reference to the swclActivationTimeStamp_
    std::uint64_t& SwclActivationTimeStamp() noexcept
    {
        return swclActivationTimeStamp_;
    }

private:
    /// @brief point in time (in Unix time) when the SWCL has been activated successfully
    std::uint64_t swclActivationTimeStamp_;

private:
    /// @brief Saves the current status of the package manager in persistent storage.
    /// Saved value is to be used to recover the state in case of the restart.
    ///
    /// @uptrace{SWS_UCM_00157, a83777139714a9c5d41f46706e04f56f67dff9fa}
    /// TODO: Implementation is missing.
    /// @uptrace{SWS_UCM_00158}
    /// @uptrace{SWS_UCM_00270, d62228e71a74a5205dc712a3dfda48b780d051d7}
    void SaveCurrentStatusToPersistence() noexcept;

    // The following one is a named part of a contructor in fact
    std::unique_ptr<PackageManagerState> createState(PackageManagementStatusType status,
        FinalActionType finalActionIfCleaningUp) noexcept;

    std::function<void(PackageManagementStatusType const& newStatus)> updateServiceInterfaceField_;

public:
    std::mutex mutexForSynchronousActions_;

private:
    std::unique_ptr<PackageManagerState> state_;  // should be "[re]actions" or "behaviour" instead of "state"

    std::mutex mutexForCurrentStatus_;
    PackageManagementStatusType currentStatus_;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
#endif  // PACKAGE_MANAGER_FSM_MANAGER_H
