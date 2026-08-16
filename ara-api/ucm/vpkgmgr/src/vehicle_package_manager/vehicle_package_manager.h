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

#ifndef ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_MANAGER_H_
#define ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_MANAGER_H_

#include "ara/log/logger.h"

#include "ara/vucm/vehiclepackagemanagement_skeleton.h"

#include "ara/vucm/impl_type_campaignstatetype.h"
#include "ara/ucm/packagemanagement_proxy.h"
#include "ara/vucm/impl_type_swpackagedescvectortype.h"

#include "ara/core/promise.h"
#include "ara/core/vector.h"

#include <vector>
#include <memory>

#include "rollout_step.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

using ara::vucm::SwNameVersionVectorType;
using ara::vucm::TransferStateType;
using ara::vucm::CampaignStateType;
using ara::vucm::VehicleConditionCollectionType;
using ara::ucm::SwNameType;
using ara::ucm::ByteVectorType;
using ara::ucm::TransferIdType;
using GetSwPackagesOutput = ara::ucm::PackageManagement::GetSwPackagesOutput;

class VehiclePackageManagerImpl;

class VehiclePackageManager : public ara::vucm::skeleton::VehiclePackageManagementSkeleton
{

public:
    VehiclePackageManager(std::unique_ptr<VehiclePackageManagerImpl>&& impl, com::InstanceIdentifier instance_id)
        : ara::vucm::skeleton::VehiclePackageManagementSkeleton(instance_id, ara::com::MethodCallProcessingMode::kEvent)
        , impl_{std::move(impl)}
        , currentTransferState_{TransferStateType::kIdle}
        , currentRequestedPackage_{ara::core::String("NONE"), "0.0.0"}
    {
        /// @uptrace{SWS_VUCM_01265, 4dd99293e2e2c02f26013005f1ab1a0e6f68cf1b}
        /// @uptrace{SWS_VUCM_01204, a97c08bd0521cbdafa77f16d0211d3d113594911}

        TransferState.Update(currentTransferState_);
        log_.LogDebug() << "[construction] updated TransferState to \"kIdle\"";

        RequestedPackage.Update(currentRequestedPackage_);
        log_.LogDebug() << "[construction] updated RequestedPackage" << currentRequestedPackage_.name << " "
                        << currentRequestedPackage_.version;

        VehicleConditionCollection.Update({});
        log_.LogDebug() << "[construction] VehicleCondition = []";

        currentCampaignState_ = CampaignStateType::kIdle;

        log_.LogDebug() << "[construction] interface is created with InstanceIdentifier =" << instance_id.ToString()  //
                        << "@" << static_cast<void*>(this);
    }

    ~VehiclePackageManager() = default;

    void ContinueVerificationIfNeeded();

    /// @brief Handle the message SwPackageInventory
    /// @param list of packages on backend, which are available to OTA
    /// @return list of packages the caller (OTA) shall send
    SwNameVersionVectorType DoSwPackageInventory(SwNameVersionVectorType available);

protected:
    /// @brief To allow a new campaign to start.
    ///
    ara::core::Future<void> AllowCampaign() override;

    /// @brief Computing the list of SWCLs to install.
    /// @param AvailableSoftwarePackages List of available Software Packages in Backend corresponding to VIN
    /// @return List of Software Packages to be sent to UCM Master
    ///
    /// @uptrace{SWS_VUCM_01103, 0ac7bb122c9d0074933df5591258de789fefab4b}
    ara::core::Future<SwPackageInventoryOutput> SwPackageInventory(
        const ::ara::vucm::SwNameVersionVectorType& AvailableSoftwarePackages) override;

    /// @brief Returns a list of SoftwareClusters that are in state kPresent.
    ///
    /// @return List of installed SoftwareClusters that are in state kPresent.
    ///
    /// @uptrace{SWS_VUCM_01101, 2ef3a0369239eb066aae636a6448273b5ec1e011}
    ara::core::Future<GetSwClusterInfoOutput> GetSwClusterInfo() override;

    ara::core::Future<GetVehicleUCMInfoOutput> GetVehicleUCMInfo() override;

    /// @brief returns the Software Packages that are part of current campaign handled by UCM Master
    ///
    /// @return List of Software Packages.
    ///
    /// @uptrace{SWS_VUCM_01119, 2e4efbbc92a79d75939b9cb2b6844f8518d7bfec}
    ara::core::Future<GetSwPackagesOutput> GetSwPackages() override;

    /// @brief Start the transfer of a Software Package.
    /// Transfer Id for subsequent calls to TransferData will be generated
    /// and returned as a part of TransferStartOutput.
    ///
    /// @param SoftwarePackageName short software package name to be transferred.
    ///
    /// @return The struct which contains the result of the transfer start operation
    /// and transfer id generated for this operation.
    ///
    /// @uptrace{SWS_VUCM_01014, 1933ea766ebae9b4b5945c41c1fcd8a62eec8405}
    ara::core::Future<TransferStartOutput> TransferStart(const SwNameType& SoftwarePackageName) override;

    /// @brief Start the transfer of a Vehicle Package.
    /// Transfer Id for subsequent calls to TransferData will be generated
    /// and returned as a part of TransferStartOutput.
    ///
    /// @param size Size (in bytes) of the Software Package to be transferred..
    ///
    /// @return The struct which contains the result of the transfer start operation
    /// and transfer id generated for this operation.
    ///
    /// @uptrace{SWS_VUCM_01011, cade525e43f10965269775249a2cd5a482d75f6b}
    /// @uptrace{SWS_VUCM_01017, 00f4e6ce28a762d98c45ad548778a1c86afbfbdb}
    /// @uptrace{SWS_VUCM_01201, cfa86d2d5e0668ba28e0b89f6a3c6558d84b55ef}
    /// @uptrace{SWS_VUCM_01018}
    ara::core::Future<TransferVehiclePackageOutput> TransferVehiclePackage(const std::uint64_t& size) override;

