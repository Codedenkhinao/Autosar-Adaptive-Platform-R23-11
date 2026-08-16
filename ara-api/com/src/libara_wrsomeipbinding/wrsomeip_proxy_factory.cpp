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

#include <memory>

#include "ara/com/internal/wrsomeip/wrsomeip_proxy_factory.h"
#include "ara/com/internal/wrsomeip/wrsomeip_service_mapping.h"
#include "ara/com/internal/wrsomeip/wrsomeip_connection.h"
#include "ara/com/internal/wrsomeip/wrsomeip_proxy_factory_impl.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace wrsomeip
{
namespace runtime
{

ara::core::Vector<std::shared_ptr<internal::proxy::ProxyFactory>> WrSomeIPProxyFactoryImpl::createInstance(
    ServiceId service_id,
    ara::com::InstanceIdentifier instance_id)
{
    std::vector<std::shared_ptr<internal::proxy::ProxyFactory>> result;
    WrSomeIPConnection& connection = WrSomeIPConnection::getInstance();
    const WrSomeIPServiceMapping::Mapping* wrsomeip_mapping
        = WrSomeIPServiceMapping::GetMappingForServiceId(service_id);
    if (wrsomeip_mapping == nullptr) {
        return result;
    }
    types::ServiceId wrsomeip_service_id = wrsomeip_mapping->GetWrSomeIPService();

    auto optionalId = common::ToTransportIdentifier(instance_id);
    if (!optionalId) {
        return result;
    }
    types::InstanceId wrsomeip_instance_id = *optionalId;

    std::set<types::InstanceId> instances
        = connection.QueryAvailableInstances(wrsomeip_service_id, wrsomeip_instance_id);
    if (instance_id.IsAny()) {
        for (types::InstanceId i : instances) {
            std::shared_ptr<internal::proxy::ProxyFactory> factory = wrsomeip_mapping->GetProxy(i);
            result.push_back(std::move(factory));
        }
    } else {
        EnableStaticServiceRequest(wrsomeip_service_id, wrsomeip_instance_id);

        if (instances.count(wrsomeip_instance_id) > 0) {
            std::shared_ptr<internal::proxy::ProxyFactory> factory = wrsomeip_mapping->GetProxy(wrsomeip_instance_id);
            result.push_back(std::move(factory));
        }
    }

    return result;
}

WrSomeIPProxyFactoryImpl::WrSomeIPProxyFactoryImpl()
{ }

void WrSomeIPProxyFactoryImpl::onAvailability(types::ServiceApplication* service_id,
    types::ServiceId id_service,
    types::InstanceId instance_id,
    bool available)
{
    static_cast<void>(service_id);
    WrSomeIPProxyFactoryImpl* proxy_impl = new WrSomeIPProxyFactoryImpl();
    proxy_impl->AvailabilityHandler(id_service, instance_id, available);
}

void WrSomeIPProxyFactoryImpl::RegisterFindServiceHandle(FindServiceHandle handle, ProxyFactoryCallback callback)
{
    std::unique_lock<Mutex> lock(mutex_);
    bool callback_already_registered = find_handles_.count(handle) > 0;
    const WrSomeIPServiceMapping::Mapping* wrsomeip_mapping
        = WrSomeIPServiceMapping::GetMappingForServiceId(handle.service_id);
    static WrSomeIPProxyFactoryImpl* wrSomeIPProxyFactoryImplInstance;

    if (wrsomeip_mapping == nullptr) {
        return;
    }

    auto optionalId = common::ToTransportIdentifier(handle.instance_id);

    if (!optionalId) {
        return;
    }

    types::InstanceId wrsomeip_instance_id = *optionalId;
    types::ServiceId wrsomeip_service_id = wrsomeip_mapping->GetWrSomeIPService();
    common::ServiceInstance service_instance{wrsomeip_service_id, wrsomeip_instance_id};
    FindServiceInfo service_info{std::move(callback), WrSomeIPConnection::RequestedServiceInstance(service_instance)};
    find_handles_.emplace(handle, service_info);

    if (!callback_already_registered) {
        runtime::WrSomeIPConnection& connection = runtime::WrSomeIPConnection::getInstance();
        wrapper::WrsomeipApplication app = connection.getApplication();

        lock.unlock();

        wrSomeIPProxyFactoryImplInstance = this;

        servAppRegAvailHnd(connection.pClientApp,
            wrsomeip_service_id,
            wrsomeip_instance_id,
            [](types::ServiceApplication* srv_app,
                types::ServiceId service_id,
                types::InstanceId instance_id,
                BOOL available) {
                static_cast<void>(srv_app);
                if (wrSomeIPProxyFactoryImplInstance != nullptr) {
                    wrSomeIPProxyFactoryImplInstance->AvailabilityHandler(service_id, instance_id, available);
                }
            });

        STATUS ret = app.request_service(
            connection.pClientApp, wrsomeip_service_id, wrsomeip_instance_id, DEFAULT_MAJOR, DEFAULT_MINOR);
        if (ret != OK) {
            logger::log().LogDebug() << "[BINDING][" << __FUNCTION__
                                     << "] Cannot request service: " << wrsomeip_service_id
                                     << " with instance: " << wrsomeip_instance_id;
        }
    }
}

void WrSomeIPProxyFactoryImpl::UnregisterFindServiceHandle(FindServiceHandle handle)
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
        runtime::WrSomeIPConnection& connection = runtime::WrSomeIPConnection::getInstance();
        wrapper::WrsomeipApplication app = connection.getApplication();
        const WrSomeIPServiceMapping::Mapping* wrsomeip_mapping
            = WrSomeIPServiceMapping::GetMappingForServiceId(handle.service_id);

        if (wrsomeip_mapping == nullptr) {
            return;
        }

        types::ServiceId wrsomeip_service_id = wrsomeip_mapping->GetWrSomeIPService();

        auto optionalId = common::ToTransportIdentifier(handle.instance_id);
        if (!optionalId) {
            return;
        }
        types::InstanceId wrsomeip_instance_id = *optionalId;
        connection.getApplication().unregister_avail_handler(
            connection.pClientApp, wrsomeip_service_id, wrsomeip_instance_id);
    }
}

