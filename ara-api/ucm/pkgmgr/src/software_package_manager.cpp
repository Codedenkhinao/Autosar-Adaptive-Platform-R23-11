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

// ara
#include "ara/core/future.h"
#include "ara/core/promise.h"
// ucm-libs
#include "extraction/software_package_extractor.h"
#include "extraction/filesystem.h"
// generated
#include "error_domain_ucm.h"  // UcmErrc
#include "storage/action_generator.h"  // ActionGenerator
// pkgmgr
#include "package_manager_impl/package_manager_impl.h"
#include "parsing/software_package_parser.h"
#include "storage/filesystem_swcl_manager.h"
// current
#include "software_package_manager.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
SoftwarePackageManager::SoftwarePackageManager(const core::StringView temporaryDirectory,
    std::unique_ptr<libs::SoftwarePackageExtractor> softwarePackageExtractor,
    std::unique_ptr<SoftwarePackageParser> softwarePackageParser,
    std::unique_ptr<libs::TransferIdToSoftwarePackageFactory> packagesData,
    libs::TransferStatusKvs kvs,
    CurrentStatusKvs currentStatusKVS,
    const libs::Filesystem& fs) noexcept
    : owner_{nullptr}
    , softwarePackageParser_(std::move(softwarePackageParser))
    , temporaryDirectory_{temporaryDirectory}
    , softwarePackageExtractor_(std::move(softwarePackageExtractor))
    , packagesData_(std::move(packagesData))
    , kvs_(std::move(kvs))
    , currentStatusKVS_(currentStatusKVS)
    , fs_{fs}
{ }

TransferDataFuture SoftwarePackageManager::TransferData(const TransferIdType& id,
    const ByteVectorType& data,
    const std::uint64_t& blockCounter) noexcept
{
    TransferDataFuture::PromiseType promise;
    auto future = promise.get_future();

    if (data.size() > UCM_DATA_BLOCK_SIZE) {
        promise.SetError(UcmErrc::kIncorrectBlockSize);
    } else {
        const auto getItemResult = packagesData_->GetItem(id);

        if (!getItemResult) {
            promise.SetError(UcmErrc::kInvalidTransferId);
            return future;
        } else {
            switch (getItemResult->TransferData(data, blockCounter)) {
            case libs::TransferDataReturnType::kSuccess:
                promise.set_value();
                break;
            case libs::TransferDataReturnType::kIncorrectBlock:
                promise.SetError(UcmErrc::kIncorrectBlock);
                if (streaming_ && (streamingId_ == id)) {
                    streaming_->SetError(UcmErrc::kIncorrectBlock);
                    streaming_ = nullptr;
                }
                break;
            case libs::TransferDataReturnType::kIncorrectSize:
                promise.SetError(UcmErrc::kIncorrectSize);
                if (streaming_ && (streamingId_ == id)) {
                    streaming_->SetError(UcmErrc::kIncorrectSize);
                    streaming_ = nullptr;
                }
                break;
            case libs::TransferDataReturnType::kInsufficientMemory:
                promise.SetError(UcmErrc::kInsufficientMemory);
                if (streaming_ && (streamingId_ == id)) {
                    streaming_->SetError(UcmErrc::kInsufficientMemory);
                    streaming_ = nullptr;
                }
                break;
            case libs::TransferDataReturnType::kInvalidTransferId:
                promise.SetError(UcmErrc::kInvalidTransferId);
                break;
            default:
                promise.SetError(UcmErrc::kOperationNotPermitted);
                if (streaming_ && (streamingId_ == id)) {
                    streaming_->SetError(UcmErrc::kOperationNotPermitted);
                    streaming_ = nullptr;
                }
            }
        }
    }

    return future;
}

core::String SoftwarePackageManager::GetExtractionTargetDirectory(const core::String& fullFilePath) const noexcept
{
    constexpr core::StringView extension = ".zip";
    return fullFilePath.substr(0, fullFilePath.size() - extension.size());
}

