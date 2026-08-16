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

#ifndef ARA_UCM_PKGMGR_PACKAGE_MANAGER_INTERNAL_PACKAGE_MANAGER_INTERNAL_IMPL_H_
#define ARA_UCM_PKGMGR_PACKAGE_MANAGER_INTERNAL_PACKAGE_MANAGER_INTERNAL_IMPL_H_

// std
#include <memory>
// ara
#include "ara/core/promise.h"
#include "ara/core/string.h"
#include "ara/log/logger.h"
// ucm-libs
#include "parsing/version.h"
#include "transfer/software_package_data.h"
#include "ucm_internal_info.h"
// current
#include "ara/ucm/packagemanagement_skeleton.h"  // skeleton::PackageManagementSkeleton
// sm service
#include "sm/sm_adapter.h"

namespace ara
{
namespace ucm
{

namespace libs
{
class SoftwarePackageExtractor;
}

namespace pkgmgr
{

// forward declarations
class ExecutorOfActivate;
class ExecutorOfCleanup;
class ExecutorOfProcessSwPackage;
class ExecutorOfRollback;
class ExecutorOfVerify;
class FileSystemSWCLManager;
class FsmManager;
class PackageManagerState;
class ReversibleAction;
class SoftwarePackageManager;
class SoftwarePackageParser;

using Skeleton = ara::ucm::skeleton::PackageManagementSkeleton;
using GetHistoryOutput = Skeleton::GetHistoryOutput;
using GetIdOutput = Skeleton::GetIdOutput;
using GetSwClusterChangeInfoOutput = Skeleton::GetSwClusterChangeInfoOutput;
using GetSwClusterInfoOutput = Skeleton::GetSwClusterInfoOutput;
using GetSwPackagesOutput = PackageManagement::GetSwPackagesOutput;
using GetSwProcessProgressFuture = ara::core::Future<PackageManagement::GetSwProcessProgressOutput>;
using SwClusterInfoVectorType = ::ara::ucm::SwClusterInfoVectorType;
using TransferDataFuture = ara::core::Future<void>;
using TransferExitFuture = ara::core::Future<void>;
using TransferStartFuture = ara::core::Future<PackageManagement::TransferStartOutput>;

/// @brief This class is the entry point for package management tasks
/// such as installing, uninstalling and update of software clusters
class PackageManagerImpl
{
public:
    /// @brief Initializes the PackageManagerImpl
    ///
    /// @param swclManager Manager to deal with software packages
    PackageManagerImpl(  //
        const UcmInternalInfo& info,
        std::unique_ptr<FileSystemSWCLManager> swclManager,
        std::unique_ptr<SoftwarePackageManager> swpManager,
        std::unique_ptr<FsmManager> fsmManager,
        std::unique_ptr<ExecutorOfActivate> executorOfActivate,
        std::unique_ptr<ExecutorOfCleanup> executorOfCleanup,
        std::unique_ptr<ExecutorOfProcessSwPackage> executorOfProcessSwPackage,
        std::unique_ptr<ExecutorOfRollback> executorOfRollback,
        std::unique_ptr<ExecutorOfVerify> executorOfVerify,
        std::unique_ptr<UpdateRequestAdapter> smService  //
        ) noexcept;

    ~PackageManagerImpl();

    // Functions to be called by PackageManager
    ara::core::Future<void> Activate() noexcept;
    ara::core::Future<void> Finish() noexcept;
    ara::core::Future<GetHistoryOutput> GetHistory(const std::uint64_t& timestampGE,
        const std::uint64_t& timestampLT) const noexcept;
    ara::core::Future<GetIdOutput> GetId() const noexcept;
    ara::core::Future<GetSwClusterChangeInfoOutput> GetSwClusterChangeInfo() const noexcept;
    ara::core::Future<GetSwClusterInfoOutput> GetSwClusterInfo() const noexcept;
    ara::core::Future<void> ProcessSwPackage(const ::ara::ucm::TransferIdType& id) noexcept;
    ara::core::Future<void> RevertProcessedSwPackages() noexcept;
    ara::core::Future<void> Rollback() noexcept;
    ara::core::Future<void> Cancel(const TransferIdType& id) noexcept;

    // Transfer
    TransferDataFuture TransferData(const TransferIdType& id,
        const ByteVectorType& data,
        const std::uint64_t& blockCounter) noexcept;
    TransferExitFuture TransferExit(const TransferIdType& id) noexcept;
    TransferStartFuture TransferStart(std::uint64_t size) noexcept;
    ara::core::Future<void> DeleteTransfer(const TransferIdType& id) noexcept;

    /// @brief Retrieve a Software Package list.
    ///
    /// @return List of all Software Packages that have been successfully
    /// transferred and are ready to be installed.
    ara::core::Future<GetSwPackagesOutput> GetSwPackages() const noexcept;

    ara::core::Future<PackageManagement::GetSwClusterManifestInfoOutput> GetSwClusterManifestInfo(
        const SwNameType& swName) const noexcept;
    GetSwProcessProgressFuture GetSwProcessProgress(const TransferIdType& id) const noexcept;

    /// @brief Resets the software clusters change info. vector
    ///
    /// @returns nothing
    void ResetSwclChangeInfo() noexcept;

    GetIdOutput GetIdImpl() const noexcept;

    /// @brief Continues the verification if needed in separate thread
    ///
    /// @returns nothing
    void VerifyIfNecessary() noexcept;
    /// @brief Continues the rollingback if needed in separate thread
    ///
    /// @returns nothing
    void RollbackIfNecessary() noexcept;

    /// @brief The list of all executed actions.
    ///
    /// The list of all executed actions is filled in PROCESSING and emptied in CLEANING_UP state.
    std::mutex mutexForActions_;
    ara::core::Vector<std::unique_ptr<ReversibleAction>> actions_;
    // UCM version etc.
    UcmInternalInfo info_;

    /// @brief Implements actions with software clusters
    std::unique_ptr<FileSystemSWCLManager> SWCLManager_;

    /// @brief Logger for logging errors
    const ara::log::Logger& log_{
        ara::log::CreateLogger("PKGI", "Package Manager Implementation", ara::log::LogLevel::kVerbose)};

    std::unique_ptr<SoftwarePackageManager> swpManager_;

private:
    /// @brief Manager which controls everything about UCM FSM (state transitions etc.)
    std::unique_ptr<FsmManager> fsmManager_;

    // Performers of different UCM actions
    std::unique_ptr<ExecutorOfActivate> executorOfActivate_;
    std::unique_ptr<ExecutorOfCleanup> executorOfCleanup_;
    std::unique_ptr<ExecutorOfProcessSwPackage> executorOfProcessSwPackage_;
    std::unique_ptr<ExecutorOfRollback> executorOfRollback_;
    std::unique_ptr<ExecutorOfVerify> executorOfVerify_;

    // SM service
    std::unique_ptr<UpdateRequestAdapter> smService_;
};
}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PACKAGE_MANAGER_INTERNAL_PACKAGE_MANAGER_INTERNAL_IMPL_H_
