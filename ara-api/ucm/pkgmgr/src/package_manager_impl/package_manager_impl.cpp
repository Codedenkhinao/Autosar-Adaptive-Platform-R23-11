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

// std
#include <algorithm>
#include <chrono>
#include <functional>  // std::function
#include <cstdlib>
#include <thread>
// ara
#include "ara/per/key_value_storage.h"
// ucm-libs
#include "extraction/software_package_extractor.h"
#include "transfer/receive_types.h"
#include "transfer/software_package_data_factory.h"
// pkgmgr
#include "executors/executor_of_activate.h"  // ExecutorOfActivate
#include "executors/executor_of_cleanup.h"  // ExecutorOfCleanup
#include "executors/executor_of_process_sw_package.h"  // ExecutorOfProcessSwPackage
#include "executors/executor_of_rollback.h"  // ExecutorOfRollback
#include "executors/executor_of_verify.h"  // ExecutorOfVerify
#include "fsm/fsm_manager.h"  // FsmManager
#include "fsm/package_manager_state.h"  // PackageManagerState _instantiation_ of template
#include "parsing/software_cluster_manifest.h"
#include "parsing/software_package.h"
#include "parsing/software_package_parser.h"
#include "parsing/ucm_strings.h"
#include "software_package_manager.h"  // SoftwarePackageManager
#include "storage/action_generator.h"
#include "storage/filesystem_swcl_manager.h"
#include "storage/reversible_action.h"
#include "storage/ucm_database.h"
// current
#include "package_manager_impl/package_manager_impl.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

PackageManagerImpl::PackageManagerImpl(  //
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
    ) noexcept
    : info_(info)
    , SWCLManager_(std::move(swclManager))
    , swpManager_(std::move(swpManager))
    , fsmManager_(std::move(fsmManager))
    , executorOfActivate_{std::move(executorOfActivate)}
    , executorOfCleanup_{std::move(executorOfCleanup)}
    , executorOfProcessSwPackage_{std::move(executorOfProcessSwPackage)}
    , executorOfRollback_{std::move(executorOfRollback)}
    , executorOfVerify_{std::move(executorOfVerify)}
    , smService_{std::move(smService)}
{
    // if (SWCLManager_) // for unit testing
    SWCLManager_->owner_ = this;
    // if (swpManager_) // for unit testing
    swpManager_->owner_ = this;
}

PackageManagerImpl::~PackageManagerImpl() = default;

// FSM part (FsmManager)
ara::core::Future<void> PackageManagerImpl::Activate() noexcept
{
    return fsmManager_->Activate();
}

ara::core::Future<void> PackageManagerImpl::Finish() noexcept
{
    return fsmManager_->Finish();
}

ara::core::Future<void> PackageManagerImpl::RevertProcessedSwPackages() noexcept
{
    return fsmManager_->RevertProcessedSwPackages();
}

ara::core::Future<void> PackageManagerImpl::Rollback() noexcept
{
    return fsmManager_->Rollback();
}

void PackageManagerImpl::VerifyIfNecessary() noexcept
{
    fsmManager_->VerifyIfNecessary();
}

void PackageManagerImpl::RollbackIfNecessary() noexcept
{
    fsmManager_->RollbackIfNecessary();
}

ara::core::Future<void> PackageManagerImpl::Cancel(const TransferIdType& id) noexcept
{
    return fsmManager_->Cancel(id);
}

ara::core::Future<void> PackageManagerImpl::ProcessSwPackage(const ::ara::ucm::TransferIdType& id) noexcept
{
    return fsmManager_->ProcessSwPackage(id, info_);
}

// Operations on software packages (SoftwarePackageManager)

TransferDataFuture PackageManagerImpl::TransferData(const TransferIdType& id,
    const ByteVectorType& data,
    const std::uint64_t& blockCounter) noexcept
{
    return swpManager_->TransferData(id, data, blockCounter);
}

TransferExitFuture PackageManagerImpl::TransferExit(const TransferIdType& id) noexcept
{
    return swpManager_->TransferExit(id);
}

TransferStartFuture PackageManagerImpl::TransferStart(std::uint64_t size) noexcept
{
    return swpManager_->TransferStart(size);
}

ara::core::Future<void> PackageManagerImpl::DeleteTransfer(const TransferIdType& id) noexcept
{
    return swpManager_->DeleteTransfer(id);
}

GetSwProcessProgressFuture PackageManagerImpl::GetSwProcessProgress(const TransferIdType& id) const noexcept
{
    return swpManager_->GetSwProcessProgress(id);
}

ara::core::Future<GetSwPackagesOutput> PackageManagerImpl::GetSwPackages() const noexcept
{
    return swpManager_->GetSwPackages();
}

// Operations on Software Clusters (FileSystemSWCLManager)

ara::core::Future<PackageManagement::GetSwClusterManifestInfoOutput> PackageManagerImpl::GetSwClusterManifestInfo(
    const SwNameType& swName) const noexcept
{
    return SWCLManager_->GetSwClusterManifestInfo(swName);
}

ara::core::Future<Skeleton::GetSwClusterInfoOutput> PackageManagerImpl::GetSwClusterInfo() const noexcept
{
    return SWCLManager_->GetSwClusterInfo();
}

ara::core::Future<GetSwClusterChangeInfoOutput> PackageManagerImpl::GetSwClusterChangeInfo() const noexcept
{
    return SWCLManager_->GetSwClusterChangeInfo();
}

ara::core::Future<GetHistoryOutput> PackageManagerImpl::GetHistory(const std::uint64_t& timestampGE,
    const std::uint64_t& timestampLT) const noexcept
{
    return SWCLManager_->GetHistory(timestampGE, timestampLT);
}

ara::core::Future<GetIdOutput> PackageManagerImpl::GetId() const noexcept
{
    ara::core::Promise<GetIdOutput> promise;
    promise.set_value(GetIdImpl());
    return promise.get_future();
}

GetIdOutput PackageManagerImpl::GetIdImpl() const noexcept
{
    // TBD Id should be read from manifest
    GetIdOutput id;
    id.id = info_.ucmId_;
    return id;
}

void PackageManagerImpl::ResetSwclChangeInfo() noexcept
{
    SWCLManager_->ResetSWCLChangeInfo();
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