bool SoftwarePackageManager::ThereAreNoProcessedPackages() const noexcept
{
    const auto& packages = GetSwPackages().get().packages;
    return !std::any_of(packages.begin(), packages.end(), [](const auto& package) {
        return package.state == SwPackageStateType::kProcessed;
    });
}

void SoftwarePackageManager::CleanupAfterExtraction(const ara::core::String& idStr) const noexcept
{
    softwarePackageExtractor_->Cleanup(idStr);
}

bool SoftwarePackageManager::DecompressSwcl(const ara::core::String& packageFilename,
    const core::String& extractionDirectory,
    const TransferIdType& id,
    ara::core::Promise<void>& promise) noexcept
{
    fs_.RemoveDirectory(extractionDirectory);
    log_.LogDebug() << logPrefix_ << "extracting the SWCL from the SWP";
    if (!softwarePackageExtractor_->Extract(packageFilename, extractionDirectory, std::to_string(id))) {
        log_.LogError() << logPrefix_ << "failed to decompress the SWCL from received data";
        // failed decompression cleanup is handled in the library, but we need to
        // cleanup the internal data
        packagesData_->DeleteItem(id);
        promise.SetError(UcmErrc::kPackageInconsistent);
        if (streaming_) {
            streaming_->SetError(UcmErrc::kPackageInconsistent);
        }
        return false;
    }
    log_.LogDebug() << logPrefix_ << "SWCL is successfully decompressed";
    return true;
}

ara::core::Result<SoftwarePackage> SoftwarePackageManager::ParseSwPackage(const core::String& extractionDirectory,
    const TransferIdType& id,
    ara::core::Promise<void>& promise) noexcept
{
    const ara::core::String& idString = std::to_string(id);
    const ara::core::Result<SoftwarePackage> parseResult = softwarePackageParser_->Parse(extractionDirectory);
    if (parseResult.HasValue()) {
        log_.LogDebug() << logPrefix_ << "SWP manifest is successfully parsed";
        return parseResult.Value();
    }

    CleanupAfterExtraction(idString);
    switch (static_cast<UcmErrc>(parseResult.Error().Value())) {
    case UcmErrc::kInvalidPackageManifest: {
        log_.LogError() << logPrefix_ << "failed because the SWPKG manifest cannot be parsed";
        break;
    }

    case UcmErrc::kPackageInconsistent: {
        log_.LogError() << logPrefix_
                        << "failed because SWPKG manifest does not match a "
                           "folder/file structure:";
        break;
    }

    case UcmErrc::kAuthenticationFailed: {
        log_.LogError() << logPrefix_ << "failed to authenticate SWPKG manifest";
        DeleteTransfer(id);
        break;
    }

    case UcmErrc::kSwclRemovalDenied: {
        log_.LogError() << logPrefix_ << "SWCL removal denied";
        DeleteTransfer(id);
        break;
    }

    default:
        log_.LogError() << logPrefix_ << "Unexpected error:" << parseResult.Error().Value();
        break;
    }

    promise.SetError(parseResult.Error());
    if (streaming_) {
        streaming_->SetError(parseResult.Error());
    }
    return ara::core::Result<SoftwarePackage>::FromError(parseResult.Error());
}

