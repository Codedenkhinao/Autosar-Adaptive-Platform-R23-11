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

#ifndef ARA_GEN_EVENTS_SKELETON_H_
#define ARA_GEN_EVENTS_SKELETON_H_

/// @uptrace{SWS_CM_01002, d2f3bafd74e2d96437f32039e4cb66cf21c6ea4c}
/// @file events_skeleton.h

#include "ara/com/internal/skeleton/ara_skeleton_base.h"

#include "ara/com/illegal_state_exception.h"

/// @uptrace{SWS_CM_01004, 927d7087992b77e981c062063364f4b37257491b}
#include "events_common.h"

namespace ara
{
namespace gen
{
/// @uptrace{SWS_CM_01006, 6e4e9aecc42b4e90ca597f93f7e288c4b9f4d97d}
namespace skeleton
{

/// @uptrace{SWS_CM_01009, c3ba4a11e09c4eaa70f37d245e87b83d8ef7e034}
namespace events
{
/// @uptrace{SWS_CM_00003, b9c1ea1f304c4608e91d4b112aeded7f03b7122e}
using Array = ara::com::internal::skeleton::EventDispatcher<::ArrayCppIdt>;
using ArrayOfStructures = ara::com::internal::skeleton::EventDispatcher<::ArrayOfStructuresCppIdt>;
using AssociativeMap = ara::com::internal::skeleton::EventDispatcher<::AssociativeMapCppIdt>;
using Structure = ara::com::internal::skeleton::EventDispatcher<::StructureCppIdt>;
using StructureOfArrays = ara::com::internal::skeleton::EventDispatcher<::StructureOfArraysCppIdt>;
using StructureWithOptional = ara::com::internal::skeleton::EventDispatcher<::StructureWithOptionalCppIdt>;
using TypeRef = ara::com::internal::skeleton::EventDispatcher<::TypeRefCppIdt>;
using Vector = ara::com::internal::skeleton::EventDispatcher<::VectorCppIdt>;
}  // namespace events

/// @uptrace{SWS_CM_00002, 0000000000000000000000000000000000000000}
class eventsSkeleton
    : public ara::gen::events
    , public ara::com::internal::skeleton::TypedServiceImplBase<eventsSkeleton>
{
public:
    /// @uptrace{SWS_CM_00130, 49420bf4cd1712e0807b93803e526ff2fcde4051}
    eventsSkeleton(ara::com::InstanceIdentifier instanceID,
        ara::com::MethodCallProcessingMode mode = ara::com::MethodCallProcessingMode::kEvent)
        : ara::com::internal::skeleton::TypedServiceImplBase<eventsSkeleton>(instanceID, mode)
    { }

    /// @uptrace{SWS_CM_00152, 99054700be95a839552bfef7fbe27acae7ba9009}
    eventsSkeleton(ara::core::InstanceSpecifier instanceSpec,
        ara::com::MethodCallProcessingMode mode = ara::com::MethodCallProcessingMode::kEvent)
        : ara::com::internal::skeleton::TypedServiceImplBase<eventsSkeleton>(std::move(instanceSpec), mode)
    { }

    /// @uptrace{SWS_CM_00153, 56dfb5a3414a2d7677caa0764f8e7ac2297e8429}
    eventsSkeleton(ara::com::InstanceIdentifierContainer instanceIDs,
        ara::com::MethodCallProcessingMode mode = ara::com::MethodCallProcessingMode::kEvent)
        : ara::com::internal::skeleton::TypedServiceImplBase<eventsSkeleton>(std::move(instanceIDs), mode)
    { }

    virtual ~eventsSkeleton()
    {
        StopOfferService();
    }

    /// @brief Skeleton shall be move constructable.
    ///
    /// @uptrace{SWS_CM_00135, 3e590d73cd77c5afbc592cec60094e43c8dfbf97}
    explicit eventsSkeleton(eventsSkeleton&&) = default;

    /// @brief Skeleton shall be move assignable.
    ///
    /// @uptrace{SWS_CM_00135, 3e590d73cd77c5afbc592cec60094e43c8dfbf97}
    eventsSkeleton& operator=(eventsSkeleton&&) = default;

    /// @brief Skeleton shall not be copy constructable.
    ///
    /// @uptrace{SWS_CM_00134, 988e39db973396943ac710bbeb3a6e4af033b727}
    explicit eventsSkeleton(const eventsSkeleton&) = delete;

    /// @brief Skeleton shall not be copy assignable.
    ///
    /// @uptrace{SWS_CM_00134, 988e39db973396943ac710bbeb3a6e4af033b727}
    eventsSkeleton& operator=(const eventsSkeleton&) = delete;

ara::core::Result<void> OfferService()
{

        return ara::com::internal::skeleton::TypedServiceImplBase<eventsSkeleton>::OfferService();
}

    events::Array Array;
    events::ArrayOfStructures ArrayOfStructures;
    events::AssociativeMap AssociativeMap;
    events::Structure Structure;
    events::StructureOfArrays StructureOfArrays;
    events::StructureWithOptional StructureWithOptional;
    events::TypeRef TypeRef;
    events::Vector Vector;
};

}  // namespace skeleton
}  // namespace gen
}  // namespace ara

#endif  // ARA_GEN_EVENTS_SKELETON_H_
