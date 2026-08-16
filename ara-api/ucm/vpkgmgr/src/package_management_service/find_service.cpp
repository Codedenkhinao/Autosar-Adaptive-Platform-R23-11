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

#include "find_service.h"
#include "ara/log/logger.h"
#include <future>
#include <mutex>
#include "ara/core/map.h"
#include <algorithm>
#include <condition_variable>
#include <set>
#include <thread>

using ara::ucm::proxy::PackageManagementProxy;

namespace
{

using ServiceContainer = ara::core::Map<ara::com::InstanceIdentifier,
    std::tuple<ara::vucm::vpkgmgr::ServiceProxyPtr,
        ara::core::String,  // ucmIdentifier
        ara::core::Future<ara::ucm::PackageManagement::GetIdOutput>>>;

ServiceContainer gServiceInstances;
// ucmIdentifier -> (servicePtr)
ara::core::Map<ara::core::String, ara::vucm::vpkgmgr::ServiceProxyPtr> gSubordinates;
std::set<ara::com::InstanceIdentifier> unidentifiedInstances;
std::atomic<bool> continueRunning(true);
// TODO: After moving to C++17, this should become a shared mutex, as we have many readers
// but only one writer to it. It protects the above variables
std::mutex gSubordinatesAccessMutex;

ara::log::Logger& GetLogger()
{
    static ara::log::Logger& loggerInstance
        = ara::log::CreateLogger("FPMS", "Find PackageManagement Service", ara::log::LogLevel::kVerbose);
    return loggerInstance;
}

void ServiceAvailabilityCallback(ara::com::ServiceHandleContainer<PackageManagementProxy::HandleType> handles,
    ara::com::FindServiceHandle findHandle)
{
    static_cast<void>(findHandle);
    if (handles.empty()) {
        GetLogger().LogDebug() << "connect: searching for PackageManagement service...";
    } else {
        GetLogger().LogInfo() << "connect: found" << handles.size() << "handles";
    }

    std::lock_guard<std::mutex> guard(gSubordinatesAccessMutex);

    std::set<ara::com::InstanceIdentifier> offeredServices;
    // add all offered service instances to map
    for (const auto& handle : handles) {
        auto instanceId = handle.GetInstanceId();
        offeredServices.insert(instanceId);
        const auto search = gServiceInstances.find(instanceId);
        if (search == gServiceInstances.end()) {
            GetLogger().LogInfo() << "connect: adding " << instanceId.ToString() << " to service map";
            // new instance, add to map with undefined Ucm identifier
            auto proxyPtr = std::make_shared<PackageManagementProxy>(handle);
            gServiceInstances.insert({instanceId, std::make_tuple(proxyPtr, "", std::move(proxyPtr->GetId()))});
            // add the instance id to the list, ucm Id will be queried by the GetId thread to avoid deadlocks in handler
            unidentifiedInstances.insert(instanceId);
        } else if (std::get<ara::core::String>(search->second).empty()) {
            // another handler call already added this instance, but it was not yet identified.
            // add it again to the set so that the id thread calls GetId() on it
            GetLogger().LogInfo() << "connect: " << instanceId.ToString() << " not yet identified";
            // unidentifiedInstances.insert(instanceId);
        } else {
            GetLogger().LogInfo() << "connect: already identified " << instanceId.ToString() << " as "
                                  << std::get<ara::core::String>(search->second);
            unidentifiedInstances.erase(instanceId);
        }
    }
    for (auto it = unidentifiedInstances.begin(); it != unidentifiedInstances.end();) {
        if (offeredServices.find(*it) == offeredServices.end()) {
            // the unidentified service is no longer offered, remove from set
            GetLogger().LogInfo() << "connect: Erasing " << (*it).ToString();
            unidentifiedInstances.erase(it);
        } else {
            ++it;
        }
    }
    // remove no longer offered ones
    for (auto it = gServiceInstances.begin(); it != gServiceInstances.end();) {
        if (offeredServices.find((*it).first) == offeredServices.end()) {
            auto ucmId = std::get<ara::core::String>((*it).second);
            GetLogger().LogInfo() << "connect: instance " << (*it).first.ToString() << " with ucm Id " << ucmId
                                  << " is no longer offered";
            if (!ucmId.empty()) {
                // otherwise, the service was not yet added to the map
                gSubordinates.erase(ucmId);
                GetLogger().LogInfo() << "connect: removed subordinate " << gSubordinates.size();
            }
            it = gServiceInstances.erase(it);
            GetLogger().LogInfo() << "connect: removed instance" << gServiceInstances.size();
        } else {
            ++it;
        }
    }
}

void GetIdThread()
{
    uint8_t ctr(0);
    while (continueRunning.load()) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        std::unique_lock<std::mutex> lk(gSubordinatesAccessMutex);
        if (ctr % 10 == 0) {
            // log the currently known subordinates
            // TODO: use shared lock when moving to C++17 as access here is read only
            std::ostringstream stream;
            for (auto it = gServiceInstances.begin(); it != gServiceInstances.end(); it++) {
                stream << "Id: " << std::get<ara::core::String>((*it).second)
                       << ", instance: " << (*it).first.ToString() << "\n";
            }
            if (gServiceInstances.empty()) {
                GetLogger().LogInfo() << "No subordinates!";
            } else {
                GetLogger().LogInfo() << "Known subordinates are: " << stream.str();
            }
            ctr = 0;
        }
        // check if there are new instances to check the future
        for (auto it = unidentifiedInstances.begin(); it != unidentifiedInstances.end();) {
            const auto newInstance = gServiceInstances.find(*it);
            auto ucmId = std::get<ara::core::String>(newInstance->second);
            auto& ucmIdFuture
                = std::get<ara::core::Future<ara::ucm::PackageManagement::GetIdOutput>>(newInstance->second);
            if (ucmId.empty()) {
                if (ucmIdFuture.is_ready()) {
                    GetLogger().LogVerbose() << "connect: collecting future " << newInstance->first.ToString();
                    const ara::core::String ucmIdFromFuture = ucmIdFuture.GetResult().Value().id;
                    GetLogger().LogInfo() << "connect: identified instance " << newInstance->first.ToString() << " as "
                                          << ucmIdFromFuture;
                    std::get<ara::core::String>(newInstance->second) = ucmIdFromFuture;
                    gSubordinates.insert(
                        {ucmIdFromFuture, std::get<ara::vucm::vpkgmgr::ServiceProxyPtr>(newInstance->second)});
                    it = unidentifiedInstances.erase(it);
                } else {
                    // else try again in next wakeup
                    ++it;
                }
            } else {
                // the subordinate was already identified. this might happen if handler is called multiple times
                // concurrently
                it = unidentifiedInstances.erase(it);
            }
        }
        ctr++;
    }
}

}  // namespace

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

std::thread idThread;

std::mutex& GetSubordinatesAccessMutex()
{
    return gSubordinatesAccessMutex;
}

ara::core::Optional<ServiceProxyPtr> GetPackageManagementServiceUnlocked(ara::core::StringView ucmID)
{
    const auto found = gSubordinates.find(ara::core::String(ucmID));
    if (found != gSubordinates.end()) {
        return found->second;
    }
    return {};
}

const ara::core::Map<ara::core::String, ServiceProxyPtr>& GetAllPackageManagementServicesUnlocked()
{
    return gSubordinates;
}

ara::core::Result<ara::com::FindServiceHandle> StartFindSubordinates(const ara::core::InstanceSpecifier& specifier)
{
    GetLogger().LogInfo() << "connect: searching for PackageManagement services...";
    idThread = std::thread(GetIdThread);
    return PackageManagementProxy::StartFindService(ServiceAvailabilityCallback, specifier);
}

void StopFindSubordinates(ara::com::FindServiceHandle handle)
{
    PackageManagementProxy::StopFindService(handle);
    // set stop conditions and wakeup the GetIdThread
    {
        continueRunning = false;
    }
    idThread.join();
    GetLogger().LogInfo() << "connect: the search for PackageManagement services is over";
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
