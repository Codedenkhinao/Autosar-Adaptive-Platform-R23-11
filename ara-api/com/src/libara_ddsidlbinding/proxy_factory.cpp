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

#include "ara/com/internal/dds_idl/proxy_factory.h"
#include "ara/com/internal/dds_idl/service_mapping.h"
#include "ara/com/internal/dds_idl/proxy_factory_impl.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace dds
{
namespace runtime
{

DdsProxyFactoryImpl::DdsProxyFactoryImpl(ServiceInstanceManifest& manifest)
    : manifest_(manifest)
{ }

DdsProxyFactoryImpl::~DdsProxyFactoryImpl()
{
    // TODO:: destroy all factories
}

ara::core::Vector<std::shared_ptr<internal::proxy::ProxyFactory>> DdsProxyFactoryImpl::createInstance(
    ServiceId serviceId,
    InstanceIdentifier instanceId)
{
    std::lock_guard<Mutex> guard(mutex_);
    ara::core::Vector<std::shared_ptr<internal::proxy::ProxyFactory>> result;

    const DdsServiceMapping::Mapping* mapping = DdsServiceMapping::GetMappingForServiceId(serviceId);
    if (!mapping) {
        common::logger().LogWarn() << "DdsProxyFactoryImpl::createInstance(): there is no mapping for service with id "
                                   << serviceId;
        return result;
    }

    auto instanceProperties = manifest_.getRequiredInstanceProperties(instanceId);
    if (!instanceProperties) {
        common::logger().LogError()
            << "DdsProxyFactoryImpl::createInstance(): there is no manifest for instance with id "
            << instanceId.ToString();
        return result;
    }

    const types::ServiceId deploymentId = mapping->GetDeploymentId();
    auto participant
        = SubscribeOnParticipantUpdates(instanceProperties.Value()->domainId_, instanceProperties.Value()->qosProfile_);
    if (!participant) {
        common::logger().LogError() << "DdsProxyFactoryImpl::createInstance(): participant is nil";
        return result;
    }

    if (availableServices_.find({deploymentId, instanceId}) != availableServices_.cend()) {
        auto factory = GetProxy(*mapping, deploymentId, instanceId, participant);
        if (factory) {
            result.push_back(factory);
        } else {
            common::logger().LogError() << "DdsProxyFactoryImpl::createInstance(): proxy factory is nil";
        }
    }

    return result;
}

void DdsProxyFactoryImpl::RegisterFindServiceHandle(FindServiceHandle handle, ProxyFactoryCallback callback)
{
    std::lock_guard<Mutex> guard(mutex_);
    ServiceHandleContainer<std::shared_ptr<internal::proxy::ProxyFactory>> availableInstances;
    const DdsServiceMapping::Mapping* mapping = DdsServiceMapping::GetMappingForServiceId(handle.service_id);
    if (!mapping) {
        common::logger().LogWarn()
            << "DdsProxyFactoryImpl::RegisterFindServiceHandle(): there is no mapping for service with id "
            << handle.service_id;
        return;
    }

    if (handle.instance_id.IsAny()) {
        auto instances = manifest_.getRequiredServiceProperties(handle.service_id);
        if (instances.empty()) {
            common::logger().LogWarn()
                << "DdsProxyFactoryImpl::RegisterFindServiceHandle(): there is no service with id "
                << handle.service_id;
        }
        for (auto const itr : instances) {
            auto participant = SubscribeOnParticipantUpdates(itr.domainId_, itr.qosProfile_);
            if (participant) {
                findHandles_.emplace(handle.uid, common::FindServiceInfo{handle, callback, participant});
            } else {
                common::logger().LogError() << "DdsProxyFactoryImpl::RegisterFindServiceHandle(): participant is nil";
            }
        }
        availableInstances = GenerateAnyFactoryList(availableServices_, *mapping);
    } else {

        auto instanceProperties = manifest_.getRequiredInstanceProperties(handle.instance_id);
        if (!instanceProperties) {
            common::logger().LogError()
                << "DdsProxyFactoryImpl::RegisterFindServiceHandle(): there is no manifest for instance with id "
                << handle.instance_id.ToString();
            return;
        }
        auto participant = SubscribeOnParticipantUpdates(
            instanceProperties.Value()->domainId_, instanceProperties.Value()->qosProfile_);
        if (!participant) {
            common::logger().LogError() << "DdsProxyFactoryImpl::RegisterFindServiceHandle(): participant is nil";
            return;
        }

        const auto& emplaceResult
            = findHandles_.emplace(handle.uid, common::FindServiceInfo{handle, callback, participant});
        if (emplaceResult.second != true) {
            common::logger().LogWarn() << "DdsProxyFactoryImpl::RegisterFindServiceHandle(): a handle with uid "
                                       << handle.uid << " was already been added";
        }
        auto availableFactory
            = GenerateAvailableInstanceFactory(*mapping, mapping->GetDeploymentId(), handle.instance_id, participant);
        if (availableFactory) {
            availableInstances.push_back(std::move(availableFactory));
        }
    }
    if (!availableInstances.empty()) {
        common::logger().LogDebug()
            << "DdsProxyFactoryImpl::RegisterFindServiceHandle(): services already available, service id: "
            << handle.service_id;
        callback(availableInstances, handle);
    }
}

void DdsProxyFactoryImpl::UnregisterFindServiceHandle(FindServiceHandle handle)
{
    std::lock_guard<Mutex> guard(mutex_);
    const auto it = findHandles_.find(handle.uid);
    if (findHandles_.cend() == it) {
        common::logger().LogWarn()
            << "DdsProxyFactoryImpl::UnregisterFindServiceHandle(): there is no such handle with uid " << handle.uid;
        return;
    }

    findHandles_.erase(it);
}

void DdsProxyFactoryImpl::OnAvailableServicesChanged(std::set<common::ExtendedServiceInfo> const& services)
{
    std::lock_guard<Mutex> guard(mutex_);
    std::set<common::ServiceInfo> validatedServices;

    // filter out incompatible service versions
    for (auto const& service : services) {
        DdsServiceMapping::MultiMapping mappings = DdsServiceMapping::GetMappingForOpenDdsServiceId(service.serviceId);
        for (const auto& mappingKeyval : mappings) {
            const DdsServiceMapping::Mapping& mapping = mappingKeyval.second;
            types::ServiceVersionMajor majorServiceVersion = mapping.GetServiceVersionMajor();
            types::ServiceVersionMinor minorServiceVersion = mapping.GetServiceVersionMinor();
            const types::BlacklistedVersion* blacklistedVersions = mapping.GetBlacklistedVersions();
            uint32_t numOfBlacklistedVersions = mapping.GetNumberOfBlacklistedVersions();

            bool version_is_valid = ValidateServiceVersion(
                service, majorServiceVersion, minorServiceVersion, numOfBlacklistedVersions, blacklistedVersions);

            if (version_is_valid) {
                validatedServices.emplace(common::ServiceInfo{service.serviceId, service.instanceId});
            }

            break;  // Whichever mapping is good for us because dds data is the same in all mappings.
        }
    }

    // check added services
    for (auto const& service : validatedServices) {
        if (availableServices_.find(service) == availableServices_.end()) {
            OnServiceAvailabilityChanged(validatedServices, service, true);
        }
    }

    // check removed services
    for (auto const& service : availableServices_) {
        if (validatedServices.find(service) == validatedServices.end()) {
            OnServiceAvailabilityChanged(validatedServices, service, false);
        }
    }

    availableServices_ = validatedServices;
}

void DdsProxyFactoryImpl::OnServiceAvailabilityChanged(std::set<common::ServiceInfo> const& availableServices,
    common::ServiceInfo service,
    bool available)
{
    common::logger().LogInfo() << "Service {" << service.serviceId << "}, instance {" << service.instanceId.ToString()
                               << "} become " << (available ? "available." : "unavailable.");

    DdsServiceMapping::MultiMapping mappings = DdsServiceMapping::GetMappingForOpenDdsServiceId(service.serviceId);

    for (const DdsServiceMapping::MultiMapping::value_type& mappingKeyval : mappings) {
        ServiceId mappingId = mappingKeyval.first;
        const DdsServiceMapping::Mapping& mapping = mappingKeyval.second;
        // This is the loop that calls any handlers that registered for just one instance of a service
        for (auto const& info : findHandles_) {
            auto const& handle = info.second;
            if (handle.findHandle.service_id == mappingId && handle.findHandle.instance_id == service.instanceId) {
                const types::ServiceId deploymentId = mapping.GetDeploymentId();
                if (available) {
                    auto factory = GetProxy(mapping, deploymentId, service.instanceId, handle.participant);
                    if (factory) {
                        handle.callback({factory}, handle.findHandle);
                    } else {
                        common::logger().LogError()
                            << "DdsProxyFactoryImpl::OnServiceAvailabilityChanged(): proxy factory is nil";
                    }
                } else {
                    handle.callback({}, handle.findHandle);
                }
            }
        }

        // This loop calls handlers that registered for any instance of a given service.
        ServiceHandleContainer<std::shared_ptr<internal::proxy::ProxyFactory>> allInstances
            = GenerateAnyFactoryList(availableServices, mapping);
        for (auto const& info : findHandles_) {
            auto const& handle = info.second;
            if (handle.findHandle.service_id == mappingId && handle.findHandle.instance_id.IsAny()) {
                handle.callback(allInstances, handle.findHandle);
            }
        }
    }
}

ServiceHandleContainer<std::shared_ptr<internal::proxy::ProxyFactory>> DdsProxyFactoryImpl::GenerateAnyFactoryList(
    std::set<common::ServiceInfo> const& availableServices,
    DdsServiceMapping::Mapping const& mapping)
{
    ServiceHandleContainer<std::shared_ptr<internal::proxy::ProxyFactory>> result;
    for (const auto& service : availableServices) {
        const types::ServiceId deploymentId = mapping.GetDeploymentId();
        if (service.serviceId == deploymentId) {
            auto instanceProperties = manifest_.getRequiredInstanceProperties(service.instanceId);
            if (!instanceProperties) {
                common::logger().LogError()
                    << "DdsProxyFactoryImpl::GenerateAnyFactoryList(): there is no manifest for instance with id "
                    << service.instanceId.ToString();
                return result;
            }
            auto participant = DomainParticipant::get(
                instanceProperties.Value()->domainId_, instanceProperties.Value()->qosProfile_);
            if (participant) {
                auto factory = GetProxy(mapping, deploymentId, service.instanceId, participant);
                if (factory) {
                    result.push_back(factory);
                } else {
                    common::logger().LogError()
                        << "DdsProxyFactoryImpl::GenerateAnyFactoryList(): proxy factory is nil";
                }
            } else {
                common::logger().LogError() << "DdsProxyFactoryImpl::GenerateAnyFactoryList(): participant is nil";
            }
        }
    }
    return result;
}

std::shared_ptr<internal::proxy::ProxyFactory> DdsProxyFactoryImpl::GenerateAvailableInstanceFactory(
    const DdsServiceMapping::Mapping& mapping,
    const types::ServiceId serviceId,
    const types::InstanceId instanceId,
    std::shared_ptr<DomainParticipant> participant)
{
    if (std::any_of(availableServices_.begin(),
            availableServices_.end(),
            [serviceId, instanceId](const common::ServiceInfo& info) {
                return ((info.serviceId == serviceId) && (info.instanceId == instanceId));
            })) {
        return GetProxy(mapping, serviceId, instanceId, participant);
    }

    return nullptr;
}

std::shared_ptr<DomainParticipant> DdsProxyFactoryImpl::SubscribeOnParticipantUpdates(types::DomainId domainId,
    ara::core::StringView qosProfile)
{
    auto participant = DomainParticipant::get(domainId, qosProfile);
    domains_[domainId] = participant;

    if (!participant->IsUserDataChangedCallbackSet()) {
        auto callback = [this](const ara::core::Vector<ara::core::StringView>& services) {
            std::set<common::ExtendedServiceInfo> serviceInfoSet;
            for (const auto& service : services) {
                auto serviceVec = common::parseServiceString(service);
                std::copy(serviceVec.begin(), serviceVec.end(), std::inserter(serviceInfoSet, serviceInfoSet.end()));
            }
            OnAvailableServicesChanged(serviceInfoSet);
        };

        participant->SetUserDataChangedCallback(callback);
    }

    return participant;
}

std::shared_ptr<internal::proxy::ProxyFactory> DdsProxyFactoryImpl::GetProxy(const DdsServiceMapping::Mapping& mapping,
    const types::ServiceId serviceId,
    const types::InstanceId instanceId,
    std::shared_ptr<DomainParticipant> participant)
{
    common::ServiceInfo info{serviceId, instanceId};
    auto publisher = participant->GetPublisher(info);
    if (!publisher) {
        common::logger().LogError() << "DdsProxyFactoryImpl::GetProxy(): publisher is nil";
        return nullptr;
    }

    auto subscriber = participant->GetSubscriber(info);
    if (!subscriber) {
        common::logger().LogError() << "DdsProxyFactoryImpl::GetProxy(): subscriber is nil";
        return nullptr;
    }

    return mapping.GetProxy(instanceId, {participant, publisher, subscriber});
}

bool DdsProxyFactoryImpl::ValidateServiceVersion(common::ExtendedServiceInfo service,
    types::ServiceVersionMajor majorServiceVersion,
    types::ServiceVersionMinor minorServiceVersion,
    uint32_t numOfBlacklistedVersions,
    const types::BlacklistedVersion* blacklistedVersions)
{
    if (service.majorServiceVersion != majorServiceVersion) {
        return false;
    }

    if (service.minorServiceVersion < minorServiceVersion) {
        return false;
    }

    for (uint32_t idx = 0; idx < numOfBlacklistedVersions; idx++) {
        if (blacklistedVersions[idx].major == service.majorServiceVersion
            && blacklistedVersions[idx].minor == service.minorServiceVersion) {
            return false;
        }
    }

    return true;
}

}  // namespace runtime
}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara
