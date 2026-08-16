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

#ifndef ARA_UCM_VPKGMGR_VEHICLE_DRIVER_APPLICATION_H_
#define ARA_UCM_VPKGMGR_VEHICLE_DRIVER_APPLICATION_H_

#include "ara/log/logger.h"
#include "ara/vucm/vehicledriverapplicationinterface_skeleton.h"
#include "ara/core/promise.h"
#include "vehicle_package.h"
#include "vehicle_package_manager.h"
#include "vehicle_package_manager_impl.h"
#include "package_management_service/find_service.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

using ara::vucm::CampaignStateType;
using GetSwPackageDescriptionOutput = ara::vucm::VehicleDriverApplicationInterface::GetSwPackageDescriptionOutput;
/// @uptrace{SWS_VUCM_01268}
class VehicleDriverApplicationInterface : public ara::vucm::skeleton::VehicleDriverApplicationInterfaceSkeleton
{
public:
    explicit VehicleDriverApplicationInterface(com::InstanceIdentifier instance_id)
        : ara::vucm::skeleton::VehicleDriverApplicationInterfaceSkeleton(instance_id,
            ara::com::MethodCallProcessingMode::kEvent)
    {
        log_.LogDebug() << "interface is created with InstanceIdentifier =" << instance_id.ToString()  //
                        << "@" << static_cast<void*>(this);

        // @uptrace{SWS_VUCM_01117, b48f1829af402ea7cd296175471232c1b4be71f1}
        VehicleConditionCollection.Update({});
        log_.LogDebug() << "VehicleCondition = []";

        ApprovalRequired.Update(false);
        log_.LogDebug() << "ApprovalRequired = false";

        CampaignState.Update(CampaignStateType::kIdle);
        log_.LogDebug() << "CampaignState = kIdle";
    }

    ~VehicleDriverApplicationInterface() = default;

    /// @brief Set implementation for this interface
    ///
    /// @param implementation pointer
    void SetImplementation(VehiclePackageManagerImpl* implementation);

protected:
    /// @brief Allow a new campaign to start
    ///
    /// @return
    ///
    ara::core::Future<void> AllowCampaign() override;

    /// @brief This method aborts an ongoing campaign processing of a Vehicle Package.
    ///
    /// @param disableCampaign To forbid new campaign.
    ///
    /// @uptrace{SWS_VUCM_01244, 4449006553e2ba737c11fe668e20eb5edcf254e4}
    ara::core::Future<void> CancelCampaign(const bool& disableCampaign) override;

    /// @brief Called by Adaptive Application to inform UCM Master of the driver’s notification resolution
    ///
    /// @param Approval resolution to approve or reject
    /// @param SafetyStates computed by the Vehicle State Manager Adaptive Application
    ///
    /// @uptrace{SWS_VUCM_01105, 2b4469c6efaaef894e90aa4f23863d86f1d17b4f}
    ara::core::Future<void> DriverApproval(const bool& approval) override;

    /// @brief Called by Adaptive Application to inform UCM Master on all unsupported safety conditions
    /// @param unsupportedSafetyConditions The list of all unsupported safety conditions
    ara::core::Future<void> ReportUnsupportedSafetyConditions(
        const VehicleConditionCollectionType& unsupportedSafetyConditions) override;

    /// @brief Getter method to retrieve all actions that have been performed by UCM Master.
    ///
    /// @param timestampGE Earliest timestamp (inclusive)
    /// @param timestampLT Latest timestamp (exclusive)
    ///
    /// @return The history of all actions that have been performed by UCM Master.
    ///
    ara::core::Future<GetCampaignHistoryOutput> GetCampaignHistory(const std::uint64_t& timestampGE,
        const std::uint64_t& timestampLT) override;

    /// @brief This method retrieve the general information of the Software Clusters present in the Adaptive Platform
    ///
    /// @return List of Software Clusters
    ///
    ara::core::Future<GetSwClusterInfoOutput> GetSwClusterInfo() override;

    /// @brief returns the Software Packages that are part of current campaign handled by UCM Master
    ///
    /// @return List of Software Packages
    ///
    /// @uptrace{SWS_VUCM_01120, 59a3badac3c6eb18e81891055e16af6c1ef272da}
    ara::core::Future<GetSwPackageDescriptionOutput> GetSwPackageDescription() override;

    /// @brief Get the progress (0 - 100%) of the currently package processing.
    ///
    /// @return The progress of the current package processing
    ///
    ara::core::Future<GetSwProcessProgressOutput> GetSwProcessProgress() override;

    /// @brief Get the progress (0 - 100%) of the current package transferring to UCM master.
    ///
    /// @return The progress of the current transfer
    ///
    ara::core::Future<GetSwTransferToUCMMasterProgressOutput> GetSwTransferToUCMMasterProgress() override;

    /// @brief Get the progress (0 - 100%) of the current package transferring to UCM subordinates.
    ///
    /// @return The progress of the current transfer
    ///
    ara::core::Future<GetSwTransferToUCMProgressOutput> GetSwTransferToUCMProgress() override;

private:
    /// @brief Non-owning pointer to the implementation class
    ///
    /// Please note that safety is not guaranteed as it is an "auxiliary" class.
    VehiclePackageManagerImpl* impl_ = nullptr;

    log::Logger& log_ = ara::log::CreateLogger("VDA", "VDA Service Interface", ara::log::LogLevel::kVerbose);
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_VEHICLE_DRIVER_APPLICATION_H_
