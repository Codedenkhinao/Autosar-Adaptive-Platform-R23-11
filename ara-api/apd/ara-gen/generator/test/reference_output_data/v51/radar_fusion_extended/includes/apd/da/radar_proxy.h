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

#ifndef APD_DA_RADAR_PROXY_H_
#define APD_DA_RADAR_PROXY_H_

/// @uptrace{SWS_CM_01002, d2f3bafd74e2d96437f32039e4cb66cf21c6ea4c}
/// @file radar_proxy.h

#include "ara/com/internal/proxy/ara_proxy_base.h"

/// @uptrace{SWS_CM_01004, 927d7087992b77e981c062063364f4b37257491b}
#include "radar_common.h"

namespace apd
{
namespace da
{
/// @uptrace{SWS_CM_01007, 88ef225b5884ea3fdc8755fc53fea48afed903f4}
namespace proxy
{

/// @uptrace{SWS_CM_01015, 59be4eb7efe5fc3f44ee7245fe7925bb417b1760}
namespace methods
{
/// @uptrace{SWS_CM_00006, 3e74581599ecad932637e0ad3e1a0dcec62f2a5f}
using Adjust = ara::com::internal::proxy::Method<apd::da::radar::AdjustOutput(
    const ::ara::com::sample::Position&
)>;
using Calibrate = ara::com::internal::proxy::Method<apd::da::radar::CalibrateOutput(
    const ::String&,
    const ::ara::com::sample::FusionVariant&
)>;
using FireAndForget = ara::com::internal::proxy::FireAndForgetMethod<void(
    const ::ara::com::sample::Position&,
    const ::ara::com::sample::FusionVariant&,
    const ::ara::com::sample::FloatWithAttachedCompuMethod&
)>;
}  // namespace methods

/// @uptrace{SWS_CM_01031, 9be0c94d65c594ed6b856534a3a81b302067dafd}
namespace fields
{
using FrontObjectDistance = ara::com::internal::proxy::Field<std::uint16_t>;
using ObjectDetectionLimit = ara::com::internal::proxy::MutableField<std::uint16_t>;
using RearObjectDistance = ara::com::internal::proxy::Field<std::uint16_t>;
using UpdateRate = ara::com::internal::proxy::MutableField<std::uint32_t>;
}  // namespace fields

/// @uptrace{SWS_CM_01009, c3ba4a11e09c4eaa70f37d245e87b83d8ef7e034}
namespace events
{
/// @uptrace{SWS_CM_00005, 0de7ac7dc8067e6ab2ad095a9097d02d83e7f83d}
using brakeEvent = ara::com::internal::proxy::Event<::ara::com::sample::RadarObjects>;
using driveEvent = ara::com::internal::proxy::Event<::ara::com::sample::RadarObjects>;
using parkingBrakeEvent = ara::com::internal::proxy::Event<::ara::com::sample::RadarObjects>;
}  // namespace events

namespace triggers
{
using brakeTrigger = ara::com::internal::proxy::Trigger;
using parkingBrakeTrigger = ara::com::internal::proxy::Trigger;
using driveTrigger = ara::com::internal::proxy::Trigger;
}  // namespace triggers

class radarProxyBase
    : public ara::com::internal::proxy::ProxyBindingBase
    , public apd::da::radar
{
public:
    virtual methods::Adjust& GetAdjust() = 0;
    virtual methods::Calibrate& GetCalibrate() = 0;
    virtual methods::FireAndForget& GetFireAndForget() = 0;
    virtual fields::FrontObjectDistance& GetFrontObjectDistance() = 0;
    virtual fields::ObjectDetectionLimit& GetObjectDetectionLimit() = 0;
    virtual fields::RearObjectDistance& GetRearObjectDistance() = 0;
    virtual fields::UpdateRate& GetUpdateRate() = 0;
    virtual events::brakeEvent& GetbrakeEvent() = 0;
    virtual events::driveEvent& GetdriveEvent() = 0;
    virtual events::parkingBrakeEvent& GetparkingBrakeEvent() = 0;
    virtual triggers::brakeTrigger& GetbrakeTrigger() = 0;
    virtual triggers::parkingBrakeTrigger& GetparkingBrakeTrigger() = 0;
    virtual triggers::driveTrigger& GetdriveTrigger() = 0;
};

/// @uptrace{SWS_CM_00004, 0000000000000000000000000000000000000000}
class radarProxy
    : public ara::com::internal::proxy::ProxyBase<radarProxyBase>
    , public apd::da::radar
{
public:
    /// @brief Proxy constructor.
    ///
    /// @uptrace{SWS_CM_00131, a4bb0196ec1ba17aed6d599f4dc3259f7b7ed02b}
    explicit radarProxy(const HandleType& proxy_base_factory)
        : ara::com::internal::proxy::ProxyBase<radarProxyBase>(proxy_base_factory)
        , Adjust(proxy_base_->GetAdjust())
        , Calibrate(proxy_base_->GetCalibrate())
        , FireAndForget(proxy_base_->GetFireAndForget())
        , FrontObjectDistance(proxy_base_->GetFrontObjectDistance())
        , ObjectDetectionLimit(proxy_base_->GetObjectDetectionLimit())
        , RearObjectDistance(proxy_base_->GetRearObjectDistance())
        , UpdateRate(proxy_base_->GetUpdateRate())
        , brakeEvent(proxy_base_->GetbrakeEvent())
        , driveEvent(proxy_base_->GetdriveEvent())
        , parkingBrakeEvent(proxy_base_->GetparkingBrakeEvent())
        , brakeTrigger(proxy_base_->GetbrakeTrigger())
        , parkingBrakeTrigger(proxy_base_->GetparkingBrakeTrigger())
        , driveTrigger(proxy_base_->GetdriveTrigger())
    { }

    /// @brief Proxy shall be move constructable.
    ///
    /// @uptrace{SWS_CM_00137, c198eaaf815fde7c1ebe1f7c31a75bf1ccc57f19}
    explicit radarProxy(radarProxy&&) = default;

    /// @brief Proxy shall be move assignable.
    ///
    /// @uptrace{SWS_CM_00137, c198eaaf815fde7c1ebe1f7c31a75bf1ccc57f19}
    radarProxy& operator=(radarProxy&&) = default;

    /// @brief Proxy shall not be copy constructable.
    ///
    /// @uptrace{SWS_CM_00136, 2565b350c03a33dff1af61b8fc65aacbccb7ea9a}
    explicit radarProxy(const radarProxy&) = delete;

    /// @brief Proxy shall not be copy assignable.
    ///
    /// @uptrace{SWS_CM_00136, 2565b350c03a33dff1af61b8fc65aacbccb7ea9a}
    radarProxy& operator=(const radarProxy&) = delete;

    /// @uptrace{SWS_CM_00196, 7a3e693c28c07e29c40d2948111153dfdad683be}
    methods::Adjust& Adjust;
    methods::Calibrate& Calibrate;
    methods::FireAndForget& FireAndForget;
    fields::FrontObjectDistance& FrontObjectDistance;
    fields::ObjectDetectionLimit& ObjectDetectionLimit;
    fields::RearObjectDistance& RearObjectDistance;
    fields::UpdateRate& UpdateRate;
    events::brakeEvent& brakeEvent;
    events::driveEvent& driveEvent;
    events::parkingBrakeEvent& parkingBrakeEvent;
    triggers::brakeTrigger& brakeTrigger;
    triggers::parkingBrakeTrigger& parkingBrakeTrigger;
    triggers::driveTrigger& driveTrigger;
};

}  // namespace proxy
}  // namespace da
}  // namespace apd

#endif  // APD_DA_RADAR_PROXY_H_
