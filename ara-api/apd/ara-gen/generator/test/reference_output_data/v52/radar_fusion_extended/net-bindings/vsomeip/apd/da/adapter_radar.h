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

#ifndef APD_DA_ADAPTER_RADAR_H_
#define APD_DA_ADAPTER_RADAR_H_

#include "ara/com/internal/vsomeip/skeleton/vsomeip_skeleton_base.h"
#include "service_desc_radar.h"
#include "apd/da/radar_skeleton.h"

#include <cstdlib>

namespace apd
{
namespace da
{
namespace radar_binding
{
namespace vsomeip
{

class radarServiceAdapter : public ::ara::com::internal::vsomeip::skeleton::ServiceImplBase
{
public:
    using ServiceInterface = skeleton::radarSkeleton;
    using ServiceDescriptor = descriptors::internal::Service;

    radarServiceAdapter(ServiceInterface& service,
        ara::com::internal::vsomeip::types::InstanceId instance)
        : ::ara::com::internal::vsomeip::skeleton::ServiceImplBase(service, instance)
        , FrontObjectDistance(instance)
        , ObjectDetectionLimit(instance)
        , RearObjectDistance(instance)
        , UpdateRate(instance)
        , brakeEvent(instance)
        , driveEvent(instance)
        , parkingBrakeEvent(instance)
        , brakeTrigger(instance)
        , parkingBrakeTrigger(instance)
        , driveTrigger(instance)
    {
        Connect(service);
        RegisterMethodDispatcher(ServiceDescriptor::service_id,
            [this](const std::shared_ptr<::vsomeip::message>& msg) { DispatchMethodCall(msg); });
        OfferService(ServiceDescriptor::service_id,
            GetInstanceId(),
            ServiceDescriptor::service_version_major,
            ServiceDescriptor::service_version_minor);
        OfferEvent(ServiceDescriptor::service_id,
            GetInstanceId(),
            descriptors::brakeEvent::event_id,
            descriptors::brakeEvent::event_groups);
        OfferEvent(ServiceDescriptor::service_id,
            GetInstanceId(),
            descriptors::driveEvent::event_id,
            descriptors::driveEvent::event_groups);
        OfferEvent(ServiceDescriptor::service_id,
            GetInstanceId(),
            descriptors::parkingBrakeEvent::event_id,
            descriptors::parkingBrakeEvent::event_groups);
        OfferEvent(ServiceDescriptor::service_id,
            GetInstanceId(),
            descriptors::brakeTrigger::event_id,
            descriptors::brakeTrigger::event_groups);
        OfferEvent(ServiceDescriptor::service_id,
            GetInstanceId(),
            descriptors::parkingBrakeTrigger::event_id,
            descriptors::parkingBrakeTrigger::event_groups);
        OfferEvent(ServiceDescriptor::service_id,
            GetInstanceId(),
            descriptors::driveTrigger::event_id,
            descriptors::driveTrigger::event_groups);
        OfferField(ServiceDescriptor::service_id,
            GetInstanceId(),
            descriptors::FrontObjectDistance::event_id,
            descriptors::FrontObjectDistance::event_groups);
        // OfferField call skipped due to notifier absence for field "ObjectDetectionLimit".
        // OfferField call skipped due to notifier absence for field "RearObjectDistance".
        OfferField(ServiceDescriptor::service_id,
            GetInstanceId(),
            descriptors::UpdateRate::event_id,
            descriptors::UpdateRate::event_groups);
    }

