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

#include <algorithm>  // std::copy
#include "find_service.h"  // GetAllPackageManagementServicesUnlocked

#include "ara/log/logger.h"
#include "subordinates.h"
#include "vpm_state_machine.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

using namespace std::string_literals;

using ara::ucm::SwPackageInfoVectorType;
using ara::ucm::SwPackageStateType;
using GetSwClusterInfoOutput = VehiclePackageManagement::GetSwClusterInfoOutput;

Subordinates::Subordinates(const VpmStateMachine& owner, const ara::core::String& logPrefix, log::Logger& log)
    : owner_{owner}
    , logPrefix_{logPrefix}
    , log_{log}
{ }

Subordinates::~Subordinates() = default;

static ara::core::String SwClusterStateTypeToString(ara::ucm::SwClusterStateType state)
{
    switch (state) {
    case ara::ucm::SwClusterStateType::kPresent:
        return "kPresent"s;
    case ara::ucm::SwClusterStateType::kAdded:
        return "kAdded"s;
    case ara::ucm::SwClusterStateType::kUpdating:
        return "kUpdating"s;
    case ara::ucm::SwClusterStateType::kRemoved:
        return "kRemoved"s;
    default:
        return "Unknown"s;
    }
}

void Subordinates::GetSwClusterInfo(Promise<GetSwClusterInfoOutput> promise) const
{
    GetSwClusterInfoOutput out;
    out.swInfo = swClusterInfos_;

    ara::core::String resultString;
    for (auto const& info : swClusterInfos_) {
        resultString += "{"s + info.name + ","s + info.version + ","s + SwClusterStateTypeToString(info.state) + "}"s;
    }
    log_.LogInfo() << logPrefix_ << ara::core::String(__func__) << "returns" << resultString;

    promise.set_value(out);
}

void Subordinates::GetSwClusterInfo(Promise<VehicleDriverApplicationInterface::GetSwClusterInfoOutput> promise) const
{
    VehicleDriverApplicationInterface::GetSwClusterInfoOutput out;
    out.swInfo = swClusterInfos_;

    ara::core::String resultString;
    for (auto const& info : swClusterInfos_) {
        resultString += "{"s + info.name + ","s + info.version + ","s + SwClusterStateTypeToString(info.state) + "}"s;
    }
    log_.LogInfo() << logPrefix_ << ara::core::String(__func__) << "returns" << resultString;

    promise.set_value(out);
}

ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>>
Subordinates::GetUcmIdAndClustersInfo()
{
    return ucmIdClusterInfo;
}
static ara::core::String SwPackageInfoTypeToString(ara::ucm::SwPackageInfoType const& value)
{
    return "{name="s + value.name + ",version="s + value.version + ",id="s + std::to_string(value.transferId)
        + ",bytesReceived="s + std::to_string(value.consecutiveBytesReceived) + ",blocksReceived="s
        + std::to_string(value.consecutiveBlocksReceived) + ",state="s +
        [=](SwPackageStateType type) {
            switch (type) {
            case SwPackageStateType::kTransferring:
                return "Transferring"s;
            case SwPackageStateType::kTransferred:
                return "Transferred"s;
            case SwPackageStateType::kProcessing:
                return "Processing"s;
            case SwPackageStateType::kProcessed:
                return "Processed"s;
            default:
                return "Unknown"s;
            };
        }(value.state)
        + "}"s;
}

SwPackageInfoVectorType Subordinates::GetSwPackages() const
{
    ara::core::String resultString;
    SwPackageInfoVectorType packages;
    for (auto const& ucmSub : idList_) {
        if (ucmSub.second->GetSwClusterInfo().GetResult().HasValue()) {
            const auto swPackages = ucmSub.second->GetSwPackages().GetResult().Value().packages;
            std::copy(swPackages.begin(), swPackages.end(), std::back_inserter(packages));
            resultString = std::accumulate(swPackages.begin(),
                swPackages.end(),
                "[UCM ID=" + ucmSub.first + ":",
                [](ara::core::String accumulator, const ara::ucm::SwPackageInfoType& package) {
                    return std::move(accumulator) + SwPackageInfoTypeToString(package);
                });
            resultString += "]";
        } else {
            log_.LogWarn() << logPrefix_ << ara::core::String(__func__) << "failed: UCM ID" << ucmSub.first
                           << "returned no result";
        }
    }
    log_.LogInfo() << logPrefix_ << ara::core::String(__func__) << "returns" << resultString;
    return packages;
}

