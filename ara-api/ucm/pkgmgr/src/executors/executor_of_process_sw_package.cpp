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
#include "ara/core/promise.h"
#include "error_domain_ucm.h"
// ucm-libs
#include "parsing/version.h"
#include "extraction/filesystem.h"
#include "crypto/crypto.h"
// pkgmgr
#include "extraction/software_package_extractor.h"
#include "fsm/fsm_manager.h"
#include "fsm/package_manager_state.h"
#include "package_manager_impl/package_manager_impl.h"
#include "parsing/software_package_parser.h"
#include "software_package_manager.h"
#include "storage/action_generator.h"
#include "storage/filesystem_swcl_manager.h"
#include "storage/per_current_status_storage.h"
#include "ucm_internal_info.h"
// current
#include "executors/executor_of_process_sw_package.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
ara::core::Future<void> ExecutorOfProcessSwPackage::runInThread(FsmManager& fsm,
    TransferIdType const& id,
    const UcmInternalInfo& info,
    std::unique_lock<std::mutex> lock) noexcept
{
    std::unique_ptr<ara::core::Promise<void>> promise = std::make_unique<ara::core::Promise<void>>();
    assert(!!promise);

    auto future = promise->get_future();

    std::thread backgroundThread(
        [this](  //
            std::unique_ptr<ara::core::Promise<void>> lambdaPromise,
            FsmManager& lambdaFsm,
            TransferIdType lambdaId,
            const UcmInternalInfo& lambdaInfo,
            std::unique_lock<std::mutex> lambdaLock) {
            static_cast<void>(lambdaLock);
            assert(!!lambdaPromise);

            const auto processResult = ProcessSoftwarePackage(lambdaFsm.fs_,
                lambdaId,
                lambdaFsm.swclManager_,
                lambdaFsm.swpManager_,
                *(lambdaFsm.swpManager_.softwarePackageParser_),
                lambdaFsm.currentStatusKVS_,
                lambdaInfo,
                lambdaFsm.log_);
            if (processResult.HasValue()) {
                lambdaFsm.OnProcessSwPackageSucceeded();
                lambdaPromise->set_value();
                lambdaPromise = nullptr;
            } else {
                lambdaFsm.OnProcessSwPackageFailed();
                lambdaPromise->SetError(processResult.Error());
                lambdaPromise = nullptr;
            }

            assert(lambdaPromise.get() == nullptr);
        },
        std::move(promise),
        std::ref(fsm),
        id,
        std::ref(info),
        std::move(lock));

    backgroundThread.detach();

    return future;
}

