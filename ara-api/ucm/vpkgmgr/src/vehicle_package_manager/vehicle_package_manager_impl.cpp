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
#include "ara/core/string.h"

#include "extraction/software_package_extractor.h"  // ara::ucm::libs::SoftwarePackageExtractor
#include "subordinates.h"  // VehiclePackageManagerImpl::Subordinates
#include "transfer/software_package_data.h"  // ara::ucm::libs::SoftwarePackageData
#include "vehicle_package_parser.h"  // ara::vucm::vpkgmgr::VehiclePackageParser

// FSM and its parts:
#include "fsm/vpm_state_machine.h"  // VpmStateMachine
#include "fsm/vpm_fsm_events.h"  // EvGetSwClusterInfo
#include "fsm/states/idle_state.h"
#include "fsm/states/syncing_state.h"
#include "fsm/states/vehicle_package_transferring_state.h"
#include "fsm/states/software_package_transferring_state.h"
#include "fsm/states/processing_state.h"
#include "fsm/states/activating_state.h"
#include "fsm/states/vehicle_checking_state.h"
#include "fsm/states/cancelling_state.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <sstream>
#include <thread>

#include "vehicle_package_manager_impl.h"
#include "calls.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

static constexpr uint32_t VPM_DATA_BLOCK_SIZE = 1024;

using ara::ucm::proxy::PackageManagementProxy;
using SwClusterInfoVectorType = ara::core::Vector<ara::ucm::SwClusterInfoType>;
using ara::ucm::SwNameVersionType;
using SwNameVersionVectorType = ara::core::Vector<SwNameVersionType>;
using ara::ucm::SwPackageInfoType;
using SwPackageInfoVectorType = ara::core::Vector<ara::ucm::SwPackageInfoType>;
using ara::ucm::UcmErrc;

VehiclePackageManagerImpl::VehiclePackageManagerImpl(core::String temporaryDirectory,
    ara::core::String const& logPrefix,
    log::Logger& log,
    const ara::ucm::libs::Filesystem& fs)
    : fsm_{std::make_unique<VpmStateMachine>(*this, logPrefix, log, true)}
    , campaignStateFieldReplica_{static_cast<CampaignStateType>(255)}  // hopefully "255" is not a defined state
    , approvalRequiredFieldReplica_{false}
    , safetyStatesReplica_{}
    , fs_{fs}
    , parser_{std::make_unique<VehiclePackageParser>(logPrefix, log)}
    , packagesData_{std::make_unique<ara::ucm::libs::TransferIdToSoftwarePackageFactory>()}
    , kvs_{}
    , factory_(kvs_, log, fs)
    , temporaryDirectory_{temporaryDirectory}
    , headerParser_{std::make_unique<VehiclePackageContainer>(logPrefix, log)}
{
    itm_ = false;
    fsm_->initiate();
    cancelledCampaignFlag_ = false;
}
// for testing purpose
VehiclePackageManagerImpl::VehiclePackageManagerImpl(core::String temporaryDirectory,
    ara::core::String const& logPrefix,
    log::Logger& log,
    std::unique_ptr<VpmStateMachine> fsm,
    const ara::ucm::libs::Filesystem& fs)
    : fsm_{std::move(fsm)}
    , campaignStateFieldReplica_{static_cast<CampaignStateType>(255)}  // hopefully "255" is not a defined state
    , approvalRequiredFieldReplica_{false}
    , safetyStatesReplica_{}
    , fs_{fs}
    , parser_{std::make_unique<VehiclePackageParser>(logPrefix, log)}
    , packagesData_{std::make_unique<ara::ucm::libs::TransferIdToSoftwarePackageFactory>()}
    , kvs_{}
    , factory_(kvs_, log, fs)
    , temporaryDirectory_{temporaryDirectory}
{
    itm_ = false;
    cancelledCampaignFlag_ = false;
}
// Main Constructor
VehiclePackageManagerImpl::VehiclePackageManagerImpl(
    std::function<void(CampaignStateType const& newStatus)>&& updateCampaignStateField,
    std::function<void(TransferStateType const& newStatus)>&& updateTransferStateField,
    std::function<void(bool isApprovalRequired)>&& updateApprovalRequiredField,
    std::function<void(const VehicleConditionCollectionType&)>&& updateSafetyConditionsField,
    std::unique_ptr<VehiclePackageParser> parser,
    const ara::ucm::libs::Filesystem& fs,
    std::unique_ptr<ara::ucm::libs::TransferIdToSoftwarePackageFactory> packagesData,
    core::String temporaryDirectory,
    ara::core::String const& logPrefix,
    log::Logger& log,
    bool itm,
    const VPMInternalInfo& info)
    : fsm_{std::make_unique<VpmStateMachine>(*this, logPrefix + " FSM:", log, itm)}
    , updateCampaignStateField_{std::move(updateCampaignStateField)}
    , updateTransferStateField_{std::move(updateTransferStateField)}
    , campaignStateFieldReplica_{static_cast<CampaignStateType>(255)}  // hopefully "255" is not a defined state
    , approvalRequiredFieldReplica_{false}
    , safetyStatesReplica_{}
    , fs_{fs}
    , updateApprovalRequiredField_{std::move(updateApprovalRequiredField)}
    , updateSafetyConditionsField_{std::move(updateSafetyConditionsField)}
    , parser_{std::move(parser)}
    , packagesData_{std::move(packagesData)}
    , factory_(kvs_, log, fs)
    , temporaryDirectory_{temporaryDirectory}
    , itm_{itm}
    , headerParser_{std::make_unique<VehiclePackageContainer>(logPrefix, log)}
    , info_{info}
{
    updateCampaignStateField_(CampaignStateType::kIdle);
    log_.LogDebug() << "updated CampaignState to kIdle" << info_.version_.ToString();
    updateApprovalRequiredField_(false);
    log_.LogDebug() << "updated ApprovalRequired to false";
    fsm_->initiate();
    cancelledCampaignFlag_ = false;
    log_.LogDebug() << "Initialized implementation";
}

