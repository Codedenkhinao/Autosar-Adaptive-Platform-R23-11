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

#ifndef ARA_UCM_VPKGMGR_IMPL_H_
#define ARA_UCM_VPKGMGR_IMPL_H_

#include "ara/core/result.h"
#include "ara/core/error_code.h"
#include "ara/core/map.h"
#include "ara/core/vector.h"
#include "transfer/map_of_serial_id_to_ptr.h"  // TransferIdToSoftwarePackageFactory
#include "transfer/serial_id_generator.h"
#include "extraction/lib_poco_zip_extractor.h"  // LibPocoZipExtractor
#include "vehicle_package_parser.h"  // ara::vucm::vpkgmgr::VehiclePackageParser
#include "master_subs_sync_elements.h"
#include "parsing/vehicle_package_container.h"
#include "vehicle_package_manager.h"
#include "vehicle_driver_application/vehicle_driver_application_interface.h"

#include "ara/vucm/impl_type_swpackagedescvectortype.h"
#include "calls.h"
#include "vpm_internal_info.h"

namespace ara
{
namespace log
{
class Logger;
}
namespace vucm
{
namespace libs
{
class SoftwarePackageData;
class SoftwarePackageExtractor;
}  // namespace libs

namespace vpkgmgr
{

struct VpmStateMachine;
class Subordinates;
using ara::vucm::SwNameVersionVectorType;
using ara::vucm::TransferStateType;
using ara::vucm::CampaignStateType;
using ara::ucm::SwNameType;
using ara::ucm::ByteVectorType;
using ara::ucm::TransferIdType;
using ara::ucm::SwClusterInfoVectorType;
using ara::ucm::SwPackageInfoVectorType;
using ara::vucm::VehiclePackageManagement;
using ara::vucm::SwPackageDescVectorType;
using ara::core::Promise;
using Skeleton = ara::vucm::skeleton::VehiclePackageManagementSkeleton;
using TransferStartOutput = Skeleton::TransferStartOutput;
using TransferVehiclePackageOutput = Skeleton::TransferVehiclePackageOutput;

using GetSwPackageDescriptionOutput = ara::vucm::VehicleDriverApplicationInterface::GetSwPackageDescriptionOutput;
using GetSwProcessProgressOutput = ara::vucm::VehicleDriverApplicationInterface::GetSwProcessProgressOutput;
using GetSwTransferToUCMMasterProgressOutput
    = ara::vucm::VehicleDriverApplicationInterface::GetSwTransferToUCMMasterProgressOutput;

class VehiclePackageParser;
class VehiclePackageManagerImpl
{
public:
    VehiclePackageManagerImpl(core::String temporaryDirectory,
        ara::core::String const& logPrefix,
        log::Logger& log,
        const ara::ucm::libs::Filesystem& fs);
    // for testing purpose
    VehiclePackageManagerImpl(core::String temporaryDirectory,
        ara::core::String const& logPrefix,
        log::Logger& log,
        std::unique_ptr<VpmStateMachine> fsm,
        const ara::ucm::libs::Filesystem& fs);
    VehiclePackageManagerImpl(std::function<void(CampaignStateType const& newStatus)>&& updateCampaignStateField,
        std::function<void(TransferStateType const& newStatus)>&& updateTransferStateField,
        std::function<void(bool isApprovalRequired)>&& updateApprovalRequiredField,
        std::function<void(const VehicleConditionCollectionType&)>&& updateSafetyConditionsField,
        std::unique_ptr<VehiclePackageParser> softwarePackageParser,
        const ara::ucm::libs::Filesystem& fs,
        std::unique_ptr<ara::ucm::libs::TransferIdToSoftwarePackageFactory> packagesData,
        core::String temporaryDirectory,
        ara::core::String const& logPrefix,
        log::Logger& log,
        bool execMode,
        const VPMInternalInfo& info);
    virtual ~VehiclePackageManagerImpl();

