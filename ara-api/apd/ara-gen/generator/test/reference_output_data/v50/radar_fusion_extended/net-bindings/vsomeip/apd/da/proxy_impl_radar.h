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

#ifndef APD_DA_PROXY_IMPL_RADAR_H_
#define APD_DA_PROXY_IMPL_RADAR_H_

#include "service_desc_radar.h"
#include "apd/da/radar_proxy.h"

namespace apd
{
namespace da
{
namespace radar_binding
{
namespace vsomeip
{

class radarImpl
    : public proxy::radarProxyBase
    , public ::ara::com::internal::vsomeip::proxy::ProxyImplBase
{
public:
    using ProxyInterface = proxy::radarProxy;
    using ServiceDescriptor = descriptors::internal::Service;

    explicit radarImpl(ara::com::internal::vsomeip::types::InstanceId instance)
        : ::ara::com::internal::vsomeip::proxy::ProxyImplBase(ServiceDescriptor::service_id,
            instance,
            ServiceDescriptor::service_version_major,
            ServiceDescriptor::required_minimum_minor_version)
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
        , Adjust(instance)
        , Calibrate(instance)
        , FireAndForget(instance)
    { }

    virtual ~radarImpl()
    { }

    virtual proxy::fields::FrontObjectDistance& GetFrontObjectDistance() override
    {
        return FrontObjectDistance;
    }

    virtual proxy::fields::ObjectDetectionLimit& GetObjectDetectionLimit() override
    {
        return ObjectDetectionLimit;
    }

    virtual proxy::fields::RearObjectDistance& GetRearObjectDistance() override
    {
        return RearObjectDistance;
    }

    virtual proxy::fields::UpdateRate& GetUpdateRate() override
    {
        return UpdateRate;
    }

    virtual proxy::events::brakeEvent& GetbrakeEvent() override
    {
        return brakeEvent;
    }

    virtual proxy::events::driveEvent& GetdriveEvent() override
    {
        return driveEvent;
    }

    virtual proxy::events::parkingBrakeEvent& GetparkingBrakeEvent() override
    {
        return parkingBrakeEvent;
    }

    virtual proxy::triggers::brakeTrigger& GetbrakeTrigger() override
    {
        return brakeTrigger;
    }

    virtual proxy::triggers::parkingBrakeTrigger& GetparkingBrakeTrigger() override
    {
        return parkingBrakeTrigger;
    }

    virtual proxy::triggers::driveTrigger& GetdriveTrigger() override
    {
        return driveTrigger;
    }

    virtual apd::da::proxy::methods::Adjust& GetAdjust() override
    {
        return Adjust;
    }

    virtual apd::da::proxy::methods::Calibrate& GetCalibrate() override
    {
        return Calibrate;
    }

    virtual apd::da::proxy::methods::FireAndForget& GetFireAndForget() override
    {
        return FireAndForget;
    }

private:
    ara::com::internal::vsomeip::proxy::FieldImpl<descriptors::FrontObjectDistance,
        std::uint16_t>
        FrontObjectDistance;
    ara::com::internal::vsomeip::proxy::MutableFieldImpl<descriptors::ObjectDetectionLimit,
        std::uint16_t>
        ObjectDetectionLimit;
    ara::com::internal::vsomeip::proxy::FieldImpl<descriptors::RearObjectDistance,
        std::uint16_t>
        RearObjectDistance;
    ara::com::internal::vsomeip::proxy::MutableFieldImpl<descriptors::UpdateRate,
        std::uint32_t>
        UpdateRate;
    ara::com::internal::vsomeip::proxy::EventImpl<descriptors::brakeEvent,
        ::ara::com::sample::RadarObjects>
        brakeEvent;
    ara::com::internal::vsomeip::proxy::EventImpl<descriptors::driveEvent,
        ::ara::com::sample::RadarObjects>
        driveEvent;
    ara::com::internal::vsomeip::proxy::EventImpl<descriptors::parkingBrakeEvent,
        ::ara::com::sample::RadarObjects>
        parkingBrakeEvent;
    ara::com::internal::vsomeip::proxy::TriggerImpl<descriptors::brakeTrigger>
        brakeTrigger;
    ara::com::internal::vsomeip::proxy::TriggerImpl<descriptors::parkingBrakeTrigger>
        parkingBrakeTrigger;
    ara::com::internal::vsomeip::proxy::TriggerImpl<descriptors::driveTrigger>
        driveTrigger;
    ara::com::internal::vsomeip::proxy::MethodImpl<descriptors::Adjust,
        apd::da::proxy::methods::Adjust::signature_type>
        Adjust;
    ara::com::internal::vsomeip::proxy::MethodImpl<descriptors::Calibrate,
        apd::da::proxy::methods::Calibrate::signature_type>
        Calibrate;
    ara::com::internal::vsomeip::proxy::FireAndForgetMethodImpl<descriptors::FireAndForget,
        apd::da::proxy::methods::FireAndForget::signature_type>
        FireAndForget;
};

}  // namespace vsomeip
}  // namespace radar_binding
}  // namespace da
}  // namespace apd

#endif  // APD_DA_PROXY_IMPL_RADAR_H_
