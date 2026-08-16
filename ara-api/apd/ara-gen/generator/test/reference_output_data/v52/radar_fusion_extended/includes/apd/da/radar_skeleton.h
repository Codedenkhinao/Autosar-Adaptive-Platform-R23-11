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

#ifndef APD_DA_RADAR_SKELETON_H_
#define APD_DA_RADAR_SKELETON_H_

/// @uptrace{SWS_CM_01002, d2f3bafd74e2d96437f32039e4cb66cf21c6ea4c}
/// @file radar_skeleton.h

#include "ara/com/internal/skeleton/ara_skeleton_base.h"

#include "ara/com/illegal_state_exception.h"

/// @uptrace{SWS_CM_01004, 927d7087992b77e981c062063364f4b37257491b}
#include "radar_common.h"

namespace apd
{
namespace da
{
/// @uptrace{SWS_CM_01006, 6e4e9aecc42b4e90ca597f93f7e288c4b9f4d97d}
namespace skeleton
{

/// @uptrace{SWS_CM_01031, 9be0c94d65c594ed6b856534a3a81b302067dafd}
namespace fields
{
/// @uptrace{SWS_CM_00007, 42d730a95751bac3ee6019e706f92c406b2499b8}
using FrontObjectDistance = ara::com::internal::skeleton::FieldDispatcher<std::uint16_t>;
using ObjectDetectionLimit = ara::com::internal::skeleton::MutableFieldDispatcher<std::uint16_t>;
using RearObjectDistance = ara::com::internal::skeleton::FieldDispatcher<std::uint16_t>;
using UpdateRate = ara::com::internal::skeleton::MutableFieldDispatcher<std::uint32_t>;
}  // namespace fields

/// @uptrace{SWS_CM_01009, c3ba4a11e09c4eaa70f37d245e87b83d8ef7e034}
namespace events
{
/// @uptrace{SWS_CM_00003, b9c1ea1f304c4608e91d4b112aeded7f03b7122e}
using brakeEvent = ara::com::internal::skeleton::EventDispatcher<::ara::com::sample::RadarObjects>;
using driveEvent = ara::com::internal::skeleton::EventDispatcher<::ara::com::sample::RadarObjects>;
using parkingBrakeEvent = ara::com::internal::skeleton::EventDispatcher<::ara::com::sample::RadarObjects>;
}  // namespace events

namespace triggers
{
using brakeTrigger = ara::com::internal::skeleton::TriggerDispatcher;
using parkingBrakeTrigger = ara::com::internal::skeleton::TriggerDispatcher;
using driveTrigger = ara::com::internal::skeleton::TriggerDispatcher;
}  // namespace triggers

/// @uptrace{SWS_CM_00002, 0000000000000000000000000000000000000000}
class radarSkeleton
    : public apd::da::radar
    , public ara::com::internal::skeleton::TypedServiceImplBase<radarSkeleton>
{
public:
    /// @uptrace{SWS_CM_00130, 49420bf4cd1712e0807b93803e526ff2fcde4051}
    radarSkeleton(ara::com::InstanceIdentifier instanceID,
        ara::com::MethodCallProcessingMode mode = ara::com::MethodCallProcessingMode::kEvent)
        : ara::com::internal::skeleton::TypedServiceImplBase<radarSkeleton>(instanceID, mode)
    { }

    /// @uptrace{SWS_CM_00152, 99054700be95a839552bfef7fbe27acae7ba9009}
    radarSkeleton(ara::core::InstanceSpecifier instanceSpec,
        ara::com::MethodCallProcessingMode mode = ara::com::MethodCallProcessingMode::kEvent)
        : ara::com::internal::skeleton::TypedServiceImplBase<radarSkeleton>(std::move(instanceSpec), mode)
    { }

    /// @uptrace{SWS_CM_00153, 56dfb5a3414a2d7677caa0764f8e7ac2297e8429}
    radarSkeleton(ara::com::InstanceIdentifierContainer instanceIDs,
        ara::com::MethodCallProcessingMode mode = ara::com::MethodCallProcessingMode::kEvent)
        : ara::com::internal::skeleton::TypedServiceImplBase<radarSkeleton>(std::move(instanceIDs), mode)
    { }

    virtual ~radarSkeleton()
    {
        StopOfferService();
    }

    /// @brief Skeleton shall be move constructable.
    ///
    /// @uptrace{SWS_CM_00135, 3e590d73cd77c5afbc592cec60094e43c8dfbf97}
    explicit radarSkeleton(radarSkeleton&&) = default;

    /// @brief Skeleton shall be move assignable.
    ///
    /// @uptrace{SWS_CM_00135, 3e590d73cd77c5afbc592cec60094e43c8dfbf97}
    radarSkeleton& operator=(radarSkeleton&&) = default;

    /// @brief Skeleton shall not be copy constructable.
    ///
    /// @uptrace{SWS_CM_00134, 988e39db973396943ac710bbeb3a6e4af033b727}
    explicit radarSkeleton(const radarSkeleton&) = delete;

    /// @brief Skeleton shall not be copy assignable.
    ///
    /// @uptrace{SWS_CM_00134, 988e39db973396943ac710bbeb3a6e4af033b727}
    radarSkeleton& operator=(const radarSkeleton&) = delete;

ara::core::Result<void> OfferService()
{
        if (!FrontObjectDistance.IsInitialized()) {
            throw ara::com::IllegalStateException(
                "Attempt to offer service \"/apd/da/radar\" with uninitialized field \"FrontObjectDistance\"");
        }


        if (!FrontObjectDistance.IsGetHandlerRegistered()) {
            return ara::core::Result<void>::FromError({ara::com::ComErrorDomainErrc::kFieldValueIsNotValid});
        }
        if (!ObjectDetectionLimit.IsInitialized()) {
            throw ara::com::IllegalStateException(
                "Attempt to offer service \"/apd/da/radar\" with uninitialized field \"ObjectDetectionLimit\"");
        }

        if (!ObjectDetectionLimit.IsSetHandlerRegistered()) {
            return ara::core::Result<void>::FromError({ara::com::ComErrorDomainErrc::kSetHandlerNotSet});
        }

        if (!RearObjectDistance.IsInitialized()) {
            throw ara::com::IllegalStateException(
                "Attempt to offer service \"/apd/da/radar\" with uninitialized field \"RearObjectDistance\"");
        }


        if (!RearObjectDistance.IsGetHandlerRegistered()) {
            return ara::core::Result<void>::FromError({ara::com::ComErrorDomainErrc::kFieldValueIsNotValid});
        }
        if (!UpdateRate.IsInitialized()) {
            throw ara::com::IllegalStateException(
                "Attempt to offer service \"/apd/da/radar\" with uninitialized field \"UpdateRate\"");
        }

        if (!UpdateRate.IsSetHandlerRegistered()) {
            return ara::core::Result<void>::FromError({ara::com::ComErrorDomainErrc::kSetHandlerNotSet});
        }

        if (!UpdateRate.IsGetHandlerRegistered()) {
            return ara::core::Result<void>::FromError({ara::com::ComErrorDomainErrc::kFieldValueIsNotValid});
        }

        return ara::com::internal::skeleton::TypedServiceImplBase<radarSkeleton>::OfferService();
}

    /// @uptrace{SWS_CM_00191, c9e4ef897dde0973430081b2e4fd437ac1ee47e0}
    /// @uptrace{SWS_CM_90434, ecb58f8b378e8363b6c343c9806a23d5d6c70f33}
    using apd::da::radar::AdjustOutput;
    virtual ara::core::Future<AdjustOutput> Adjust(
        const ::ara::com::sample::Position& target_position
    ) = 0;
    using apd::da::radar::CalibrateOutput;
    virtual ara::core::Future<CalibrateOutput> Calibrate(
        const ::String& configuration,
        const ::ara::com::sample::FusionVariant& variant
    ) = 0;
    virtual void FireAndForget(
        const ::ara::com::sample::Position& position,
        const ::ara::com::sample::FusionVariant& variant,
        const ::ara::com::sample::FloatWithAttachedCompuMethod& one_more_argument
    ) = 0;
    fields::FrontObjectDistance FrontObjectDistance;
    fields::ObjectDetectionLimit ObjectDetectionLimit;
    fields::RearObjectDistance RearObjectDistance;
    fields::UpdateRate UpdateRate;
    events::brakeEvent brakeEvent;
    events::driveEvent driveEvent;
    events::parkingBrakeEvent parkingBrakeEvent;
    triggers::brakeTrigger brakeTrigger;
    triggers::parkingBrakeTrigger parkingBrakeTrigger;
    triggers::driveTrigger driveTrigger;
};

}  // namespace skeleton
}  // namespace da
}  // namespace apd

#endif  // APD_DA_RADAR_SKELETON_H_