    /// @brief Start the Campaign
    /// @uptrace{SWS_VUCM_01109, fdd368ecd52aef4dcc0b8ed0eec8748abce0a76e}
    /// @uptrace{SWS_VUCM_01003}
    /// @uptrace{SWS_VUCM_01246}
    virtual void StartUpdateCampaign();

    /// @brief Campaign abort initiated from driver interface
    /// @param disableCampaign flag to prevent vpm to start a new campaign
    virtual void CancelCampaign(ara::core::Future<void>::PromiseType promise, const bool disableCampaign);

    // Transfer
    virtual ara::core::Future<TransferStartOutput> TransferStart(const SwNameType& SoftwarePackageName);

    /// @brief Start the transfer of a Vehicle Package.
    /// Transfer Id for subsequent calls to TransferData will be generated
    /// and returned as a part of TransferVehiclePackageOutput.
    ///
    /// @param size Size (in bytes) of the Vehicle Package to be transferred.
    ///
    /// @return The future that contains the result of the transfer start operation
    /// (transfer id generated for this operation or error code).
    ///
    /// @uptrace{SWS_VUCM_01018, 2d1934fe892c54ec0b1faeda7f24c0a5e40453f6}
    virtual ara::core::Future<TransferVehiclePackageOutput> TransferVehiclePackage(const std::uint64_t& size);

    /// @brief Block-wise transfer of either a Vehicle Package or Software Package.
    ///
    /// @param id Transfer ID of the currently running request.
    /// @param data Data block of the package.
    /// @param blockCounter Block counter of the current block.
    ///
    /// @return The result of transferring current data block, which specifies it
    /// has been successfully transferred.
    /// TODO: Implement retry strategies AR-115917
    /// @uptrace{SWS_VUCM_01020}
    virtual ara::core::Future<void> TransferData(const TransferIdType& id,
        const ByteVectorType& data,
        const std::uint64_t& blockCounter) const;

    /// @brief Finish the transfer of of either a Vehicle Package or Software Package.
    ///
    /// @param id Transfer ID of the currently running request.
    ///
    /// @return The result of finishing this package transfer, which specifies it
    /// has been successfully transferred.
    virtual ara::core::Future<void> TransferExit(const TransferIdType& id);

    /// @brief inform UCM Master of the driver’s notification resolution (approve or reject)
    /// @param approval Driver’s notification resolution
    ara::core::Future<void> DriverApproval(const bool approval);

    /// @brief Called by Adaptive Application to inform UCM Master on all unsupported safety conditions
    /// @param unsupportedSafetyConditions The list of all unsupported safety conditions
    ara::core::Future<void> ReportUnsupportedSafetyConditions(
        const VehicleConditionCollectionType& unsupportedSafetyConditions);

    virtual ara::core::Future<void> DeleteTransfer(const TransferIdType& id) const;

    /// @brief Returns a list of SoftwareClusters that are in state kPresent.
    ///
    /// @return List of installed SoftwareClusters that are in state kPresent.
    ///
    virtual void GetSwClusterInfo(ara::core::Promise<VehiclePackageManagement::GetSwClusterInfoOutput> promise) const;
    virtual ara::core::Future<VehicleDriverApplicationInterface::GetSwClusterInfoOutput> GetSwClusterInfo() const;

    /// @brief returns the Software Packages that are part of current campaign handled by UCM Master
    ///
    /// @return List of Software Packages
    ///
    virtual ara::core::Vector<ara::ucm::SwPackageInfoType> GetSwPackages() const;

    /// @brief This method retrieve the general information of the Software Packages of the current campaign
    ///
    /// @return List of Software Packages
    ///
    ara::core::Future<GetSwPackageDescriptionOutput> GetSwPackageDescription() const;

    /// @brief Retrieves the progress 0-100 value of the processing of the campaign
    /// @param id promise identifier
    ///
    void GetSwProcessProgress(CallId callId) const;

    /// @brief Retrieves the progress 0-100 value of the transferring of the campaign
    /// @param id promise identifier
    ///
    void GetSwTransferToUCMMasterProgress(CallId callId) const;

    /// @brief
    ///
    /// @return
    ///
    core::String GetExtractionTargetDirectory(const core::String& fullFilePath) const;

