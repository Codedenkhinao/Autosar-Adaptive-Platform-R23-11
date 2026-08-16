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
#include "ara/com/internal/runtime.h"

#include <atomic>
#include <cstdlib>
#include <sstream>

#include "ara/com/instance_identifier.h"
#include "ara/com/internal/ara_com_main.h"
#include "ara/com/internal/binding_registry.h"
#include "ara/com/internal/proxy_factory_builder.h"
#include "ara/com/internal/service_registry.h"
#include "ara/core/vector.h"
#include "apd/manifestreader/manifest_reader.h"

#define APPLICATION_NAME_KEY "process_name"

namespace ara
{
namespace com
{
namespace internal
{

ara::core::Vector<std::shared_ptr<ara::com::internal::proxy::ProxyFactory>> Runtime::DoFindServicesById(
    internal::ServiceId service_id,
    ara::com::InstanceIdentifier instance_id)
{
    using ProxyFactoryList = ara::core::Vector<std::shared_ptr<ara::com::internal::proxy::ProxyFactory>>;
    ProxyFactoryList result;
    for (internal::runtime::ProxyFactoryBuilder& factory : internal::runtime::ProxyFactoryBuilderList::GetInstance()) {
        ProxyFactoryList proxies = factory.createInstance(service_id, instance_id);
        result.insert(result.end(), std::make_move_iterator(proxies.begin()), std::make_move_iterator(proxies.end()));
    }

    return result;
}

ara::core::Vector<std::shared_ptr<ara::com::internal::proxy::ProxyFactory>> Runtime::DoFindServicesByIDs(
    internal::ServiceId service_id,
    ara::com::InstanceIdentifierContainer instance_ids)
{
    using ProxyFactoryList = ara::core::Vector<std::shared_ptr<ara::com::internal::proxy::ProxyFactory>>;
    ProxyFactoryList result;

    for (const auto& id : instance_ids) {
        auto proxies = Runtime::DoFindServicesById(service_id, id);
        result.insert(result.end(), std::make_move_iterator(proxies.begin()), std::make_move_iterator(proxies.end()));
    }

    return result;
}

FindServiceHandle Runtime::DoStartFindServiceById(internal::ServiceId service_id,
    ara::com::InstanceIdentifier instance_id,
    std::function<void(ServiceHandleContainer<std::shared_ptr<ara::com::internal::proxy::ProxyFactory>>,
        FindServiceHandle)> handler)
{
    static std::atomic<std::uint32_t> uid;
    FindServiceHandle handle{service_id, instance_id, uid.fetch_add(1)};
    for (internal::runtime::ProxyFactoryBuilder& factory : internal::runtime::ProxyFactoryBuilderList::GetInstance()) {
        factory.RegisterFindServiceHandle(handle, handler);
    }
    return handle;
}

void Runtime::StopFindServiceById(FindServiceHandle handle)
{
    for (internal::runtime::ProxyFactoryBuilder& factory : internal::runtime::ProxyFactoryBuilderList::GetInstance()) {
        factory.UnregisterFindServiceHandle(handle);
    }
}

void Runtime::OfferService(internal::skeleton::ServiceBase& service,
    internal::ServiceId service_id,
    ara::com::InstanceIdentifier instance_id)
{
    bool serviceRegistered{false};

    for (internal::runtime::ServiceRegistry& registry : internal::runtime::ServiceRegistryList::GetInstance()) {
        serviceRegistered |= registry.registerService(service, service_id, instance_id);
    }

    if (!serviceRegistered) {
        std::stringstream s;
        s << "Cannot register service " << service_id << " with instance identifier " << instance_id.ToString();
        throw std::runtime_error(s.str());
    }
}

void Runtime::StopOfferService(internal::skeleton::ServiceBase& service, internal::ServiceId service_id)
{
    for (internal::runtime::ServiceRegistry& registry : internal::runtime::ServiceRegistryList::GetInstance()) {
        registry.unregisterService(service, service_id);
    }
}

void Runtime::Init()
{
    static std::once_flag initialized;
    std::call_once(initialized, internal::runtime::Initialize);
}

Runtime& Runtime::GetInstance()
{
    static Runtime instance_;
    return instance_;
}

bool Runtime::GetInstanceNameFromManifest(ara::core::String& name)
{
    auto manifest = apd::manifestreader::OpenManifest("./etc/EM_MANIFEST.json");
    if (!manifest) {
        return false;
    }

    auto retval = manifest.Value()->GetValue<ara::core::String>(APPLICATION_NAME_KEY);
    if (retval) {
        name = retval.Value();
        return true;
    }

    return false;
}

void Runtime::SetDefaultInstanceName(ara::core::String name)
{
    ara::core::String instance_name = "no-name";

    if (!GetInstanceNameFromManifest(instance_name)) {
        instance_name = std::move(name);
    }

    GetInstance().DoSetInstanceName(std::move(instance_name));
}

void Runtime::DoSetInstanceName(ara::core::String name)
{
    instance_name_ = std::move(name);
}

const ara::core::String& Runtime::DoGetInstanceName() const
{
    return instance_name_;
}

}  // namespace internal
}  // namespace com
}  // namespace ara