VehiclePackageManagerImpl::~VehiclePackageManagerImpl() = default;

void VehiclePackageManagerImpl::UpdateSafetyStates(
    const ara::core::Optional<VehicleConditionCollectionType> safetyStates)
{
    if (updateSafetyStatesField_ != nullptr && safetyStates.has_value()) {
        updateSafetyStatesField_(*safetyStates);
    }
    safetyStatesReplica_ = safetyStates;
}

void VehiclePackageManagerImpl::SetFsm(std::unique_ptr<VpmStateMachine> fsm)
{
    fsm_ = std::move(fsm);
    fsm_->initiate();
}

bool VehiclePackageManagerImpl::IsVehicleSafe() const
{
    if (!safetyStatesReplica_.has_value()) {
        log_.LogError() << "Safety states not available";
        return false;
    }

    return !std::any_of((*safetyStatesReplica_).begin(),
        (*safetyStatesReplica_).end(),
        [](const VehicleConditionType& safetyState) { return safetyState.state != SafetyStateType::Safe; });
}

static bool Timeout()
{
    std::this_thread::sleep_for(std::chrono::seconds(10));
    return true;
}

bool VehiclePackageManagerImpl::CheckVehicleSafetyState(const RolloutStep& rolloutStepInstance)
{
    if (!rolloutStepInstance.AreSafetyConditionsRequired()) {
        log_.LogInfo() << "Safety conditions are not required! Proceeding...";
        return true;
    }

    unsigned int counter = 1;
    auto expired = std::async(std::launch::async, &Timeout);
    while (!itm_ || expired.wait_for(std::chrono::milliseconds(250)) == std::future_status::timeout) {
        if (counter % 20 == 0) {
            log_.LogInfo() << "Still waiting for safety states to be received...";
        }

        if (safetyStatesReplica_.has_value()) {
            log_.LogInfo() << "Safety states are available!";
            if (!IsVehicleSafe()) {
                log_.LogError() << "Vehicle is not in a safe state! Cancelling campaign...";
                return false;
            } else {
                log_.LogInfo() << "Vehicle is in a safe state! Proceeding...";
                return true;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
        counter++;
    }
    log_.LogDebug() << "Safety states were not received within the time limit. Cancelling campaign...";
    return false;
}

void VehiclePackageManagerImpl::StartUpdateCampaign()
{
    auto& rolloutSteps = vehiclePackageParsed_->rolloutStepVector_;
    for (auto& rolloutStepInstance : rolloutSteps) {
        UpdateSafetyStates({});
        updateSafetyConditionsField_(rolloutStepInstance.safetyConditions_);
        if (!CheckVehicleSafetyState(rolloutStepInstance)) {
            fsm_->process_event(EvCancelCampaign());
            return;
        }

        if (!rolloutStepInstance.Execute(masterSubsSyncElements_,
                campaignStateFieldReplica_,
                campaignSnapshot_,
                transferringError_,
                processingError_,
                activatingError_)) {
            log_.LogError() << "Campaign" << rolloutStepInstance.rolloutStepIdentifier_ << "failed";
            return;
        }
    }

    log_.LogInfo() << "Campaign succeeded, all Rollout Steps executed successfully";
}

void VehiclePackageManagerImpl::CancelCampaign(ara::core::Future<void>::PromiseType promise, const bool disableCampaign)
{
    static_cast<void>(disableCampaign);
    if (!fsm_) {
        log_.LogError() << ara::core::String(__func__) + ": the FSM is not set";
        promise.SetError(ara::vucm::VUcmErrc::kCancelFailed);
    }

    log_.LogInfo() << ara::core::String(__func__) + "registering cancel campaign request.";
    fsm_->process_event(EvCancelCampaignFlag(std::move(promise)));

    return;
}

void VehiclePackageManagerImpl::GetSwClusterInfo(
    Promise<VehiclePackageManagement::GetSwClusterInfoOutput> promise) const
{
    // go to VPM Syncing as per SWS_UCM_01218
    // and then return automatically to VPM Idle as per SWS_UCM_01219
    if (fsm_) {
        fsm_->process_event(EvGetSwClusterInfo(std::move(promise)));
    } else {
        log_.LogError() << ara::core::String(__func__) << "the FSM is not set";
        promise.SetError(ara::vucm::VUcmErrc::kOperationNotPermitted);
    }
}

ara::core::Future<VehicleDriverApplicationInterface::GetSwClusterInfoOutput>
VehiclePackageManagerImpl::GetSwClusterInfo() const
{
    ara::core::Future<VehicleDriverApplicationInterface::GetSwClusterInfoOutput>::PromiseType promise;
    if (fsm_) {
        auto future = promise.get_future();
        fsm_->subordinates_->GetSwClusterInfo(std::move(promise));
        return future;
    } else {
        log_.LogError() << ara::core::String(__func__) << "the FSM is not set";
        auto future = promise.get_future();
        promise.SetError(ara::vucm::VUcmErrc::kOperationNotPermitted);
        return future;
    }
}

SwPackageInfoVectorType VehiclePackageManagerImpl::GetSwPackages() const
{
    if (fsm_) {
        return fsm_->subordinates_->GetSwPackages();
    }
    return SwPackageInfoVectorType();
}

// Transfer
ara::core::Future<Skeleton::TransferStartOutput> VehiclePackageManagerImpl::TransferStart(
    const SwNameType& SoftwarePackageName)
{
    ara::core::Future<Skeleton::TransferStartOutput>::PromiseType promise;
    auto future = promise.get_future();

    std::uint64_t size = 0;
    if (!vehiclePackageParsed_->GetSwpSize(SoftwarePackageName, size)) {
        log_.LogWarn() << "size of the Software Package" << SoftwarePackageName << "not found";
        promise.SetError(VUcmErrc::kUnexpectedPackage);
        return future;
    }

    item_ = packagesData_->AddNewItemWithId(idGenerator_, factory_, temporaryDirectory_);
    if (!item_) {
        log_.LogError() << "TransferStart for" << size << "bytes failed to create package data.";
        promise.SetError(VUcmErrc::kInsufficientMemory);
        return future;
    }

    const auto package = *item_;
    const auto result = package.second->TransferStart(size);

    if (result.transferStartSuccess == ara::ucm::libs::TransferStartSuccessType::kSuccess) {
        package.second->SetState(ara::ucm::SwPackageStateType::kTransferring);
        swpNameToTidForTransfer_.emplace(
            std::pair<ara::core::String, TransferIdType>(SoftwarePackageName, result.transferId));
        promise.set_value({result.transferId, VPM_DATA_BLOCK_SIZE});
        return future;
    } else {
        packagesData_->DeleteItem(package.first);
        log_.LogError() << "TransferStart for" << size << "bytes failed to start transfer.";
        promise.SetError(VUcmErrc::kInsufficientMemory);
        return future;
    }
}

ara::core::Future<Skeleton::TransferVehiclePackageOutput> VehiclePackageManagerImpl::TransferVehiclePackage(
    const std::uint64_t& size)
{
    ara::core::Future<Skeleton::TransferVehiclePackageOutput>::PromiseType promise;
    auto future = promise.get_future();

    // go to VPM kVehiclePackage_Transferring state as per SWS_UCM_01220
    if (fsm_) {
        fsm_->process_event(EvTransferVehiclePackage());
    }
    item_ = packagesData_->AddNewItemWithId(idGenerator_, factory_, temporaryDirectory_);

    if (!item_) {
        log_.LogError() << ara::core::String(__func__) << "returns kInsufficientMemory";
        promise.SetError(VUcmErrc::kInsufficientMemory);
        return future;
    }

    const auto package = *item_;

    const auto result = package.second->TransferStart(size);

    if (result.transferStartSuccess == ara::ucm::libs::TransferStartSuccessType::kSuccess) {
        package.second->SetState(ara::ucm::SwPackageStateType::kTransferring);
        promise.set_value({result.transferId, VPM_DATA_BLOCK_SIZE});
        return future;
    } else {
        packagesData_->DeleteItem(package.first);
        log_.LogError() << "TransferStart for" << size << "bytes failed";
        promise.SetError(VUcmErrc::kInsufficientMemory);
        return future;
    }
}

ara::core::Future<void> VehiclePackageManagerImpl::TransferData(const TransferIdType& id,
    const ByteVectorType& data,
    const std::uint64_t& blockCounter) const
{
    ara::core::Future<void>::PromiseType promise;

    if (cancelledCampaignFlag_) {
        // There is no specific error return for transfer if cancel happens
        log_.LogInfo() << "Campaign has been requested to be cancelled";
        fsm_->process_event(EvCancelCampaign());
        promise.set_value();
        return promise.get_future();
    }
    if (data.size() > VPM_DATA_BLOCK_SIZE) {
        promise.SetError(ara::vucm::VUcmErrc::kIncorrectBlockSize);
    } else {
        const auto getItemResult = packagesData_->GetItem(id);

        if (!getItemResult) {
            promise.SetError(ara::vucm::VUcmErrc::kInvalidTransferId);
        } else {
            switch (getItemResult->TransferData(data, blockCounter)) {
            case ara::ucm::libs::TransferDataReturnType::kSuccess:
                promise.set_value();
                break;
            case ara::ucm::libs::TransferDataReturnType::kIncorrectBlock:
                promise.SetError(ara::vucm::VUcmErrc::kIncorrectBlock);
                break;
            case ara::ucm::libs::TransferDataReturnType::kIncorrectSize:
                promise.SetError(ara::vucm::VUcmErrc::kIncorrectSize);
                break;
            case ara::ucm::libs::TransferDataReturnType::kInsufficientMemory:
                promise.SetError(ara::vucm::VUcmErrc::kInsufficientMemory);
                break;
            case ara::ucm::libs::TransferDataReturnType::kInvalidTransferId:
                promise.SetError(ara::vucm::VUcmErrc::kInvalidTransferId);
                break;
            default:
                promise.SetError(ara::vucm::VUcmErrc::kOperationNotPermitted);
            }
        }
    }
    return promise.get_future();
}

core::String VehiclePackageManagerImpl::GetExtractionTargetDirectory(const core::String& fullFilePath) const
{
    constexpr core::StringView extension = ".zip";
    return fullFilePath.substr(0, fullFilePath.size() - extension.size());
}

ara::core::Future<void> VehiclePackageManagerImpl::TransferExit(const TransferIdType& id)
{
    ara::core::Future<void>::PromiseType promise;

    auto future = promise.get_future();
    auto packagePtr = packagesData_->GetItem(id);

    if (!packagePtr) {
        promise.SetError(VUcmErrc::kInvalidTransferId);
        return future;
    }

    //  TBD: This complete switch should disappear as soon as a (legacy) TransferExitReturnType is removed.
    const ara::ucm::libs::TransferExitReturnType transferExitResult = packagePtr->TransferExit();
    switch (transferExitResult) {
    case ara::ucm::libs::TransferExitReturnType::kSuccess:
        packagePtr->SetState(ara::ucm::SwPackageStateType::kTransferred);
        {
            if (CampaignStateFieldReplicaEqual(CampaignStateType::kVehiclePackageTransferring)) {
                log_.LogDebug() << "transferExit has been called on a VehiclePackage";

                const auto packagePath = packagesData_->GetItem(id)->GetPackageFilename();
                const core::String extractionDirectory = GetExtractionTargetDirectory(packagePath);

                constexpr auto vpManifestName = "ucm_vpm_simple.arxml";

                const ara::core::String vehiclePackageManifestPath = extractionDirectory + "/" + vpManifestName;

                const auto validationResult = headerParser_->ValidateHeader(packagePath, info_);

                if (validationResult.HasValue() == false) {
                    log_.LogInfo() << "Header validation failed";
                    promise.SetError(validationResult.Error());
                    return future;
                }
                if (!boost::filesystem::exists(extractionDirectory.c_str())) {
                    boost::filesystem::create_directory(extractionDirectory.c_str());
                }
                // Decompress the data into a ARXML file
                if (headerParser_->DecompressVehiclePackage(vehiclePackageManifestPath) == false) {
                    promise.SetError(VUcmErrc::kUnsupportedPackageFormat);
                    return future;
                }
                fsm_->subordinates_->GetUcmSubsInfo();
                auto ucmIdClusterInfo = fsm_->subordinates_->GetUcmIdAndClustersInfo();
                ara::core::Result<std::unique_ptr<VehiclePackage>> parseResult
                    = parser_->ParseVehiclePackage(vehiclePackageManifestPath,
                        swpNameToTidForTransfer_,
                        swpToTransferToSubordinateCounter_,
                        swpToProcessCounter_,
                        ucmIdClusterInfo);

                if (parseResult.HasValue()) {
                    vehiclePackageParsed_ = std::move(parseResult).Value();
                    std::tie(listOfSwpToBeTransferred_, listOfSwpToBeProcessed_) = vehiclePackageParsed_->SwpNameList();
                    swpToTransferToSubordinateCounter_ = listOfSwpToBeTransferred_.size();
                    totalSwpToTransferToSubordinateCounter_ = swpToTransferToSubordinateCounter_;
                    swpToProcessCounter_ = listOfSwpToBeProcessed_.size();
                    totalSwpToProcessCounter_ = swpToProcessCounter_;
                    listOfUcmIds_ = vehiclePackageParsed_->UcmIdList();
                    ucmSubCounter_ = listOfUcmIds_.size();
                    fsm_->subordinates_->numberOfUcmSubs_ = ucmSubCounter_;
                    vehiclePackageParsed_->ReadSwpkgDescriptionFromManifest();
                    vehiclePackageParsed_->ReadNotificationAndApprovalInfo();
                    if (!vehiclePackageParsed_->ValidateMissingDependency()) {
                        log_.LogError() << "Dependency Check failed";
                        promise.SetError(VUcmErrc::kMissingDependencies);
                        return future;
                    }
                } else {
                    log_.LogError() << ara::core::String(__func__)
                            + "failed to parse the vehicle package manifest in session"
                                    << std::to_string(id);
                    /// @uptrace{SWS_VUCM_01248, 9270d4f5c3c8a75c5733c1fa690f953c13c0a955}
                    campaignSnapshot_.campaignResolution.push_back(
                        UCMMasterResolutionType::kInvalidVehiclePackageManifest);
                    promise.SetError(parseResult.Error());
                    return future;
                }

                if (cancelledCampaignFlag_) {
                    // There is no specific error return for transfer if cancel happens
                    log_.LogInfo() << "Campaign has been requested to be cancelled";
                    fsm_->process_event(EvCancelCampaign());
                    promise.set_value();
                    return future;
                }

                // No exception detected, proceeds
                // go to VPM SoftwarePackage_Transferring state as per SWS_UCM_01222
                if (fsm_) {
                    fsm_->process_event(EvTransferExit());
                }

                if (cancelledCampaignFlag_
                    && CampaignStateFieldReplicaEqual(CampaignStateType::kVehiclePackageTransferring)) {
                    // if cancel has been requested, go to Cancelling
                    log_.LogInfo() << "Campaign has been requested to be cancelled";
                    fsm_->process_event(EvCancelCampaign());
                    promise.set_value();
                    return future;
                } else if (CampaignStateFieldReplicaEqual(CampaignStateType::kSoftwarePackage_Transferring)) {
                    // if transition succedeed, return
                    swpToTransferToMasterCounter_ = listOfSwpToBeTransferred_.size();
                    promise.set_value();
                    return future;
                } else {
                    // if failed because dependencies or resources the campaign is aborted
                    log_.LogInfo() << "Campaign is aborted, cancelling";
                    fsm_->process_event(EvCancelCampaign());
                    promise.SetError(VUcmErrc::kOperationNotPermitted);
                    return future;
                }
                // it is possible to receive a transferExit call for a SWP while being in kProcessing state
            } else if (CampaignStateFieldReplicaEqual(CampaignStateType::kSoftwarePackage_Transferring)
                || CampaignStateFieldReplicaEqual(CampaignStateType::kProcessing)) {
                log_.LogDebug() << "transferExit has been called on a SoftwarePackage";
                if (cancelledCampaignFlag_) {
                    // There is no specific error return for transfer if cancel happens
                    log_.LogInfo() << "Campaign has been requested to be cancelled";
                    fsm_->process_event(EvCancelCampaign());
                    promise.set_value();
                    return future;
                }
                assert(swpToTransferToMasterCounter_ > 0);
                --swpToTransferToMasterCounter_;
                if (swpToTransferToMasterCounter_ == 0) {
                    allSwpsReceived_ = true;
                    log_.LogDebug() << "all Software Packages of the campaign has been received by UCM Master";
                    log_.LogInfo() << "Starting update campaign...";
                }
                promise.set_value();
                return future;
            } else {
                promise.SetError(VUcmErrc::kOperationNotPermitted);
                return future;
            }
        }
        break;
    case ara::ucm::libs::TransferExitReturnType::kInsufficientData:
        promise.SetError(VUcmErrc::kInsufficientData);
        break;
    case ara::ucm::libs::TransferExitReturnType::kPackageInconsistent:
        promise.SetError(VUcmErrc::kPackageInconsistent);
        break;
    case ara::ucm::libs::TransferExitReturnType::kInvalidTransferId:
        promise.SetError(VUcmErrc::kInvalidTransferId);
        break;
    case ara::ucm::libs::TransferExitReturnType::kOperationNotPermitted:
        promise.SetError(VUcmErrc::kOperationNotPermitted);
        break;
    default:
        promise.SetError(VUcmErrc::kOperationNotPermitted);
        break;
    }

    return future;
}

ara::core::Future<void> VehiclePackageManagerImpl::DriverApproval(const bool approval)
{
    ara::core::Future<void>::PromiseType promise;

    std::lock_guard<std::mutex> guard(approvalMutex_);
    hasResponded_ = true;
    approvalAnswer_ = approval;

    promise.set_value();
    return promise.get_future();
}

ara::core::Future<void> VehiclePackageManagerImpl::ReportUnsupportedSafetyConditions(
    const VehicleConditionCollectionType& unsupportedSafetyConditions)
{
    std::stringstream sstream;
    sstream << "Unsupported safety conditions list:";
    for (std::size_t index = 0; index < unsupportedSafetyConditions.size(); ++index) {
        sstream << index + 1 << ". " << unsupportedSafetyConditions[index].condition;
    }
    log_.LogInfo() << sstream.str();

    campaignSnapshot_.campaignResolution.push_back(UCMMasterResolutionType::kUnsupportedSafetyCondition);
    ara::core::Future<void>::PromiseType promise;
    fsm_->process_event(EvCancelCampaign());
    return promise.get_future();
}

ara::core::Future<void> VehiclePackageManagerImpl::DeleteTransfer(const TransferIdType& id) const
{
    ara::core::Promise<void> promise;
    const auto getItemResult = packagesData_->GetItem(id);

    if (!getItemResult) {
        promise.SetError(VUcmErrc::kInvalidTransferId);
        return promise.get_future();
    }

    const auto result = getItemResult->DeleteTransfer();

    if (result == ara::ucm::libs::DeleteTransferReturnType::kSuccess) {
        packagesData_->DeleteItem(id);
        promise.set_value();
    }

    return promise.get_future();
}

bool VehiclePackageManagerImpl::DeleteAllTransfers() const
{
    packagesData_->IterateItems(
        [&](const std::pair<TransferIdType, std::shared_ptr<ara::ucm::libs::SoftwarePackageData>> pair) {
            auto transferID = pair.first;
            pair.second->DeleteTransfer();
            const auto result = pair.second->DeleteTransfer();

            if (result == ara::ucm::libs::DeleteTransferReturnType::kSuccess) {
                packagesData_->DeleteItem(transferID);
            }
        });

    return true;
}

ara::core::Future<GetSwPackageDescriptionOutput> VehiclePackageManagerImpl::GetSwPackageDescription() const
{
    ara::core::Promise<GetSwPackageDescriptionOutput> promise;
    GetSwPackageDescriptionOutput out;

    if (vehiclePackageParsed_) {
        std::transform(vehiclePackageParsed_->swPackages_.begin(),
            vehiclePackageParsed_->swPackages_.end(),
            std::back_inserter(out.packages),
            [](const auto& packageMetadata) -> ara::vucm::SwPackageDescType {
                return {{packageMetadata.name, packageMetadata.version},
                    packageMetadata.packageAction,
                    packageMetadata.duration};
            });
        log_.LogInfo() << ara::core::String(__func__) << "succeeded";
    } else {
        log_.LogWarn() << ara::core::String(__func__) << "vehiclePackageParsed_ is not available yet";
    }
    promise.set_value(out);
    return promise.get_future();
}

void VehiclePackageManagerImpl::GetSwProcessProgress(CallId callId) const
{
    ara::core::String callDescription = calls::getText(callId);
    if (fsm_) {
        fsm_->process_event(EvGetSwProcessProgress(callId));
    } else {
        log_.LogError() << callDescription << "fails to execute, because FSM is not set";

        // standardized error reporting
        {
            if (calls::vda::GetSwProcessProgress::finalizeWithError(
                    callId, ara::vucm::VUcmErrc::kOperationNotPermitted)) {
                log_.LogError() << callDescription << "returns kOperationNotPermitted";
            } else {
                log_.LogError() << callDescription
                                << "failed to return kOperationNotPermitted, because promise is not available";
            }
        }
        calls::removeText(callId);
    }
}

void VehiclePackageManagerImpl::GetSwTransferToUCMMasterProgress(CallId callId) const
{
    ara::core::String callDescription = calls::getText(callId);
    if (fsm_) {
        fsm_->process_event(EvGetSwTransferToUCMMasterProgress(callId));
    } else {
        log_.LogError() << callDescription << "fails to execute, because FSM is not set";

        // standardized error reporting
        if (calls::vda::GetSwTransferToUCMMasterProgress::finalizeWithError(
                callId, ara::vucm::VUcmErrc::kOperationNotPermitted)) {
            log_.LogError() << callDescription << "returns kOperationNotPermitted";
        } else {
            log_.LogError() << callDescription
                            << "failed to return kOperationNotPermitted, because promise is not available";
        }
        calls::removeText(callId);
    }
}

ara::core::Map<String, String> VehiclePackageManagerImpl::GetNotificationAndApprovalInfo() const
{
    // Reading if approval is needed from manifest

    if (!vehiclePackageParsed_) {
        log_.LogWarn() << "vehiclePackageParsed_ is not available yet";
        return {};
    }

    return vehiclePackageParsed_->notificationToApproval_;
}

ara::core::Future<Skeleton::GetCampaignHistoryOutput> VehiclePackageManagerImpl::GetCampaignHistory(
    const std::uint64_t timestampGE,
    const std::uint64_t timestampLT) const
{
    const ara::core::Result<UCMHistoryVectorType> ucmSubsHistory
        = fsm_->subordinates_->GetUcmSubsHistory(timestampGE, timestampLT);
    ara::core::Future<Skeleton::GetCampaignHistoryOutput>::PromiseType promise;
    if (!ucmSubsHistory.HasValue()) {
        log_.LogError() << "GetCampaignHistory failed";
        promise.SetError(ucmSubsHistory.Error());
        return promise.get_future();
    }

    log_.LogInfo() << ara::core::String(__func__) << "succeeded";

    Skeleton::GetCampaignHistoryOutput campaignHistory;
    CampaignHistoryType thisCampaignHistory;
    thisCampaignHistory.historyVector = ucmSubsHistory.Value();
    thisCampaignHistory.campaignResult = campaignSnapshot_;
    campaignHistory.campaignHistory.push_back(thisCampaignHistory);

    promise.set_value(campaignHistory);
    return promise.get_future();
}

void VehiclePackageManagerImpl::ResetHasResponded()
{
    std::lock_guard<std::mutex> guard(approvalMutex_);
    hasResponded_ = false;
}

void VehiclePackageManagerImpl::CampaignStateFieldTransition(CampaignStateType state)
{
    if (updateCampaignStateField_) {
        updateCampaignStateField_(state);
        log_.LogDebug() << "VDA::CampaignState:" << ToString(campaignStateFieldReplica_)  //
                        << "->" << ToString(state);
    }
    std::unique_lock<std::mutex> lck(masterSubsSyncElements_.campaignStateFieldReplicaMutex_);
    campaignStateFieldReplica_ = state;
}

void VehiclePackageManagerImpl::TransferStateFieldTransition(TransferStateType state)
{
    if (updateTransferStateField_) {
        updateTransferStateField_(state);
        const ara::core::String stateString{[](TransferStateType lambdaState) -> ara::core::String {
            switch (lambdaState) {
            case TransferStateType::kIdle:
                return "kIdle";
            case TransferStateType::kSyncing:
                return "kSyncing";
            case TransferStateType::kTransferring:
                return "kTransferring";
            case TransferStateType::kUpdating:
                return "kUpdating";
            case TransferStateType::kCancelling:
                return "kCancelling";
            default:
                return ara::core::String("UNKNOWN campaign state=") + std::to_string(static_cast<int>(lambdaState));
            }
        }(state)};
        log_.LogDebug() << "sets TransferState =" << stateString;
    }
}

void VehiclePackageManagerImpl::ApprovalRequiredFieldTransition(bool approval)
{
    log_.LogDebug() << "VDA::ApprovalRequired:" << approvalRequiredFieldReplica_ << "->" << approval;
    approvalRequiredFieldReplica_ = approval;
    updateApprovalRequiredField_(approval);
}

/// @uptrace{SWS_VUCM_01118, fe3a7d2f943422a1d1f3baca7b5dc84cd866a88f}
bool VehiclePackageManagerImpl::NoApprovalNeeded(ara::core::String step)
{
    const auto notification = GetNotificationAndApprovalInfo();
    const auto it = notification.find(step);
    if (it != notification.end() && it->second == "true") {
        // Approval from driver is required by VPM for the step
        log_.LogInfo() << "driver approval is required for the" << step;
        return false;
    } else {
        // No approval needed
        log_.LogInfo() << "driver approval is not required for the" << step;
        return true;
    }
}

bool VehiclePackageManagerImpl::GetApproval(ara::core::String step)
{
    log_.LogInfo() << "requesting the approval for the" << step;
    ApprovalRequiredFieldTransition(true);

    log_.LogInfo() << "waiting for driver approval for the" << step;
    // launch itm timeout
    auto expired = std::async(std::launch::async, &Timeout);
    int counter = 1;
    // if run is itm mode, the timeout ends the waiting for driver approval
    while (!itm_ || expired.wait_for(std::chrono::milliseconds(250)) == std::future_status::timeout) {

        if (counter % 20 == 0) {
            log_.LogInfo() << "still waiting for driver approval for the" << step;
        }

        if (hasResponded_) {
            log_.LogInfo() << "driver responded for the" << step;
            ResetHasResponded();
            ApprovalRequiredFieldTransition(false);

            if (!approvalAnswer_) {
                log_.LogInfo() << "Driver rejected the" << step;
                return false;
            } else {
                log_.LogInfo() << "Driver approved the" << step;
                return true;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
        counter++;
    }
    log_.LogDebug() << "Driver has not responded to" << step << "before itm timeout";
    return false;
}

bool VehiclePackageManagerImpl::IsProcessingStarted() const
{
    if (vehiclePackageParsed_) {
        return (vehiclePackageParsed_->IsProcessingStarted());
    }
    return false;
}

bool VehiclePackageManagerImpl::IsVehicleChecksFailing() const
{
    /// TODO: implement this method
    return false;
}

bool VehiclePackageManagerImpl::CampaignStateFieldReplicaEqual(const CampaignStateType state)
{
    std::lock_guard<std::mutex> ulck(masterSubsSyncElements_.campaignStateFieldReplicaMutex_);
    return (campaignStateFieldReplica_ == state);
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