    /// @brief Retrieve notification and approval information from the vehicle package manifest
    ///
    /// @return A map of the notification and approval information
    virtual ara::core::Map<String, String> GetNotificationAndApprovalInfo() const;

    /// @brief Getter method to retrieve all actions that have been performed by UCM Master.
    ///
    /// @param timestampGE Earliest timestamp (inclusive).
    /// @param timestampLT Latest timestamp (exclusive)
    ///
    /// @return A structure of CampaignError and vector of History.
    ///
    /// @uptrace{SWS_VUCM_01247, 309ed7ab09a5c5cfedc71a758e82125765a6d7bf}
    virtual ara::core::Future<Skeleton::GetCampaignHistoryOutput> GetCampaignHistory(const std::uint64_t timestampGE,
        const std::uint64_t timestampLT) const;
    /// @brief Deletes all the transfer ids in memory
    ///
    bool DeleteAllTransfers() const;

    /// @brief Sets hasResponded_ to false
    ///
    /// @uptrace{SWS_VUCM_01203, abe0d6925f1d853cfaf0f6fd19fcddb8db7fa535}
    void ResetHasResponded();

    /// @brief Updates the CampaignState field
    void CampaignStateFieldTransition(CampaignStateType state);

    /// @brief Updates the TransferState field
    void TransferStateFieldTransition(TransferStateType state);

    /// @brief Updates the ApprovalRequired field
    void ApprovalRequiredFieldTransition(bool isApprovalRequired);

    /// @brief Checks if approval is required
    /// @param step the name of the step to be checked
    /// @return true if approval is not required, false otherwise
    virtual bool NoApprovalNeeded(ara::core::String step);

    /// @brief Waits for the approval from user and returns the result
    /// @param step the name of the step to be checked
    /// @return true if user approves the request, false otherwise
    virtual bool GetApproval(ara::core::String step);

    /// @brief method to check the processing of at least one SWCL has started
    ///
    /// @return the result of this checks
    virtual bool IsProcessingStarted() const;

    /// @brief method to check the state of the vehicle after the activation
    ///
    /// @return the result of this checks
    virtual bool IsVehicleChecksFailing() const;

    /// @brief function used to update the safety states replica
    /// @param[in] the new safety states
    void UpdateSafetyStates(const ara::core::Optional<VehicleConditionCollectionType> safetyStates);

    /// @brief fsm of the vpm
    std::unique_ptr<VpmStateMachine> fsm_;
    void SetFsm(std::unique_ptr<VpmStateMachine> fsm);

    /// @brief Updates the CampaignState field
    std::function<void(CampaignStateType const& newStatus)> updateCampaignStateField_;

    /// @brief Updates the TransferState field
    std::function<void(TransferStateType const& newStatus)> updateTransferStateField_;

    /// @brief mutex and condition variable for driver approval waiting
    std::mutex approvalMutex_;

    /// @brief list of Software Packages to be requested to OTA Client
    ara::core::Vector<ara::ucm::SwNameVersionType> listOfSwpToBeTransferred_;

    /// @brief representation of the VehiclePackage of this campaign
    std::unique_ptr<VehiclePackage> vehiclePackageParsed_;

    /// @brief stores the driver answer to approval request
    bool approvalAnswer_ = false;

    /// @brief stores whether the driver has responded
    bool hasResponded_ = false;

    /// @brief The current number of Software Packages left to be transferred to UCM Subordinates
    std::atomic_uint32_t swpToTransferToSubordinateCounter_{0};

    /// @brief The total number of Software Packages left to be transferred by UCM Subordinates
    uint32_t totalSwpToTransferToSubordinateCounter_ = 1;

    /// @brief The current number of Software Packages left to be processed by UCM Subordinates
    std::atomic_uint32_t swpToProcessCounter_{0};

    /// @brief The total number of Software Packages left to be processed by UCM Subordinates
    uint32_t totalSwpToProcessCounter_ = 1;

    /// @brief a struct of all cond_var and related mutexes to sync between Campaign Threads, VPM Thread and
    /// Subordinates
    MasterSubsSyncElements masterSubsSyncElements_;