ara::core::Result<void> ExecutorOfProcessSwPackage::ProcessSoftwarePackage(const libs::Filesystem& fs,
    const TransferIdType& id,
    FileSystemSWCLManager& swclManager,
    SoftwarePackageManager& swpManager,
    SoftwarePackageParser& parser,
    CurrentStatusKvs& currentStatusKvs,
    const UcmInternalInfo& info,
    ara::log::Logger& log) noexcept
{
    const ara::core::String logPrefix = "ProcessSwPackage[id=" + std::to_string(id) + "]";

    auto package = swpManager.getPackages().GetItem(id);
    if (!package) {
        log.LogError() << logPrefix << "failed because the software package is not found";
        return ara::core::Result<void>::FromError(UcmErrc::kInvalidTransferId);
    }
    if (package->GetState() == SwPackageStateType::kProcessed) {
        log.LogError() << logPrefix << "failed because the software package is already processed";
        return ara::core::Result<void>::FromError(UcmErrc::kOperationNotPermitted);
    }
    if (package->GetState() == ara::ucm::SwPackageStateType::kTransferring)
    // The transfer is still ongoing: start PROCESSING_STREAM and when the transfer is over, continue the processing
    {
        package->SetState(ara::ucm::SwPackageStateType::kProcessingStream);

        auto streamingPromise = std::make_unique<ara::core::Promise<void>>();
        ara::core::Future<void> streamingFuture = streamingPromise->get_future();

        swpManager.SetStreaming(std::move(streamingPromise), id);

        log.LogDebug() << logPrefix << "started the streaming and is waiting for it to finish...";
        streamingFuture.wait();  // may block forever
        if (!streamingFuture.GetResult().HasValue()) {
            log.LogDebug() << logPrefix << "successfully finished the streaming";
            return streamingFuture.GetResult();
        } else {
            log.LogError() << logPrefix << "failed because the streaming failed";
            return ara::core::Result<void>::FromError(streamingFuture.GetResult().Error());
        }
    }

    const auto path = package->GetPackageFilename();
    log.LogDebug() << logPrefix << path;
    package->SetProcessProgressValue(0);

    if (package->isMarkedToBeCancelled()) {
        log.LogWarn() << logPrefix << "failed because is interrupted with Cancel";
        package->markAsCancelled();
        swpManager.CleanupAfterExtraction(std::to_string(id));
        return ara::core::Result<void>::FromError(UcmErrc::kProcessSwPackageCancelled);
    }

    const ara::core::Result<SoftwarePackage> parseResult
        = parser.Parse(GetExtractionTargetDirectory(package->GetPackageFilename()));
    if (!parseResult.HasValue()) {
        switch (static_cast<UcmErrc>(parseResult.Error().Value())) {
        case UcmErrc::kPackageInconsistent: {
            log.LogError() << logPrefix << "failed because the software package manifest cannot be parsed";
            break;
        }
        case UcmErrc::kAuthenticationFailed: {
            log.LogError() << logPrefix << "Package authentication failed";
            break;
        }
        default:
            log.LogError() << logPrefix << "Unexpected error:" << parseResult.Error().Value();
            break;
        }

        swpManager.CleanupAfterExtraction(std::to_string(id));
        package->SetProcessProgressValue(100);
        return ara::core::Result<void>::FromError(parseResult.Error());
    }

    auto softwarePackage = std::make_unique<SoftwarePackage>(parseResult.Value());
    if (!softwarePackage) {
        log.LogWarn() << logPrefix << "failed because no software package found in"
                      << GetExtractionTargetDirectory(package->GetPackageFilename());
        return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    libs::Crypto cr{fs};
    if (false == softwarePackage->CheckConsistency(cr)) {
        log.LogError() << logPrefix << "failed because file checksum is invalid";
        swpManager.CleanupAfterExtraction(std::to_string(id));
        return ara::core::Result<void>::FromError(UcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    if (softwarePackage->swpManifest_.minUCMSupportedVersion_ > info.ucmVersion_) {
        log.LogError() << logPrefix << "failed because package is not compatible with current UCM version"
                       << info.ucmVersion_.ToString() << "while expected UCM version >="
                       << softwarePackage->swpManifest_.minUCMSupportedVersion_.ToString();
        swpManager.CleanupAfterExtraction(std::to_string(id));
        return ara::core::Result<void>::FromError(UcmErrc::kIncompatiblePackageVersion);
    }

    package->SetProcessProgressValue(50);

    if (package->isMarkedToBeCancelled()) {
        log.LogError() << logPrefix << "failed because is interrupted with Cancel";
        package->markAsCancelled();
        swpManager.CleanupAfterExtraction(std::to_string(id));
        return ara::core::Result<void>::FromError(UcmErrc::kProcessSwPackageCancelled);
    }

    {
        // Create, execute and store the action to make it possible to revert or commit it later
        const auto action = softwarePackage->swpManifest_.actionType_;
        const auto swclShortName = softwarePackage->softwareCluster_.swclManifest_.shortName_;
        if ((action == ActionType::kUpdate || action == ActionType::kRemove)
            && !swclManager.IsSWCLPresent(swclShortName)) {
            log.LogError() << logPrefix << "failed because software cluster" << swclShortName << "is not available";
            return ara::core::Result<void>::FromError(UcmErrc::kSoftwareClusterMissing);
        }

        // log.LogDebug() << logPrefix << "creating action for" << package->GetPackageFilename();
        std::unique_ptr<ReversibleAction> currentAction = ActionGenerator()(fs,
            swclManager.installDirectory_,
            softwarePackage->path_,
            softwarePackage->swpManifest_,
            HistoryType{0,
                swclShortName,
                softwarePackage->softwareCluster_.swclManifest_.version_.ToString(),
                softwarePackage->swpManifest_.actionType_,
                ResultType::kActivated,
                0},
            id,
            swclManager.processesListFile_,
            log);

        if (!currentAction) {
            log.LogError() << logPrefix << "failed to create the action because its type is unknown";
            return ara::core::Result<void>::FromError(UcmErrc::kInvalidPackageManifest);
        }

        const ara::core::String shortName{softwarePackage->swpManifest_.shortName_};
        const ara::core::String finalDestinationPath{currentAction->finalDestinationPath_};
        currentStatusKvs.StoreStatus<SwPackageStateType>(finalDestinationPath, SwPackageStateType::kProcessing);
        const ara::core::String category{softwarePackage->swpManifest_.activationAction_};
        log.LogDebug() << logPrefix << "executing action" << category << "for" << shortName;

        const auto swclResult = swclManager.IndexActionsAndSWCLs();
        if (!swclResult.HasValue()) {
            return ara::core::Result<void>::FromError(swclResult.Error());
        }

        if (swclResult.Value().empty()) {
            log.LogError() << logPrefix << "failed to execute the action" << category << "for" << shortName
                           << ". No SWCL's present";
        }

        const ara::core::Result<void> executeResult = currentAction->Execute(swclResult.Value());
        if (!executeResult.HasValue()) {
            log.LogError() << logPrefix << "failed to execute the action" << category << "for" << shortName
                           << ", Error:" << executeResult.Error().Value();
            return ara::core::Result<void>::FromError(executeResult.Error());
        }

        swclManager.AddSWCLChangeInfo(*softwarePackage);
        {
            std::lock_guard<std::mutex> lock(swclManager.owner_->mutexForActions_);
            swclManager.owner_->actions_.emplace_back(std::move(currentAction));
        }
        // store the swcl installed location as ket and SwPackageStateType as value
        currentStatusKvs.StoreStatus<SwPackageStateType>(finalDestinationPath, SwPackageStateType::kProcessed);
    }
    package->SetProcessProgressValue(100);
    package->SetState(ara::ucm::SwPackageStateType::kProcessed);
    return {};
}

core::String ExecutorOfProcessSwPackage::GetExtractionTargetDirectory(const core::String& fullFilePath) const noexcept
{
    constexpr core::StringView extension = ".zip";
    return fullFilePath.substr(0, fullFilePath.size() - extension.size());
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