void SoftwarePackageManager::TransferExitSuccessTask(const TransferIdType& id,
    ara::core::Promise<void> promise) noexcept
{
    const ara::core::String& packageFileName = packagesData_->GetItem(id)->GetPackageFilename();
    const core::String& extractionDirectory = GetExtractionTargetDirectory(packageFileName);

    if (!DecompressSwcl(packageFileName, extractionDirectory, id, std::ref(promise))) {
        return;
    }

    const ara::core::Result<SoftwarePackage> swPackage = ParseSwPackage(extractionDirectory, id, std::ref(promise));
    if (!swPackage.HasValue()) {
        return;
    }

    // Save swPackage in cache for later
    swpCache_[id]
        = std::make_unique<SoftwarePackage>(swPackage->swpManifest_, swPackage->path_, swPackage->softwareCluster_);

    const auto swCluster = swPackage->softwareCluster_;
    const auto action = swPackage->swpManifest_.actionType_;

    owner_->SWCLManager_->installDirectory_ = swPackage->softwareCluster_.swclManifest_.uri_;
    const auto isSwclOldVersionResult = owner_->SWCLManager_->IsSWCLOldVersion(swCluster);
    if (action != ActionType::kRemove) {
        if (!isSwclOldVersionResult.HasValue()) {
            log_.LogError() << logPrefix_
                            << "failed because an error occured:" << isSwclOldVersionResult.Error().Message();
            promise.SetError(isSwclOldVersionResult.Error());
            if (streaming_) {
                streaming_->SetError(isSwclOldVersionResult.Error());
            }
        } else if (isSwclOldVersionResult.Value()) {
            log_.LogError() << logPrefix_ << "failed because SWP version is too old";
            promise.SetError(UcmErrc::kOldVersion);
            if (streaming_) {
                streaming_->SetError(UcmErrc::kOldVersion);
            }

            // the package is unacceptable, therefore it is removed
            CleanupAfterExtraction(std::to_string(id));
            log_.LogError() << logPrefix_ << "deleting the transfer...";
            DeleteTransfer(id);
            return;
        }
    }

    promise.set_value();
    if (streaming_) {
        streaming_->set_value();
    }
    log_.LogDebug() << logPrefix_ << "finished successfully";
}

TransferExitFuture SoftwarePackageManager::TransferExit(const TransferIdType& id) noexcept
{
    logPrefix_ = __func__;
    const ara::core::String idString = std::to_string(id);
    logPrefix_ += ara::core::String("[id=") + idString + "]";
    if (streamingId_ == id) {
        logPrefix_ += "(streaming)";
    }

    ara::core::Promise<void> promise;
    auto future = promise.get_future();

    const auto packagePtr = packagesData_->GetItem(id);

    if (!packagePtr) {
        log_.LogError() << logPrefix_ << "failed to find the package";
        promise.SetError(UcmErrc::kInvalidTransferId);
        return future;
    }

    //  TBD: This complete switch should disappear as soon as a (legacy)
    //  TransferExitReturnType is removed.
    switch (packagePtr->TransferExit()) {
    case libs::TransferExitReturnType::kSuccess: {
        packagePtr->SetState(SwPackageStateType::kTransferred);
        std::thread exitSuccessThread(&SoftwarePackageManager::TransferExitSuccessTask, this, id, std::move(promise));
        exitSuccessThread.detach();
        break;
    }
    case libs::TransferExitReturnType::kInsufficientData: {
        promise.SetError(UcmErrc::kInsufficientData);
        if (streaming_ && (streamingId_ == id)) {
            streaming_->SetError(UcmErrc::kInsufficientData);
            streaming_ = nullptr;
        }
        log_.LogError() << logPrefix_ << "failed because of insufficient data";
        break;
    }
    case libs::TransferExitReturnType::kPackageInconsistent: {
        promise.SetError(UcmErrc::kPackageInconsistent);
        if (streaming_ && (streamingId_ == id)) {
            streaming_->SetError(UcmErrc::kPackageInconsistent);
            streaming_ = nullptr;
        }
        log_.LogError() << logPrefix_ << "failed because the package is inconsistent";
        break;
    }
    case libs::TransferExitReturnType::kInvalidTransferId: {
        promise.SetError(UcmErrc::kInvalidTransferId);
        log_.LogError() << logPrefix_ << "failed because the of invalid id";
        break;
    }
    case libs::TransferExitReturnType::kOperationNotPermitted: {
        promise.SetError(UcmErrc::kOperationNotPermitted);
        if (streaming_ && (streamingId_ == id)) {
            streaming_->SetError(UcmErrc::kOperationNotPermitted);
            streaming_ = nullptr;
        }
        log_.LogError() << logPrefix_ << "failed because operation is not permitted";
        break;
    }
    default: {
        promise.SetError(UcmErrc::kOperationNotPermitted);
        if (streaming_ && (streamingId_ == id)) {
            streaming_->SetError(UcmErrc::kOperationNotPermitted);
            streaming_ = nullptr;
        }
        log_.LogError() << logPrefix_
                        << "failed because got unexpected internal transfer "
                           "result. The operation is not permitted";
    }
    }

    return future;
}

