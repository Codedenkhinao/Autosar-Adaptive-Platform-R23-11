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

#include "ara/log/logger.h"
#include "data_transfer.h"
#include "ara/core/future.h"
#include "ara/core/promise.h"
#include "ara/log/logger.h"
#include "calls.h"
#include "data_transfer.h"

using ara::core::Future;
using ara::core::Promise;
using ara::ucm::PackageManagement;
using ara::ucm::TransferIdType;

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

uint32_t CalculateBlockCount(uint32_t dataAmountInBytes, uint32_t blockSizeInBytes);
void InitDataBlock(const uint32_t startIndex,
    const uint32_t blockSize,
    const ara::core::Vector<uint8_t>& data,
    ara::core::Vector<uint8_t>& dataBlock);

template <class PackageManagementService>
bool DataTransfer<PackageManagementService>::InitSession(uint32_t size)
{
    Future<PackageManagement::TransferStartOutput> transferStartFuture = packageManagementService_->TransferStart(size);

    const auto transferStartResult = transferStartFuture.GetResult();

    if (!transferStartResult) {
        log_.LogError() << wrapped(logPrefix_) << ara::core::String(__func__)
                        << "failed:" << transferStartResult.Error().Message();
        return false;
    } else {
        currentSession_ = transferStartResult.Value().id;
        blockSize_ = transferStartResult.Value().blockSize;
        log_.LogInfo() << wrapped(logPrefix_) << ara::core::String(__func__)
                       << "succeeded. session =" << currentSession_ << "block size =" << blockSize_;
        return true;
    }
}

template <class PackageManagementService>
bool DataTransfer<PackageManagementService>::Transfer(const ara::core::Vector<uint8_t>& data) const
{
    const uint32_t blockCount = CalculateBlockCount(data.size(), blockSize_);

    uint32_t blocksSent = 0;

    while (blocksSent < blockCount) {
        ara::core::Vector<uint8_t> dataBlock;
        InitDataBlock(blocksSent * blockSize_, blockSize_, data, dataBlock);

        auto transferDataFuture = packageManagementService_->TransferData(currentSession_, dataBlock, blocksSent + 1);

        const auto transferDataResult = transferDataFuture.GetResult();
        if (!transferDataResult) {
            log_.LogError() << wrapped(logPrefix_) << ara::core::String(__func__) << "failed to send block"
                            << blocksSent << "in session" << currentSession_ << ":"
                            << transferDataResult.Error().Message();
            return false;
        }
        ++blocksSent;
    }
    log_.LogInfo() << wrapped(logPrefix_) << ara::core::String(__func__) << "succeeded, size =" << data.size()
                   << "block count =" << blocksSent << "session =" << currentSession_;
    return true;
}

template <class PackageManagementService>
bool DataTransfer<PackageManagementService>::ExitSession() const
{
    const auto transferExitResult = packageManagementService_->TransferExit(currentSession_).GetResult();

    if (!transferExitResult) {
        log_.LogError() << wrapped(logPrefix_) << ara::core::String(__func__) << "failed for session" << currentSession_
                        << ":" << transferExitResult.Error().Message();
        return false;
    }
    log_.LogInfo() << wrapped(logPrefix_) << ara::core::String(__func__) << "succeeded for session" << currentSession_
                   << ".";
    return true;
}

template <class PackageManagementService>
bool DataTransfer<PackageManagementService>::DeleteSwPackage(const ara::ucm::TransferIdType transferId) const
{
    Future<void> deleteTransferFuture = packageManagementService_->DeleteTransfer(transferId);

    const auto deleteTransferResult = deleteTransferFuture.GetResult();

    if (!deleteTransferResult) {
        log_.LogError() << wrapped(logPrefix_) << ara::core::String(__func__) << "failed for transferId =" << transferId
                        << ":" << deleteTransferResult.Error().Message();
        return false;
    } else {
        log_.LogInfo() << wrapped(logPrefix_) << ara::core::String(__func__)
                       << "succeeded for transferId =" << transferId << ".";
        return true;
    }
}

template <class PackageManagementService>
GetSwPackagesOutput DataTransfer<PackageManagementService>::GetSwPackages() const
{
    Future<PackageManagement::GetSwPackagesOutput> getSwPackagesFuture = packageManagementService_->GetSwPackages();

    const PackageManagement::GetSwPackagesOutput getSwPackagesOutput = getSwPackagesFuture.get();

    log_.LogInfo() << wrapped(logPrefix_) << ara::core::String(__func__)
                   << "succeeded, number of packages =" << static_cast<int>(getSwPackagesOutput.packages.size());
    return getSwPackagesOutput;
}

uint32_t CalculateBlockCount(uint32_t dataAmountInBytes, uint32_t blockSizeInBytes)
{
    uint32_t blockCount = dataAmountInBytes / blockSizeInBytes;
    if (dataAmountInBytes % blockSizeInBytes != 0) {
        blockCount++;
    }
    return blockCount;
}

void InitDataBlock(const uint32_t startIndex,
    const uint32_t blockSize,
    const ara::core::Vector<uint8_t>& data,
    ara::core::Vector<uint8_t>& dataBlock)
{
    for (uint32_t i = startIndex; i < startIndex + blockSize; i++) {
        if (i < data.size()) {
            dataBlock.emplace_back(data[i]);
        } else {
            break;
        }
    }
}

template class DataTransfer<ara::ucm::proxy::PackageManagementProxy>;

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