void Subordinates::GetUcmSubsInfo()
{
    std::lock_guard<std::mutex> guard(GetSubordinatesAccessMutex());
    const auto& foundServices = vpkgmgr::GetAllPackageManagementServicesUnlocked();
    for (const auto& foundService : foundServices) {
        const auto serviceId = foundService.first;
        ara::core::Optional<ServiceProxyPtr> serviceProxyOpt = foundService.second;
        if (!*serviceProxyOpt) {
            log_.LogWarn() << logPrefix_ << "No UCM Subordinate" << serviceId << "service found";
            continue;
        }

        vpkgmgr::ServiceProxyPtr serviceProxy = *serviceProxyOpt;
        idList_.emplace(std::make_pair(serviceId, serviceProxy));
        log_.LogDebug() << logPrefix_ << ara::core::String(__func__) << "UCM service instance is found:" << serviceId;
    }

    for (auto const& ucmSub : idList_) {
        if (ucmSub.second->GetSwClusterInfo().GetResult().HasValue()) {
            const auto swInfos = ucmSub.second->GetSwClusterInfo().GetResult().Value().swInfo;
            ucmIdClusterInfo.emplace(std::make_pair(ucmSub.first, swInfos));
            std::copy(swInfos.begin(), swInfos.end(), std::back_inserter(swClusterInfos_));
            log_.LogDebug() << logPrefix_ << ara::core::String(__func__) << "updates cluster info with"
                            << swInfos.size() << "elements";
        } else {
            log_.LogWarn() << logPrefix_ << ara::core::String(__func__) << "UCM service instance" << ucmSub.first
                           << "returned no result";
        }
    }
}

ara::core::Result<UCMHistoryVectorType> Subordinates::GetUcmSubsHistory(const std::uint64_t timestampGE,
    const std::uint64_t timestampLT) const
{
    std::lock_guard<std::mutex> guard(GetSubordinatesAccessMutex());
    const auto& subordinates = ara::vucm::vpkgmgr::GetAllPackageManagementServicesUnlocked();
    UCMHistoryVectorType UcmSubsHistoryAggregation;

    for (auto const& subordinate : subordinates) {
        ara::vucm::UCMHistoryType ucmsActionsAggregation;
        // TODO: this should be checked against the list of ucm subs in the campaign
        ucmsActionsAggregation.ucmId = subordinate.first;
        ucmsActionsAggregation.historyVector
            = subordinate.second->GetHistory(timestampGE, timestampLT).GetResult().Value().history;
        UcmSubsHistoryAggregation.emplace_back(ucmsActionsAggregation);
    }
    return UcmSubsHistoryAggregation;
}

bool Subordinates::IsCurrentStatus(const ara::ucm::PackageManagementStatusType status) const
{
    std::lock_guard<std::mutex> guard(GetSubordinatesAccessMutex());
    const auto& pmServiceProxies = GetAllPackageManagementServicesUnlocked();
    const bool isRollback = status == ara::ucm::PackageManagementStatusType::kRolledBack
        || status == ara::ucm::PackageManagementStatusType::kRollingBack;
    const auto isAnyRollback = [status](const ara::ucm::PackageManagementStatusType currentStatus) {
        return currentStatus == ara::ucm::PackageManagementStatusType::kRolledBack
            || currentStatus == ara::ucm::PackageManagementStatusType::kRollingBack;
    };

    for (const auto& serviceProxyId : owner_.owner_.listOfUcmIds_) {
        const auto subordinateCtr = pmServiceProxies.find(serviceProxyId);
        if (subordinateCtr == pmServiceProxies.end()) {
            log_.LogError() << "Service with ID:" << serviceProxyId << " not in map.";
            continue;
        }
        const auto subordinate = subordinateCtr->second;

        const auto currentStatus = subordinate->CurrentStatus.Get().get();
        if (isRollback) {
            if (isAnyRollback(currentStatus)) {
                log_.LogInfo() << "Service with ID:" << serviceProxyId
                               << "is in state:" << CurrentStatusToString(status);
                return true;
            }
        } else if (currentStatus != status) {
            log_.LogError() << "Service with ID:" << serviceProxyId
                            << "is not in state:" << CurrentStatusToString(status);
            return false;
        }
    }

    return !isRollback;
}

/// @TBD: Currently, 3 below methods rely on a buffered value of UCM sub status
/// a more solid approach would be to check the actual current status directly there, with
/// FindAllPackageManagementServices()
bool Subordinates::IsAllCurrentStatusReady() const
{
    return IsCurrentStatus(ara::ucm::PackageManagementStatusType::kReady);
}

bool Subordinates::IsAllCurrentStatusActivated() const
{
    return IsCurrentStatus(ara::ucm::PackageManagementStatusType::kActivated);
}

bool Subordinates::IsAllCurrentStatusIdle() const
{
    return IsCurrentStatus(ara::ucm::PackageManagementStatusType::kIdle);
}

bool Subordinates::IsAnyRollback()
{
    return IsCurrentStatus(ara::ucm::PackageManagementStatusType::kRolledBack);
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