TransferStartFuture SoftwarePackageManager::TransferStart(const std::uint64_t size) noexcept
{
    TransferStartFuture::PromiseType promise;
    auto future = promise.get_future();

    if (!packagesData_) {
        log_.LogError() << "TransferStart for" << size << "bytes failed, internal UCM error.";
        return future;
    }

    libs::SoftwarePackageDataFactory factory(kvs_, log_, fs_);
    ara::ucm::libs::SerialIDGenerator<ara::ucm::TransferIdType> idGenerator;
    const auto item = packagesData_->AddNewItemWithId(idGenerator, factory, temporaryDirectory_);

    if (!item) {
        log_.LogError() << "TransferStart for" << size << "bytes failed to create package data.";
        promise.SetError(UcmErrc::kInsufficientMemory);
        return future;
    }

    const auto package = *item;
    const auto result = package.second->TransferStart(size);

    if (result.transferStartSuccess != libs::TransferStartSuccessType::kSuccess) {
        packagesData_->DeleteItem(package.first);
        log_.LogError() << "TransferStart for" << size << "bytes failed to start transfer.";
        promise.SetError(UcmErrc::kInsufficientMemory);
        return future;
    }

    package.second->SetState(SwPackageStateType::kTransferring);
    promise.set_value({result.transferId, UCM_DATA_BLOCK_SIZE});
    return future;
}

ara::core::Future<void> SoftwarePackageManager::DeleteTransfer(const TransferIdType& id) noexcept
{
    ara::core::Promise<void> promise;
    const auto getItemResult = packagesData_->GetItem(id);

    if (!getItemResult) {
        promise.SetError(UcmErrc::kInvalidTransferId);
        return promise.get_future();
    }

    const auto result = getItemResult->DeleteTransfer();

    if (result == libs::DeleteTransferReturnType::kSuccess) {
        packagesData_->DeleteItem(id);
        promise.set_value();
    } else {
        promise.set_value();
    }

    /// TODO: missing check if processing is ongoing (SWS_UCM_00215)
    if (streaming_ && (streamingId_ == id)) {
        streaming_->SetError(UcmErrc::kOperationNotPermitted);
        streaming_ = nullptr;
    }

    if (swpCache_.erase(id) == 0) {
        log_.LogWarn() << "Attempted to erase SWP with id" << id << "from cache, but the SWP does not exist";
    }

    return promise.get_future();
}

void SoftwarePackageManager::SetStreaming(std::unique_ptr<ara::core::Promise<void>> streaming,
    TransferIdType streamingId) noexcept
{
    streaming_ = std::move(streaming);
    streamingId_ = streamingId;
}
GetSwProcessProgressFuture SoftwarePackageManager::GetSwProcessProgress(const TransferIdType& id) const noexcept
{
    GetSwProcessProgressFuture::PromiseType promise;

    const auto package = packagesData_->GetItem(id);
    if (!package) {
        promise.SetError(UcmErrc::kInvalidTransferId);
    } else {
        promise.set_value({package->GetProcessProgressValue()});
    }
    return promise.get_future();
}