void WrSomeIPProxyFactoryImpl::UpdateServiceAvailability(types::ServiceId service_id,
    types::InstanceId instance_id,
    bool available)
{
    std::lock_guard<Mutex> guard(mutex_);

    common::ServiceInstance available_service{service_id, instance_id};
    if (available) {
        available_services_.insert(available_service);
    } else {
        available_services_.erase(available_service);
    }
}

void WrSomeIPProxyFactoryImpl::EnableStaticServiceRequest(types::ServiceId service_id, types::InstanceId instance_id)
{
    const common::ServiceInstance service_instance(service_id, instance_id);

    std::lock_guard<std::recursive_mutex> guard(mutex_);
    if (static_service_requests_.count(service_instance) == 0) {
        WrSomeIPConnection& connection = WrSomeIPConnection::getInstance();
        static_service_requests_.emplace(service_instance, connection.RequestService(service_instance));
    }
}

ServiceHandleContainer<std::shared_ptr<internal::proxy::ProxyFactory>> WrSomeIPProxyFactoryImpl::GenerateAnyFactoryList(
    const WrSomeIPServiceMapping::Mapping& mapping)
{
    ServiceHandleContainer<std::shared_ptr<internal::proxy::ProxyFactory>> result;

    AvailableServicesList::const_iterator lower = available_services_.lower_bound({mapping.GetWrSomeIPService(), 0});
    AvailableServicesList::const_iterator upper
        = available_services_.upper_bound({mapping.GetWrSomeIPService(), 0xFFFF});

    std::transform(lower,
        upper,
        std::back_inserter(result),
        [&mapping](const AvailableServicesList::value_type& available_service) {
            return mapping.GetProxy(available_service.GetInstance());
        });

    return result;
}

void WrSomeIPProxyFactoryImpl::AvailabilityHandler(types::ServiceId service_id,
    types::InstanceId instance_id,
    bool available)
{
    WrSomeIPProxyFactoryImpl proxy_impl;
    proxy_impl.UpdateServiceAvailability(service_id, instance_id, available);

    std::lock_guard<Mutex> lock(mutex_);

    WrSomeIPServiceMapping::MultiMapping mappings = WrSomeIPServiceMapping::GetMappingForWrSomeIPServiceId(service_id);
    for (const WrSomeIPServiceMapping::MultiMapping::value_type& mapping_keyval : mappings) {
        ServiceId mapping_id = mapping_keyval.first;
        const WrSomeIPServiceMapping::Mapping& mapping = mapping_keyval.second;

        FindServiceHandleList::const_iterator handlers;
        FindServiceHandleList::const_iterator handlers_end;
        // This is the loop that calls any handlers that registered for just one instance of a service
        ara::com::InstanceIdentifier instance_identifier = common::FromTransportIdentifier(instance_id);
        std::tie(handlers, handlers_end) = find_handles_.equal_range({mapping_id, instance_identifier, 0});
        while (handlers != handlers_end) {
            FindServiceHandleList::const_iterator next = handlers;
            ++next;

            if (available) {
                auto optionalId = common::ToTransportIdentifier(handlers->first.instance_id);
                if (!optionalId) {
                    continue;
                }
                types::InstanceId wrsomeip_instance_id = *optionalId;
                handlers->second.callback({mapping.GetProxy(wrsomeip_instance_id)}, handlers->first);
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

bool WrSomeIPProxyFactoryImpl::FindServiceComparer::operator()(const FindServiceHandle& lhs,
    const FindServiceHandle& rhs) const
{
    if (lhs.service_id == rhs.service_id) {
        return lhs.instance_id < rhs.instance_id;
    } else {
        return lhs.service_id < rhs.service_id;
    }
}

}  // namespace runtime
}  // namespace wrsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