    /// @brief the replica of the current Campaign State status
    CampaignStateType campaignStateFieldReplica_;
    bool approvalRequiredFieldReplica_;
    ara::core::Optional<VehicleConditionCollectionType> safetyStatesReplica_;

    /// @brief the errors detected in the current campaign
    CampaignResultType campaignSnapshot_;

    /// @brief flag informing whether all Software Packages have been received by VPM
    bool allSwpsReceived_ = false;

    /// @brief flag informing whether an error happened during a Transfer Step
    bool transferringError_ = false;
    /// @brief flag informing whether an error happened during a Processing Step
    bool processingError_ = false;
    /// @brief flag informing whether an error happened during an Activating Step
    bool activatingError_ = false;
    /// @brief flag informing whether a new campaign has been started
    bool newCampaign_ = false;

    /// @brief It flags a cancel campaign request
    bool cancelledCampaignFlag_;

    /// @brief list of UCM IDs representing all UCM subordinates that UCM Master needs to reach for the current campaign
    ara::core::Vector<ara::core::String> listOfUcmIds_;

    const ara::ucm::libs::Filesystem fs_;

    /// @brief Compare CampaignStateField field value in a thread-safe fashion
    bool CampaignStateFieldReplicaEqual(const CampaignStateType state);

private:
    /// @brief Checks if the safety conditions are required for the specific rollout step.
    /// If so, waits for the safety states to be sent by VSM app via PublishSafetyStates function
    /// @return true if the vehicle is safe, false in case of timeout or if the safety states are never sent
    bool CheckVehicleSafetyState(const RolloutStep& rolloutStepInstance);

    /// @brief method used to check if the safety states are all "Safe"
    /// @return true if all the safety states are "Safe", false otherwise
    bool IsVehicleSafe() const;

    /// @brief Updates the ApprovalRequired field
    std::function<void(bool isApprovalRequired)> updateApprovalRequiredField_;

    /// @brief Updates the SafetyConditions field
    std::function<void(const VehicleConditionCollectionType& newSafetyStates)> updateSafetyConditionsField_;

    /// @brief Updates the SafetyStates field
    std::function<void(const VehicleConditionCollectionType&)> updateSafetyStatesField_;

    std::unique_ptr<VehiclePackageParser> parser_;
    std::unique_ptr<ara::ucm::libs::TransferIdToSoftwarePackageFactory> packagesData_;
    /// @brief represents the Kev-Value storage port of the VPM
    ara::ucm::libs::TransferStatusKvs kvs_;
    ara::ucm::libs::SoftwarePackageDataFactory factory_;
    core::String temporaryDirectory_;

    /// @brief Logger for logging errors
    log::Logger& log_ = ara::log::CreateLogger("IMPL", "Implementation", ara::log::LogLevel::kVerbose);

    /// @brief Stores Itm Mode switch
    bool itm_;
    /// @brief VehiclePackageContainer to parse and validate the vehicle package.
    std::unique_ptr<ara::vucm::vpkgmgr::VehiclePackageContainer> headerParser_{nullptr};

    ///@brief map used by the transfer actions to know on which TransferId to operate
    ara::core::Map<ara::core::String, TransferIdType> swpNameToTidForTransfer_;

    ara::ucm::libs::SerialIDGenerator<ara::ucm::TransferIdType> idGenerator_;
    ara::core::Optional<std::pair<ara::ucm::TransferIdType, std::shared_ptr<ara::ucm::libs::SoftwarePackageData>>>
        item_;

    /// @brief list of Software Packages to be processed by UCM Subordinates
    ara::core::Vector<ara::ucm::SwNameVersionType> listOfSwpToBeProcessed_;

    /// @brief The number of Software Packages left to be transferred to UCM Master
    uint32_t swpToTransferToMasterCounter_ = 0;

    /// @brief The number of UCM Subordinates present in this update campaign
    uint32_t ucmSubCounter_ = 0;

    VPMInternalInfo info_;
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_IMPL_H_