bool SoftwarePackageManager::FillSwPackageInfo(ara::ucm::pkgmgr::ReversibleAction* const action,
    SwPackageInfoType& info,
    ara::core::Vector<TransferIdType>& consideredIds) const noexcept
{
    ara::core::String path;

    if (action->allowCommitOrRevert_) {
        switch (action->snapshot_.action) {
        case ActionType::kInstall:
        case ActionType::kUpdate:
            path = action->finalDestinationPath_;
            break;
        case ActionType::kRemove:
            path = action->extractionPath_;
            break;
        default:
            path = ara::core::String(
                "WRONG ACTION TYPE:" + std::to_string(static_cast<unsigned int>(action->snapshot_.action)));
            return false;
        }
    } else {
        path = action->extractionPath_;
    }

    const auto item = packagesData_->GetItem(action->id_);
    if (!item) {
        return false;
    }

    // The package in state of "Transferring" has no unpacked manifests
    if (info.state == SwPackageStateType::kTransferring) {
        return false;
    }

    if (find(consideredIds.begin(), consideredIds.end(), action->id_) == consideredIds.end()) {
        // mark ID as a checked one
        consideredIds.emplace_back(action->id_);
    }

    // Check cache for a previously parsed SoftwarePackage
    auto swpIt = swpCache_.find(action->id_);
    std::unique_ptr<SoftwarePackage> packagePtr;

    if (swpIt != swpCache_.cend()) {
        packagePtr = std::make_unique<SoftwarePackage>(
            swpIt->second->swpManifest_, swpIt->second->path_, swpIt->second->softwareCluster_);
        log_.LogDebug() << __func__ << "loaded SWP manifest from cache";
    } else {
        const auto swpkgParseResult = softwarePackageParser_->Parse(path);
        if (!swpkgParseResult.HasValue()) {
            action->snapshot_.failureError = static_cast<uint64_t>(swpkgParseResult.Error().Value());
            switch (static_cast<UcmErrc>(action->snapshot_.failureError)) {
            case UcmErrc::kInvalidPackageManifest: {
                log_.LogError() << logPrefix_ << "failed because the SWPKG manifest cannot be parsed";
                break;
            }
            case UcmErrc::kAuthenticationFailed: {
                log_.LogError() << __func__ << "failed to authenticate SWP";
                break;
            }
            case UcmErrc::kPackageInconsistent: {
                log_.LogError() << __func__
                                << "SWP manifest does not match the provided "
                                   "folder/file structure";
                break;
            }
            default:
                log_.LogError() << __func__ << "Unexpected error:" << swpkgParseResult.Error().Value();
                break;
            }
            return false;
        }
        packagePtr = std::make_unique<SoftwarePackage>(swpkgParseResult.Value());
    }

    info.transferId = action->id_;
    info.state = item->GetState();
    info.consecutiveBytesReceived = item->GetReceivedBytes();
    info.consecutiveBlocksReceived = item->GetReceivedBlocks();
    info.name = packagePtr->softwareCluster_.swclManifest_.shortName_;
    info.version = packagePtr->softwareCluster_.swclManifest_.version_.ToString();
    return true;
}

