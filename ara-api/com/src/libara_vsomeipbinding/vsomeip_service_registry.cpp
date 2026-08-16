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

#include <memory>
#include <sstream>
#include <unordered_map>

#include "ara/com/internal/vsomeip/vsomeip_service_registry.h"
#include "ara/com/internal/vsomeip/vsomeip_service_mapping.h"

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

VSomeIPServiceRegistryImpl::VSomeIPServiceRegistryImpl()
{ }

bool VSomeIPServiceRegistryImpl::registerService(internal::skeleton::ServiceBase& service,
    ServiceId service_id,
    ara::com::InstanceIdentifier instance_id)
{
    auto optionalId = common::ToTransportIdentifier(instance_id);

    if (!optionalId) {
        return false;
    }
    ::vsomeip::instance_t vsomeip_instance_id = *optionalId;

    RegisteredObjectsMap::const_iterator registered_object = std::find_if(registered_objects_.begin(),
        registered_objects_.end(),
        [service_id, vsomeip_instance_id](const RegisteredObjectsMap::value_type& o) -> bool {
            return (service_id == o.second.service_id_ && vsomeip_instance_id == o.second.instance_id_);
        });
    if (registered_object != registered_objects_.end()) {
        // The object was re-registered, so only check if this was done consistently
        std::stringstream s;
        s << "Registering the same service, service_id: " << service_id << ", instance_id:" << vsomeip_instance_id
          << "!";
        throw std::runtime_error(s.str());
    } else {
        const VSomeIPServiceMapping::Mapping* mapping = VSomeIPServiceMapping::GetMappingForServiceId(service_id);
        if (mapping) {
            std::unique_ptr<internal::skeleton::ServiceBase> adapter
                = mapping->GetSkeleton(service, vsomeip_instance_id);
            if (adapter) {
                registered_objects_.emplace(
                    &service, RegisteredObject{std::move(adapter), service_id, vsomeip_instance_id});
            }
        }
    }
    return true;
}

void VSomeIPServiceRegistryImpl::unregisterService(internal::skeleton::ServiceBase& service, ServiceId service_id)
{
    static_cast<void>(service_id);
    RegisteredObjectsMap::const_iterator registered_object = registered_objects_.find(&service);
    if (registered_object != registered_objects_.end()) {
        registered_objects_.erase(registered_object);
    }
}

}  // namespace runtime
}  // namespace vsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
