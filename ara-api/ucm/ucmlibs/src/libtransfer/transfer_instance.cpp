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

#include <boost/filesystem.hpp>  // boost::filesystem::exists boost::filesystem::create_directory

#include "ara/log/logger.h"

#include "transfer/transfer_instance.h"
#include "transfer/receive_types.h"
#include "extraction/filesystem.h"

namespace ara
{
namespace ucm
{
namespace libs
{

TransferInstance::TransferInstance(TransferIdType id,
    const ara::core::String& path,
    TransferStatusKvs& storage,
    const Filesystem& fs) noexcept
    : log_{ara::log::CreateLogger("TRAN", "UCM Transfer", ara::log::LogLevel::kVerbose)}
    , transferId_(id)
    , receivedBytes_(0)
    , transferDirectory_(path)
    , expectedBytes_()
    , state_(TransferState::Idle)
    , expectedBlock_(1)
    , fd_{-1}
    , key_("transfer_status_" + std::to_string(id))
    , statusStorage_{storage}
    , fs_{fs}
{
    // Read persistenceFile and resume transferring status
    const auto result = statusStorage_.GetStatus(key_.c_str());

    if (result) {
        const auto status = *result;

        receivedBytes_ = status[0];
        expectedBytes_ = status[1];
        state_ = static_cast<TransferState>(status[2]);
        expectedBlock_ = status[3];
    }
}

TransferStartReturnType TransferInstance::TransferStart(std::uint64_t size) noexcept
{

    if (!fs_.DoesDirectoryExist(transferDirectory_.c_str())) {
        if (!fs_.CreateDirectory(transferDirectory_.c_str())) {
            log_.LogDebug() << "Unable to create directory:" << transferDirectory_;
            return {transferId_, TransferStartSuccessType::kInsufficientMemory};
        }
        log_.LogDebug() << ara::core::String(__func__) + "(" + std::to_string(transferId_) + "): created"
                        << transferDirectory_ << "directory";
    }

    const auto filename = GetPackageFilename();
    log_.LogDebug() << ara::core::String(__func__) + "(" + std::to_string(transferId_) + "): starting to receive file"
                    << filename;

    const auto freDiskSpaceResult = fs_.GetFreeDiskSpace(transferDirectory_.c_str());
    if (!freDiskSpaceResult.HasValue() || freDiskSpaceResult.Value() < size
        || !fs_.PreallocateFile(filename, size, fd_)) {
        /// TODO: Define more specific return types
        return {transferId_, TransferStartSuccessType::kInsufficientMemory};
    }

    using namespace boost::filesystem;
    const auto permissions = perms::owner_read | perms::owner_write | perms::group_read | perms::others_read;
    if (!fs_.ChangeFilePermissions(filename, permissions)) {
        /// TODO: Define more specific return types
        return {transferId_, TransferStartSuccessType::kInsufficientMemory};
    }

    state_ = TransferState::Transferring;
    expectedBytes_ = size;

    ara::core::Array<std::uint64_t, 4> status;
    status[0] = receivedBytes_;
    status[1] = expectedBytes_;
    status[2] = static_cast<uint64_t>(state_);
    status[3] = expectedBlock_;

    statusStorage_.StoreStatus(key_, status);
    return {transferId_, TransferStartSuccessType::kSuccess};
}

TransferDataReturnType TransferInstance::TransferData(const ByteVectorType& data,
    const std::uint64_t& blockCounter) noexcept
{
    if (state_ != TransferState::Transferring) {
        statusStorage_.RemoveStatus(key_);
        log_.LogDebug() << ara::core::String(__func__) + "(" + std::to_string(transferId_)
                + "): FAILED: Operation Not Permitted";
        return TransferDataReturnType::kOperationNotPermitted;
    }

    if (expectedBlock_ != blockCounter) {
        statusStorage_.RemoveStatus(key_);
        log_.LogDebug() << ara::core::String(__func__) + "(" + std::to_string(transferId_)
                + "): FAILED: Incorrect Block";
        return TransferDataReturnType::kIncorrectBlock;
    }

    if (expectedBytes_ < receivedBytes_ + data.size()) {
        statusStorage_.RemoveStatus(key_);
        log_.LogDebug() << ara::core::String(__func__) + "(" + std::to_string(transferId_)
                + "): FAILED: Incorrect Size";
        return TransferDataReturnType::kIncorrectSize;
    }

    if (!fs_.WriteToFile(fd_, data)) {
        return TransferDataReturnType::kInsufficientMemory;
    }

    expectedBlock_++;
    receivedBytes_ += data.size();

    ara::core::Array<std::uint64_t, 4> status;
    status[0] = receivedBytes_;
    status[1] = expectedBytes_;
    status[2] = static_cast<uint64_t>(state_);
    status[3] = expectedBlock_;

    statusStorage_.StoreStatus(key_, status);

    return TransferDataReturnType::kSuccess;
}

TransferExitReturnType TransferInstance::TransferExit() noexcept
{
    close(fd_);
    statusStorage_.RemoveStatus(key_);

    if (state_ != TransferState::Transferring || receivedBytes_ == 0) {
        return TransferExitReturnType::kOperationNotPermitted;
    }

    if (expectedBytes_ == receivedBytes_) {
        state_ = TransferState::Idle;
        return TransferExitReturnType::kSuccess;
    }

    return TransferExitReturnType::kInsufficientData;
}

ara::core::String TransferInstance::GetPackageFilename() const noexcept
{
    return transferDirectory_ + "/" + std::to_string(transferId_) + ".zip";
}

DeleteTransferReturnType TransferInstance::DeleteTransfer() const noexcept
{
    const ara::core::String path = GetPackageFilename();
    if (remove(path.c_str()) == 0) {
        return DeleteTransferReturnType::kSuccess;
    } else {
        return DeleteTransferReturnType::kGeneralMemoryError;
    }
}

std::uint64_t TransferInstance::GetReceivedBytes() const noexcept
{
    return static_cast<std::uint64_t>(receivedBytes_);
}

std::uint64_t TransferInstance::GetReceivedBlocks() const noexcept
{
    return expectedBlock_ - 1;
}

}  // namespace libs
}  // namespace ucm
}  // namespace ara
