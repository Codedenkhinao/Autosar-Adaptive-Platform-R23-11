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

#include "ara/com/internal/dds_idl/service_registry.h"
#include "ara/com/internal/dds_idl/service_mapping.h"
#include "ara/com/internal/dds_idl/service_instance_manifest.h"

#include <memory>
#include <sstream>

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

DdsServiceRegistryImpl::DdsServiceRegistryImpl(ServiceInstanceManifest& manifest)
    : manifest_(manifest)
{ }

bool DdsServiceRegistryImpl::registerService(internal::skeleton::ServiceBase& service,
    ServiceId service_id,
    ara::com::InstanceIdentifier instance_id)
{
    if (!common::ToTransportIdentifier(instance_id)) {
        return false;
    }
    RegisteredObjectsMap::const_iterator registered_object = std::find_if(registered_objects_.begin(),
        registered_objects_.end(),
        [service_id, instance_id](const RegisteredObjectsMap::value_type& o) -> bool {
            return (service_id == o.second.service_id_ && instance_id == o.second.instance_id_);
        });

    if (registered_object != registered_objects_.end()) {
        // The object was re-registered, so only check if this was done consistently
        common::logger().LogError()
            << "DdsServiceRegistryImpl::registerService(): Registering the same service, service_id: " << service_id
            << ", instance_id:" << instance_id.ToString() << "!";
        return false;
    }

    const DdsServiceMapping::Mapping* mapping = DdsServiceMapping::GetMappingForServiceId(service_id);
    if (!mapping) {
        common::logger().LogError()
            << "DdsServiceRegistryImpl::registerService(): there is no mapping for service with id " << service_id;
        return false;
    }

    auto instanceProperties = manifest_.getPrividedInstanceProperties(instance_id);
    if (!instanceProperties) {
        common::logger().LogError()
            << "DdsServiceRegistryImpl::registerService(): there is no manifest for instance with id "
            << instance_id.ToString();
        return false;
    }

    auto participant
        = DomainParticipant::get(instanceProperties.Value()->domainId_, instanceProperties.Value()->qosProfile_);
    if (!participant) {
        common::logger().LogError() << "DdsServiceRegistryImpl::registerService(): participant is nil";
        return false;
    }

    auto deployment_id = mapping->GetDeploymentId();
    common::ServiceInfo info{deployment_id, instance_id};

    auto publisher = participant->GetPublisher(info);
    if (!publisher) {
        common::logger().LogError() << "DdsServiceRegistryImpl::registerService(): publisher is nil";
        return false;
    }

    auto subscriber = participant->GetSubscriber(info);
    if (!subscriber) {
        common::logger().LogError() << "DdsServiceRegistryImpl::registerService(): subscriber is nil";
        return false;
    }

    std::unique_ptr<internal::skeleton::ServiceBase> adapter
        = mapping->GetSkeleton(service, instance_id, {participant, publisher, subscriber});
    if (!adapter) {
        common::logger().LogError() << "DdsServiceRegistryImpl::registerService(): adapter is nil";
        return false;
    }

    registered_objects_.emplace(&service, RegisteredObject{std::move(adapter), service_id, instance_id});
    return true;
}

void DdsServiceRegistryImpl::unregisterService(internal::skeleton::ServiceBase& service, ServiceId)
{
    RegisteredObjectsMap::const_iterator registered_object = registered_objects_.find(&service);
    if (registered_object != registered_objects_.end()) {
        registered_objects_.erase(registered_object);
    }
}

}  // namespace runtime
}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara
