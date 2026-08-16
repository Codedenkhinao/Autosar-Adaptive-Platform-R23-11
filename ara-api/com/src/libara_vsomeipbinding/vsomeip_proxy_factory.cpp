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

/**
 * \file
 */

#include "ara/core/vector.h"
#include <memory>

#include "ara/com/internal/vsomeip/vsomeip_proxy_factory.h"
#include "ara/com/internal/vsomeip/vsomeip_service_mapping.h"
#include "ara/com/internal/vsomeip/vsomeip_connection.h"
#include "ara/com/internal/vsomeip/vsomeip_proxy_factory_impl.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace vsomeip
{
namespace runtime
{

/// @uptrace{SWS_CM_00202, cf461a61876e5452b7f745a29147615faa2bc1d2}
/// @uptrace{SWS_CM_10202, b991e1e3aac0fb0c8588d85964fd283ddaa44b57}
ara::core::Vector<std::shared_ptr<internal::proxy::ProxyFactory>> VSomeIPProxyFactoryImpl::createInstance(
    ServiceId service_id,
    ara::com::InstanceIdentifier instance_id)
{
    ara::core::Vector<std::shared_ptr<internal::proxy::ProxyFactory>> result;

    VSomeIPConnection& connection = VSomeIPConnection::getInstance();
    const VSomeIPServiceMapping::Mapping* vsomeip_mapping = VSomeIPServiceMapping::GetMappingForServiceId(service_id);

    if (vsomeip_mapping == nullptr) {
        return result;
    }
    ::vsomeip::service_t vsomeip_service_id = vsomeip_mapping->GetVSomeIPService();

    auto optionalId = common::ToTransportIdentifier(instance_id);
    if (!optionalId) {
        return result;
    }
    ::vsomeip::instance_t vsomeip_instance_id = *optionalId;
    ::vsomeip::major_version_t vsomeip_service_version_major = vsomeip_mapping->GetVSomeIPServiceVersionMajor();
    ::vsomeip::minor_version_t vsomeip_required_service_version_minor
        = vsomeip_mapping->GetVSomeIPRequiredServiceVersionMinor();
    bool is_minumum_minor_policy_enabled = vsomeip_mapping->IsMinimumMinorPolicyEnabled();
    uint32_t num_of_blacklisted_versions = vsomeip_mapping->GetNumberOfBlacklistedVersions();
    const types::BlacklistedVersion* blacklisted_versions = vsomeip_mapping->GetBlacklistedVersions();

    std::set<::vsomeip::instance_t> instances = connection.QueryAvailableInstances(vsomeip_service_id,
        vsomeip_instance_id,
        vsomeip_service_version_major,
        vsomeip_required_service_version_minor,
        is_minumum_minor_policy_enabled,
        num_of_blacklisted_versions,
        blacklisted_versions);
    if (instance_id.IsAny()) {
        for (::vsomeip::instance_t i : instances) {
            std::shared_ptr<internal::proxy::ProxyFactory> factory = vsomeip_mapping->GetProxy(i);
            result.push_back(std::move(factory));
        }
    } else {
        EnableStaticServiceRequest(vsomeip_service_id,
            vsomeip_instance_id,
            vsomeip_service_version_major,
            vsomeip_required_service_version_minor);

        if (instances.count(vsomeip_instance_id) > 0) {
            std::shared_ptr<internal::proxy::ProxyFactory> factory = vsomeip_mapping->GetProxy(vsomeip_instance_id);
            result.push_back(std::move(factory));
        }
    }

    return result;
}

VSomeIPProxyFactoryImpl::VSomeIPProxyFactoryImpl()
{ }

void VSomeIPProxyFactoryImpl::RegisterFindServiceHandle(FindServiceHandle handle, ProxyFactoryCallback callback)
{
    std::unique_lock<Mutex> lock(mutex_);

    bool callback_already_registered = find_handles_.count(handle) > 0;

    const VSomeIPServiceMapping::Mapping* vsomeip_mapping
        = VSomeIPServiceMapping::GetMappingForServiceId(handle.service_id);
    if (vsomeip_mapping == nullptr) {
        return;
    }

    auto optionalId = common::ToTransportIdentifier(handle.instance_id);
    if (!optionalId) {
        return;
    }
    ::vsomeip::instance_t vsomeip_instance_id = *optionalId;
    ::vsomeip::service_t vsomeip_service_id = vsomeip_mapping->GetVSomeIPService();
    ::vsomeip::major_version_t vsomeip_service_version_major = vsomeip_mapping->GetVSomeIPServiceVersionMajor();
    ::vsomeip::minor_version_t vsomeip_required_service_version_minor
        = vsomeip_mapping->GetVSomeIPRequiredServiceVersionMinor();
    ::vsomeip::minor_version_t minor_to_register = vsomeip_mapping->IsMinimumMinorPolicyEnabled()
        ? ::vsomeip::ANY_MINOR
        : vsomeip_required_service_version_minor;

    common::ServiceInstance service_instance{
        vsomeip_service_id, vsomeip_instance_id, vsomeip_service_version_major, vsomeip_required_service_version_minor};

    FindServiceInfo service_info{std::move(callback), VSomeIPConnection::RequestedServiceInstance(service_instance)};
    find_handles_.emplace(handle, service_info);

    if (!callback_already_registered) {
        ::vsomeip::application& application = VSomeIPConnection::getInstance().getApplication();
        lock.unlock();
        application.register_availability_handler(
            vsomeip_service_id,
            vsomeip_instance_id,
            [this](::vsomeip::service_t service_id, ::vsomeip::instance_t instance_id, bool available) {
                AvailabilityHandler(service_id, instance_id, available);
            },
            vsomeip_service_version_major,
            minor_to_register);
    }
}

void VSomeIPProxyFactoryImpl::UnregisterFindServiceHandle(FindServiceHandle handle)
{
    std::lock_guard<Mutex> guard(mutex_);

    FindServiceHandleList::const_iterator lower;
    FindServiceHandleList::const_iterator upper;
    std::tie(lower, upper) = find_handles_.equal_range(handle);

    for (auto iter = lower; iter != upper; ++iter) {
        if (handle.uid == iter->first.uid) {
            find_handles_.erase(iter);
            break;
        }
    }

    bool callback_still_needed = find_handles_.count(handle) > 0;
    if (!callback_still_needed) {
        const VSomeIPServiceMapping::Mapping* vsomeip_mapping
            = VSomeIPServiceMapping::GetMappingForServiceId(handle.service_id);
        if (vsomeip_mapping == nullptr) {
            return;
        }

        ::vsomeip::major_version_t major_to_unregister = vsomeip_mapping->GetVSomeIPServiceVersionMajor();
        ::vsomeip::minor_version_t required_minor = vsomeip_mapping->GetVSomeIPRequiredServiceVersionMinor();
        ::vsomeip::minor_version_t minor_to_unregister
            = vsomeip_mapping->IsMinimumMinorPolicyEnabled() ? ::vsomeip::ANY_MINOR : required_minor;
        VSomeIPConnection& connection = VSomeIPConnection::getInstance();

        auto optionalId = common::ToTransportIdentifier(handle.instance_id);
        if (!optionalId) {
            return;
        }
        ::vsomeip::instance_t vsomeip_instance_id = *optionalId;

        connection.getApplication().unregister_availability_handler(
            handle.service_id, vsomeip_instance_id, major_to_unregister, minor_to_unregister);
    }
}

/// @uptrace{SWS_CM_00202, cf461a61876e5452b7f745a29147615faa2bc1d2}
/// @uptrace{SWS_CM_10202, b991e1e3aac0fb0c8588d85964fd283ddaa44b57}
void VSomeIPProxyFactoryImpl::AvailabilityHandler(::vsomeip::service_t service_id,
    ::vsomeip::instance_t instance_id,
    bool available)
{
    ::vsomeip::major_version_t required_major_version = ::vsomeip::DEFAULT_MAJOR;
    ::vsomeip::minor_version_t required_minor_version = ::vsomeip::DEFAULT_MINOR;
    uint32_t num_of_blacklisted_versions = 0;
    const types::BlacklistedVersion* blacklisted_versions = nullptr;
    bool is_minumum_minor_policy_enabled = false;

    std::lock_guard<Mutex> lock(mutex_);

    // Get required major and minor version from service mapping.
    // Whichever mapping is good for us because vsomeip data is the same in all mappings.
    // But contrary to the name, multimapping stores one mapping anyway.
    VSomeIPServiceMapping::MultiMapping mappings = VSomeIPServiceMapping::GetMappingForVSomeIPServiceId(service_id);
    for (const auto& mapping_map : mappings) {
        const VSomeIPServiceMapping::Mapping& mapping = mapping_map.second;
        required_major_version = mapping.GetVSomeIPServiceVersionMajor();
        required_minor_version = mapping.GetVSomeIPRequiredServiceVersionMinor();
        blacklisted_versions = mapping.GetBlacklistedVersions();
        num_of_blacklisted_versions = mapping.GetNumberOfBlacklistedVersions();
        is_minumum_minor_policy_enabled = mapping.IsMinimumMinorPolicyEnabled();
        break;
    }

    // Only available service version can be validated.
    VSomeIPConnection& connection = VSomeIPConnection::getInstance();
    bool available_version_is_valid = available ? connection.ValidateAvailableServiceVersion(service_id,
                                          instance_id,
                                          required_major_version,
                                          required_minor_version,
                                          is_minumum_minor_policy_enabled,
                                          num_of_blacklisted_versions,
                                          blacklisted_versions)
                                                : false;

    // Update service availability
    common::ServiceInstance available_service{service_id, instance_id, required_major_version, required_minor_version};
    if (available && available_version_is_valid) {
        available_services_.insert(available_service);
    } else if (!available) {
        available_services_.erase(available_service);
    }

    for (const VSomeIPServiceMapping::MultiMapping::value_type& mapping_keyval : mappings) {
        ServiceId mapping_id = mapping_keyval.first;
        const VSomeIPServiceMapping::Mapping& mapping = mapping_keyval.second;

        FindServiceHandleList::const_iterator handlers;
        FindServiceHandleList::const_iterator handlers_end;

        // This is the loop that calls any handlers that registered for just one instance of a service
        ara::com::InstanceIdentifier temp = common::FromTransportIdentifier(instance_id);

        std::tie(handlers, handlers_end) = find_handles_.equal_range({mapping_id, temp, 0});
        while (handlers != handlers_end) {
            FindServiceHandleList::const_iterator next = handlers;
            ++next;

            if (available && available_version_is_valid) {
                auto optionalId = common::ToTransportIdentifier(handlers->first.instance_id);
                if (!optionalId) {
                    continue;
                }
                ::vsomeip::instance_t vsomeip_instance_id = *optionalId;

                handlers->second.callback({mapping.GetProxy(vsomeip_instance_id)}, handlers->first);
            } else {
                handlers->second.callback({}, handlers->first);
            }

            handlers = next;
        }

        // This loop calls handlers that registered for any instance of a given service.
        ServiceHandleContainer<std::shared_ptr<internal::proxy::ProxyFactory>> all_instances
            = GenerateAnyFactoryList(mapping);

        InstanceIdentifier temp_any = InstanceIdentifier::MakeAny();
        std::tie(handlers, handlers_end) = find_handles_.equal_range({mapping_id, temp_any, 0});
        while (handlers != handlers_end) {
            FindServiceHandleList::const_iterator next = handlers;
            ++next;
            handlers->second.callback(all_instances, handlers->first);
            handlers = next;
        }
        ara::com::InstanceIdentifier temp_someipany{"SOME/IP:ANY"};
        std::tie(handlers, handlers_end) = find_handles_.equal_range({mapping_id, temp_someipany, 0});
        while (handlers != handlers_end) {
            FindServiceHandleList::const_iterator next = handlers;
            ++next;
            handlers->second.callback(all_instances, handlers->first);
            handlers = next;
        }
    }
}

ServiceHandleContainer<std::shared_ptr<internal::proxy::ProxyFactory>> VSomeIPProxyFactoryImpl::GenerateAnyFactoryList(
    const VSomeIPServiceMapping::Mapping& mapping)
{
    ServiceHandleContainer<std::shared_ptr<internal::proxy::ProxyFactory>> result;

    AvailableServicesList::const_iterator lower
        = available_services_.lower_bound({mapping.GetVSomeIPService(), 0, 0, 0});
    AvailableServicesList::const_iterator upper
        = available_services_.upper_bound({mapping.GetVSomeIPService(), 0xFFFF, 0xFF, 0xFFFFFFFF});

    std::transform(lower,
        upper,
        std::back_inserter(result),
        [&mapping](const AvailableServicesList::value_type& available_service) {
            return mapping.GetProxy(available_service.GetInstance());
        });

    return result;
}

void VSomeIPProxyFactoryImpl::EnableStaticServiceRequest(::vsomeip::service_t service_id,
    ::vsomeip::instance_t instance_id,
    ::vsomeip::major_version_t service_version_major,
    ::vsomeip::minor_version_t service_version_minor)
{
    const common::ServiceInstance service_instance(
        service_id, instance_id, service_version_major, service_version_minor);

    std::lock_guard<std::recursive_mutex> guard(mutex_);
    if (static_service_requests_.count(service_instance) == 0) {
        VSomeIPConnection& connection = VSomeIPConnection::getInstance();
        static_service_requests_.emplace(service_instance, connection.RequestService(service_instance));
    }
}

bool VSomeIPProxyFactoryImpl::FindServiceComparer::operator()(const FindServiceHandle& lhs,
    const FindServiceHandle& rhs) const
{
    if (lhs.service_id == rhs.service_id) {
        return lhs.instance_id < rhs.instance_id;
    } else {
        return lhs.service_id < rhs.service_id;
    }
}

}  // namespace runtime
}  // namespace vsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