    virtual ~radarServiceAdapter()
    {
        StopOfferEvent(descriptors::brakeEvent::service_id,
            GetInstanceId(),
            descriptors::brakeEvent::event_id);
        StopOfferEvent(descriptors::driveEvent::service_id,
            GetInstanceId(),
            descriptors::driveEvent::event_id);
        StopOfferEvent(descriptors::parkingBrakeEvent::service_id,
            GetInstanceId(),
            descriptors::parkingBrakeEvent::event_id);
        StopOfferEvent(descriptors::brakeTrigger::service_id,
            GetInstanceId(),
            descriptors::brakeTrigger::event_id);
        StopOfferEvent(descriptors::parkingBrakeTrigger::service_id,
            GetInstanceId(),
            descriptors::parkingBrakeTrigger::event_id);
        StopOfferEvent(descriptors::driveTrigger::service_id,
            GetInstanceId(),
            descriptors::driveTrigger::event_id);
        StopOfferField(descriptors::FrontObjectDistance::service_id,
            GetInstanceId(),
            descriptors::FrontObjectDistance::event_id);
        // StopOfferField call skipped due to notifier absence for field "ObjectDetectionLimit".
        // StopOfferField call skipped due to notifier absence for field "RearObjectDistance".
        StopOfferField(descriptors::UpdateRate::service_id,
            GetInstanceId(),
            descriptors::UpdateRate::event_id);
        StopOfferService(ServiceDescriptor::service_id,
            GetInstanceId(),
            ServiceDescriptor::service_version_major,
            ServiceDescriptor::service_version_minor);
        UnregisterMethodDispatcher(ServiceDescriptor::service_id);
        Disconnect(dynamic_cast<ServiceInterface&>(service_));
    }

protected:
    void DispatchMethodCall(const std::shared_ptr<::vsomeip::message>& msg)
    {
        ServiceInterface& service = dynamic_cast<ServiceInterface&>(service_);
        switch (msg->get_method()) {
        case descriptors::Adjust::method_id:
            HandleCall(service, &ServiceInterface::Adjust, msg);
            break;
        case descriptors::Calibrate::method_id:
            HandleCall(service, &ServiceInterface::Calibrate, msg);
            break;
        case descriptors::FireAndForget::method_id:
            HandleCall(service, &ServiceInterface::FireAndForget, msg);
            break;
        default:
            std::abort();
            break;
        }
    }

private:
    void Connect(ServiceInterface& service)
    {
        service.AddDelegate(*this);
        service.FrontObjectDistance.AddDelegate(FrontObjectDistance);
        service.ObjectDetectionLimit.AddDelegate(ObjectDetectionLimit);
        service.RearObjectDistance.AddDelegate(RearObjectDistance);
        service.UpdateRate.AddDelegate(UpdateRate);
        service.brakeEvent.AddDelegate(brakeEvent);
        service.driveEvent.AddDelegate(driveEvent);
        service.parkingBrakeEvent.AddDelegate(parkingBrakeEvent);
        service.brakeTrigger.AddDelegate(brakeTrigger);
        service.parkingBrakeTrigger.AddDelegate(parkingBrakeTrigger);
        service.driveTrigger.AddDelegate(driveTrigger);
    }

    void Disconnect(ServiceInterface& service)
    {
        service.RemoveDelegate(*this);
        service.FrontObjectDistance.RemoveDelegate(FrontObjectDistance);
        service.ObjectDetectionLimit.RemoveDelegate(ObjectDetectionLimit);
        service.RearObjectDistance.RemoveDelegate(RearObjectDistance);
        service.UpdateRate.RemoveDelegate(UpdateRate);
        service.brakeEvent.RemoveDelegate(brakeEvent);
        service.driveEvent.RemoveDelegate(driveEvent);
        service.parkingBrakeEvent.RemoveDelegate(parkingBrakeEvent);
        service.brakeTrigger.RemoveDelegate(brakeTrigger);
        service.parkingBrakeTrigger.RemoveDelegate(parkingBrakeTrigger);
        service.driveTrigger.RemoveDelegate(driveTrigger);
    }

    ara::com::internal::vsomeip::skeleton::FieldImpl<std::uint16_t, descriptors::FrontObjectDistance>
        FrontObjectDistance;
    ara::com::internal::vsomeip::skeleton::MutableFieldImpl<std::uint16_t, descriptors::ObjectDetectionLimit>
        ObjectDetectionLimit;
    ara::com::internal::vsomeip::skeleton::FieldImpl<std::uint16_t, descriptors::RearObjectDistance>
        RearObjectDistance;
    ara::com::internal::vsomeip::skeleton::MutableFieldImpl<std::uint32_t, descriptors::UpdateRate>
        UpdateRate;
    ara::com::internal::vsomeip::skeleton::EventImpl<::ara::com::sample::RadarObjects, descriptors::brakeEvent>
        brakeEvent;
    ara::com::internal::vsomeip::skeleton::EventImpl<::ara::com::sample::RadarObjects, descriptors::driveEvent>
        driveEvent;
    ara::com::internal::vsomeip::skeleton::EventImpl<::ara::com::sample::RadarObjects, descriptors::parkingBrakeEvent>
        parkingBrakeEvent;
    ara::com::internal::vsomeip::skeleton::TriggerImpl<descriptors::brakeTrigger>
        brakeTrigger;
    ara::com::internal::vsomeip::skeleton::TriggerImpl<descriptors::parkingBrakeTrigger>
        parkingBrakeTrigger;
    ara::com::internal::vsomeip::skeleton::TriggerImpl<descriptors::driveTrigger>
        driveTrigger;
};

}  // namespace vsomeip
}  // namespace radar_binding
}  // namespace da
}  // namespace apd

#endif  // APD_DA_ADAPTER_RADAR_H_
