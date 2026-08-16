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

#ifndef VEHICLE_PACKAGE_MANAGER_SUBORDINATES_H
#define VEHICLE_PACKAGE_MANAGER_SUBORDINATES_H

#include "vehicle_package_manager_impl.h"  // VehiclePackageManagerImpl

namespace ara
{
namespace log
{
class Logger;
}
namespace vucm
{
namespace vpkgmgr
{

using ara::core::Promise;
using ara::vucm::VehiclePackageManagement;
using SwClusterInfoVectorType = ara::core::Vector<ara::ucm::SwClusterInfoType>;

class Subordinates
{

public:
    Subordinates(const VpmStateMachine& owner, const ara::core::String& logPrefix, log::Logger& log);

    virtual ~Subordinates();

    /// @brief Get Swclusters name, version and state from Ucm subordinates
    ///
    /// @returns nothing
    virtual void GetUcmSubsInfo();

    /// @brief returns the Software Packages that are part of current campaign handled by UCM Master
    ///
    /// @return List of Software Packages
    ///
    virtual ara::core::Vector<ara::ucm::SwPackageInfoType> GetSwPackages() const;

    /// @brief Get the History of all UCM subordinates
    ///
    /// @returns an aggegation of all UCM subordinates' History
    ///
    /// @uptrace{SWS_VUCM_01247, 309ed7ab09a5c5cfedc71a758e82125765a6d7bf}
    virtual ara::core::Result<UCMHistoryVectorType> GetUcmSubsHistory(const std::uint64_t timestampGE,
        const std::uint64_t timestampLT) const;

    virtual void GetSwClusterInfo(Promise<VehiclePackageManagement::GetSwClusterInfoOutput> promise) const;
    virtual void GetSwClusterInfo(Promise<VehicleDriverApplicationInterface::GetSwClusterInfoOutput> promise) const;

    /// @brief A function to return software cluster and ucm id of all available subordinates
    ///
    /// @returns software cluster and ucm identifier information of all available subordinates available
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> GetUcmIdAndClustersInfo();

    /// @uptrace{SWS_VUCM_01217, d012721a2bc8fc3bee5381d47461002501b6b862}
    /// @brief check whether all UCM subordinates of the current campaign are in kReady state
    virtual bool IsAllCurrentStatusReady() const;
    /// @brief check whether all UCM subordinates of the current campaign are in kActivated state
    virtual bool IsAllCurrentStatusActivated() const;
    /// @brief check whether all UCM subordinates of the current campaign are in kIdle state
    virtual bool IsAllCurrentStatusIdle() const;
    /// @brief check wather a sunbordinate is in Rolling back state
    virtual bool IsAnyRollback();
    /// @brief total number of UCM Subordinates present in this campaign
    uint32_t numberOfUcmSubs_ = 0;

protected:
    /// remains in protected because it is needed by SubordinatesMock for testing purpose
    ara::core::Vector<ara::ucm::SwClusterInfoType> swClusterInfos_;

    ///@brief Stores software cluster and ucm identifier information of all available subordinates available
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo;

    /// @brief Used to allow Subordinates instance to access the members of the VPM that instantiated it
    const VpmStateMachine& owner_;

    /// @brief Logger for logging errors
    ara::core::String const logPrefix_;
    log::Logger& log_;

private:
    // TBD: list of UCM ID and service instance should be made
    ara::core::Map<ara::core::String, std::shared_ptr<ara::ucm::proxy::PackageManagementProxy>> idList_;

    bool IsCurrentStatus(const ara::ucm::PackageManagementStatusType status) const;
};
}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // VEHICLE_PACKAGE_MANAGER_SUBORDINATES_H