bool SoftwarePackageManager::FillTransferredSwPackageInfo(
    const std::pair<TransferIdType, std::shared_ptr<libs::SoftwarePackageData>>& pair,
    SwPackageInfoType& info) const noexcept
{
    info.transferId = pair.first;
    info.state = pair.second->GetState();
    info.consecutiveBytesReceived = pair.second->GetReceivedBytes();
    info.consecutiveBlocksReceived = pair.second->GetReceivedBlocks();

    // The package in state of "Transferring" has no unpacked manifests
    if (info.state == SwPackageStateType::kTransferring) {
        return true;
    }

    // Check cache for a previously parsed SoftwarePackage
    auto swpIt = swpCache_.find(info.transferId);
    std::unique_ptr<SoftwarePackage> packagePtr;

    if (swpIt != swpCache_.cend()) {
        packagePtr = std::make_unique<SoftwarePackage>(
            swpIt->second->swpManifest_, swpIt->second->path_, swpIt->second->softwareCluster_);
        log_.LogDebug() << __func__ << "loaded SWP manifest from cache";
    } else {
        const auto swpkgParseResult
            = softwarePackageParser_->Parse(GetExtractionTargetDirectory(pair.second->GetPackageFilename()));
        if (!swpkgParseResult.HasValue()) {
            switch (static_cast<UcmErrc>(swpkgParseResult.Error().Value())) {
            case UcmErrc::kInvalidPackageManifest: {
                log_.LogError() << logPrefix_ << "failed because the SWPKG manifest cannot be parsed";
                break;
            }
            case UcmErrc::kAuthenticationFailed: {
                log_.LogError() << __func__ << "failed to authenticate SWP";
                break;
            }
            case UcmErrc::kPackageInconsistent: {
                log_.LogError() << __func__
                                << "SWP manifest does not match the provided "
                                   "folder/file structure";
                break;
            }
            default:
                log_.LogError() << __func__ << "Unexpected error:" << swpkgParseResult.Error().Value();
                break;
            }
            return false;
        }
        packagePtr = std::make_unique<SoftwarePackage>(swpkgParseResult.Value());
    }

    info.name = packagePtr->softwareCluster_.swclManifest_.shortName_;
    info.version = packagePtr->softwareCluster_.swclManifest_.version_.ToString();
    return true;
}

ara::core::Future<GetSwPackagesOutput> SoftwarePackageManager::GetSwPackages() const noexcept
{
    GetSwPackagesOutput out;
    ara::core::String path;
    ara::core::Vector<TransferIdType> consideredIds;

    {  // lock
        std::unique_lock<std::mutex> lock(owner_->mutexForActions_);
        for (auto const& actionPtr : owner_->actions_) {
            SwPackageInfoType info;
            if (FillSwPackageInfo(actionPtr.get(), info, consideredIds)) {
                out.packages.emplace_back(info);
            }
        }
    }  // unlock

    // now check the packages which are already transferred, but have no action
    // yet
    packagesData_->IterateItems(
        [&out, consideredIds, this](const std::pair<TransferIdType, std::shared_ptr<libs::SoftwarePackageData>>& pair) {
            // check only IDs which are not checked yet
            if (find(consideredIds.begin(), consideredIds.end(), pair.first) == consideredIds.end()) {
                SwPackageInfoType info;
                if (FillTransferredSwPackageInfo(pair, info)) {
                    out.packages.emplace_back(info);
                }
            }
        });

    log_.LogDebug() << "RETURN TO CLIENT:" << __func__ << out.packages.size()
                    << "elements: [Name, Version, TransferID, .consecutiveBytesReceived, "
                       ".consecutiveBlocksReceived, State]";
    for (ara::ucm::SwPackageInfoType package : out.packages) {
        ara::core::String s;
        s += package.name;
        s += ", ";
        s += package.version;
        s += ", ";
        s += ara::core::String(std::to_string(package.transferId));
        s += ", ";
        s += ara::core::String(std::to_string(package.consecutiveBytesReceived));
        s += ", ";
        s += ara::core::String(std::to_string(package.consecutiveBlocksReceived));
        s += ", ";
        s += [&](::ara::ucm::SwPackageStateType const& state) {
            switch (state) {
            case ara::ucm::SwPackageStateType::kTransferring:
                return ara::core::String{"Transferring"};
                break;
            case ara::ucm::SwPackageStateType::kTransferred:
                return ara::core::String{"Transferred"};
                break;
            case ara::ucm::SwPackageStateType::kProcessing:
                return ara::core::String{"Processing"};
                break;
            case ara::ucm::SwPackageStateType::kProcessed:
                return ara::core::String{"Processed"};
                break;
            default:
                return ara::core::String{"UNKNOWN STATE("} + std::to_string(static_cast<int>(state)) + ")";
                break;
            }
        }(package.state);
        log_.LogDebug() << "RETURN TO CLIENT:" << __func__ << s;
    }

    ara::core::Promise<GetSwPackagesOutput> promise;
    promise.set_value(out);
    return promise.get_future();
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