    /// @brief runs the complete campaign until it is over
    /// @param promise the promise of the TransferExit call which finalizes the VehiclePackage
    /// @param id the transfer id
    void RunCampaign(ara::core::Future<void>::PromiseType promise, const TransferIdType& id);

    /// @brief Block-wise transfer of a Vehicle or Software Package.
    ///
    /// @param id Transfer ID of the currently running request.
    /// @param data Data block of the Software Package.
    /// @param blockCounter Block counter of the current block.
    ///
    /// @return The result of transferring current data block, which specifies if the
    /// sw package has been successfully transferred.
    ///
    /// @uptrace{SWS_VUCM_01013, 15215906103717c691419f5019ae41ac376ee7b8}
    /// @uptrace{SWS_VUCM_01301}
    /// @uptrace{SWS_VUCM_01305}
    /// @uptrace{SWS_VUCM_01307}
    ara::core::Future<void> TransferData(const TransferIdType& id,
        const ByteVectorType& data,
        const std::uint64_t& blockCounter) override;

    /// @brief Finish the transfer of a Vehicle or Software Package.
    ///
    /// @param id Transfer ID of the currently running request.
    ///
    /// @return The result of finishing this sw package transfer, which specifies if the
    /// sw package has been successfully transferred.
    ///
    /// @uptrace{SWS_VUCM_01118, fe3a7d2f943422a1d1f3baca7b5dc84cd866a88f}
    /// @uptrace{SWS_VUCM_01015, 16c52a6d8a73039d050bd5e219fe7623ebbed52c}
    /// @uptrace{SWS_VUCM_01017, 00f4e6ce28a762d98c45ad548778a1c86afbfbdb}
    /// @uptrace{SWS_VUCM_01016, 5467f8ebc6e6bf58ec9d53f570ebbad55a345d8d}
    /// @uptrace{SWS_VUCM_00210, 03960071ab18ca6437c6af2b085acda0cc10290f}
    /// @uptrace{SWS_VUCM_01301}
    /// @uptrace{SWS_VUCM_01302}
    /// @uptrace{SWS_VUCM_01303}
    /// @uptrace{SWS_VUCM_01305}
    /// @uptrace{SWS_VUCM_01307}
    /// @uptrace{SWS_VUCM_01306, 33cd9d2a70ed96dc4a8acfe1ab278902187e2ed5}
    /// @uptrace{SWS_VUCM_01308}
    ara::core::Future<void> TransferExit(const TransferIdType& id) override;

    /// @brief Delete a transferred Vehicle or Software Package.
    ///
    /// @param id Transfer ID of a Vehicle or Software Package.
    ///
    /// @return The result of operation, which specifies if the
    /// request was successful.
    ara::core::Future<void> DeleteTransfer(const TransferIdType& id) override;

    /// @brief This method aborts an ongoing campaign processing of a Vehicle Package.
    ///
    /// @param disableCampaign To forbid new campaign.
    ///
    /// @uptrace{SWS_VUCM_01244, 4449006553e2ba737c11fe668e20eb5edcf254e4}
    /// @uptrace{SWS_VUCM_01270}
    /// @uptrace{SWS_VUCM_01271}
    /// @uptrace{SWS_VUCM_01273}
    ara::core::Future<void> CancelCampaign(const bool& disableCampaign) override;

    /// @brief Getter method to retrieve all actions that have been performed by UCM Master.
    ///
    /// @param timestampGE Earliest timestamp (inclusive).
    /// @param timestampLT Latest timestamp (exclusive)
    ///
    /// @return A structure of CampaignError and vector of History.
    ///
    /// @uptrace{SWS_VUCM_01247, 309ed7ab09a5c5cfedc71a758e82125765a6d7bf}
    /// @uptrace{SWS_VUCM_01269}
    /// TODO: This might be related to AR-111662 and AR-116516
    /// @uptrace{SWS_VUCM_01248, 9270d4f5c3c8a75c5733c1fa690f953c13c0a955}
    ara::core::Future<GetCampaignHistoryOutput> GetCampaignHistory(const std::uint64_t& timestampGE,
        const std::uint64_t& timestampLT) override;

private:
    /// @brief Aggregate the progress over all sub-UCMs involved
    /// @return Aggregated progress (0-100)
    uint8_t AggregateProgress();

    /// @brief Compile list of currently installed SWCs in all sub-UCMs
    void AggregateSwClusters();

    /// @brief Calculate dependencies from VehiclePackage input
    void ComputeDependencies();

    /// @brief Calculate updates based on SwPackageInventory input
    void ComputeUpdates();

    /// @brief Parse a vehicle package and create the rollout phases
    /// @return Vector of rollout steps
    void ParseVehiclePackage();

    /// @brief Compile results
    void ReportCampaign();

    /// @brief Smart pointer to the implementation class
    std::unique_ptr<VehiclePackageManagerImpl> impl_;

    // local copies just for logging, to track the current value.
    TransferStateType currentTransferState_;
    ara::ucm::SwNameVersionType currentRequestedPackage_;
    VehicleConditionCollectionType currentSafetyState_;

    /// @brief For logging errors related with ucm service.
    log::Logger& log_ = ara::log::CreateLogger("VPM", "VPM Service Interface", ara::log::LogLevel::kVerbose);

    /// @brief Holds the current Campaign state
    ara::vucm::CampaignStateType currentCampaignState_;
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_MANAGER_H_
