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

/// @file
/// This file contains a dummy implementation of the service interface.
/// The method parameters are commented out because they are currently not used
/// which otherwise results in compiler warnings.

// pkgmgr
#include "package_manager_impl/package_manager_impl.h"  // PackageManagerImpl
// current
#include "package_manager/package_manager.h"  // PackageManager

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

PackageManager::PackageManager(com::InstanceIdentifier instance_id) noexcept
    : Skeleton(instance_id, ara::com::MethodCallProcessingMode::kEvent)
{ }

void PackageManager::SetImplementation(std::unique_ptr<PackageManagerImpl> implementation) noexcept
{
    log_.LogInfo() << "Service implementation is set";
    impl_ = std::move(implementation);
}

auto PackageManager::Activate() noexcept -> decltype(Skeleton::Activate())
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::Activate())::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:" << ara::core::String(__func__) + ara::core::String("()");

    return impl_->Activate();
}

auto PackageManager::Cancel(const TransferIdType& id) noexcept -> decltype(Skeleton::Cancel(id))
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::Cancel(id))::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:"
                    << ara::core::String(__func__) + ara::core::String("(id=") + std::to_string(static_cast<long>(id))
            + ara::core::String(")");

    return impl_->Cancel(id);
}

auto PackageManager::DeleteTransfer(const TransferIdType& id) noexcept -> decltype(Skeleton::DeleteTransfer(id))
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::DeleteTransfer(id))::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:"
                    << ara::core::String(__func__) + ara::core::String("(id=") + std::to_string(static_cast<long>(id))
            + ara::core::String(")");

    return impl_->DeleteTransfer(id);
}

auto PackageManager::Finish() noexcept -> decltype(Skeleton::Finish())
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::Finish())::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:" << ara::core::String(__func__) + ara::core::String("()");

    return impl_->Finish();
}

auto PackageManager::GetHistory(const std::uint64_t& timestampGE, const std::uint64_t& timestampLT) noexcept
    -> decltype(Skeleton::GetHistory(timestampGE, timestampLT))
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::GetHistory(timestampGE, timestampLT))::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:"
                    << ara::core::String(__func__) + ara::core::String("(timestampGE=")
            + std::to_string(static_cast<long>(timestampGE)) + ara::core::String(", timestampLT=")
            + std::to_string(static_cast<long>(timestampLT)) + ara::core::String(")");

    return impl_->GetHistory(timestampGE, timestampLT);
}

auto PackageManager::GetId() noexcept -> decltype(Skeleton::GetId())
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::GetId())::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:" << ara::core::String(__func__) + ara::core::String("()");

    return impl_->GetId();
}

auto PackageManager::GetSwClusterChangeInfo() noexcept -> decltype(Skeleton::GetSwClusterChangeInfo())
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::GetSwClusterChangeInfo())::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:" << ara::core::String(__func__) + ara::core::String("()");

    return impl_->GetSwClusterChangeInfo();
}

auto PackageManager::GetSwClusterInfo() noexcept -> decltype(Skeleton::GetSwClusterInfo())
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::GetSwClusterInfo())::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:" << ara::core::String(__func__) + ara::core::String("()");

    return impl_->GetSwClusterInfo();
}

auto PackageManager::GetSwPackages() noexcept -> decltype(Skeleton::GetSwPackages())
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::GetSwPackages())::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:" << ara::core::String(__func__) + ara::core::String("()");

    return impl_->GetSwPackages();
}

auto PackageManager::GetSwClusterManifestInfo(const SwNameType& swName) noexcept
    -> decltype(Skeleton::GetSwClusterManifestInfo(swName))
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::GetSwClusterManifestInfo(swName))::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:" << ara::core::String(__func__) + ara::core::String("()" + swName);

    return impl_->GetSwClusterManifestInfo(swName);
}

auto PackageManager::GetSwProcessProgress(const TransferIdType& id) noexcept
    -> decltype(Skeleton::GetSwProcessProgress(id))
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::GetSwProcessProgress(id))::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:"
                    << ara::core::String(__func__) + ara::core::String("(id=") + std::to_string(static_cast<long>(id))
            + ara::core::String(")");

    return impl_->GetSwProcessProgress(id);
}

auto PackageManager::ProcessSwPackage(const TransferIdType& id) noexcept -> decltype(Skeleton::ProcessSwPackage(id))
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::ProcessSwPackage(id))::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:"
                    << ara::core::String(__func__) + ara::core::String("(id=") + std::to_string(static_cast<long>(id))
            + ara::core::String(")");

    return impl_->ProcessSwPackage(id);
}

auto PackageManager::RevertProcessedSwPackages() noexcept -> decltype(Skeleton::RevertProcessedSwPackages())
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::RevertProcessedSwPackages())::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:" << ara::core::String(__func__) + ara::core::String("()");

    return impl_->RevertProcessedSwPackages();
}

auto PackageManager::Rollback() noexcept -> decltype(Skeleton::Rollback())
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::Rollback())::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:" << ara::core::String(__func__) + ara::core::String("()");

    return impl_->Rollback();
}

auto PackageManager::TransferData(const TransferIdType& id,
    const ByteVectorType& data,
    const std::uint64_t& blockCounter) noexcept -> decltype(Skeleton::TransferData(id, data, blockCounter))
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::TransferData(id, data, blockCounter))::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:"
                    << ara::core::String(__func__) + ara::core::String("(id=") + std::to_string(static_cast<long>(id))
            + ara::core::String(", data_size=") + std::to_string(data.size()) + ara::core::String(", counter=")
            + std::to_string(blockCounter) + ara::core::String(")");

    return impl_->TransferData(id, data, blockCounter);
}

auto PackageManager::TransferExit(const TransferIdType& id) noexcept -> decltype(Skeleton::TransferExit(id))
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::TransferExit(id))::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:"
                    << ara::core::String(__func__) + ara::core::String("(id=") + std::to_string(static_cast<long>(id))
            + ara::core::String(")");

    return impl_->TransferExit(id);
}

auto PackageManager::TransferStart(const std::uint64_t& size) noexcept -> decltype(Skeleton::TransferStart(size))
{
    if (!impl_) {  // nullptr protection
        log_.LogFatal() << __func__ << "failed because service implementation is not available";
        decltype(Skeleton::TransferStart(size))::PromiseType promise;
        return promise.get_future();
    }

    log_.LogDebug() << "CALL FROM CLIENT:"
                    << ara::core::String(__func__) + ara::core::String("(size=")
            + std::to_string(static_cast<long>(size)) + ara::core::String(")");

    return impl_->TransferStart(size);
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
