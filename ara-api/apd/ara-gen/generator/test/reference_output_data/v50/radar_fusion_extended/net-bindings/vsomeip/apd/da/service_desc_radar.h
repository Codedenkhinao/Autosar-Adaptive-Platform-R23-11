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

#ifndef APD_DA_SERVICE_DESC_RADAR_H_
#define APD_DA_SERVICE_DESC_RADAR_H_

#include "apd/da/radar_common.h"

#include "ara/com/internal/vsomeip/vsomeip_types.h"

namespace apd
{
namespace da
{
namespace radar_binding
{
namespace vsomeip
{
namespace descriptors
{

namespace internal
{
struct Service
{
    static constexpr ara::com::internal::vsomeip::types::ServiceId service_id
        = 0x63;
    static constexpr ara::com::internal::vsomeip::types::ServiceVersionMajor service_version_major
        = 0x1;
    static constexpr ara::com::internal::vsomeip::types::ServiceVersionMinor service_version_minor
        = 0x0;
    static constexpr ara::com::internal::vsomeip::types::ServiceVersionMinor required_minimum_minor_version
        = 0xFFFFFFFF;
    static constexpr bool is_minimum_minor_policy_enabled = false;
    static constexpr uint32_t blacklisted_versions_length = 0;
    static constexpr ara::com::internal::vsomeip::types::BlacklistedVersion blacklisted_versions[]{
        // Just a placeholder due to blacklisted versions absence.
        // Value will never be used but required for compilation.
        {0x0, 0x0}
    };
};
}  // namespace internal

struct Adjust: public internal::Service
{
    static constexpr ara::com::internal::vsomeip::types::MethodId method_id
        = 0x7d00;
    static constexpr bool is_reliable = false;
};

struct Calibrate: public internal::Service
{
    static constexpr ara::com::internal::vsomeip::types::MethodId method_id
        = 0x7d0a;
    static constexpr bool is_reliable = false;
};

struct FireAndForget: public internal::Service
{
    static constexpr ara::com::internal::vsomeip::types::MethodId method_id
        = 0x7d14;
    static constexpr bool is_reliable = false;
};

struct FrontObjectDistance : public internal::Service
{
    static constexpr ara::com::internal::vsomeip::types::EventId event_id
        = 0xa7fc;
    static constexpr ara::com::internal::vsomeip::types::MethodId get_method_id
        = ara::com::internal::vsomeip::types::UndefinedMethodId;
    static constexpr bool is_getter_reliable = false;
    static constexpr ara::com::internal::vsomeip::types::EventGroupId event_groups[]{0x4};
};

struct ObjectDetectionLimit : public internal::Service
{
    static constexpr ara::com::internal::vsomeip::types::EventId event_id
        = ara::com::internal::vsomeip::types::UndefinedEventId;
    static constexpr ara::com::internal::vsomeip::types::MethodId get_method_id
        = ara::com::internal::vsomeip::types::UndefinedMethodId;
    static constexpr bool is_getter_reliable = false;
    // Just a placeholder due to field notifier absence. Value will never be used but required for compilation.
    static constexpr ara::com::internal::vsomeip::types::EventGroupId event_groups[]{0x0};
    static constexpr ara::com::internal::vsomeip::types::MethodId set_method_id
        = 0xbc3;
    static constexpr bool is_setter_reliable = true;
};

struct RearObjectDistance : public internal::Service
{
    static constexpr ara::com::internal::vsomeip::types::EventId event_id
        = ara::com::internal::vsomeip::types::UndefinedEventId;
    static constexpr ara::com::internal::vsomeip::types::MethodId get_method_id
        = 0xbbe;
    static constexpr bool is_getter_reliable = true;
    // Just a placeholder due to field notifier absence. Value will never be used but required for compilation.
    static constexpr ara::com::internal::vsomeip::types::EventGroupId event_groups[]{0x0};
};

struct UpdateRate : public internal::Service
{
    static constexpr ara::com::internal::vsomeip::types::EventId event_id
        = 0xa7f8;
    static constexpr ara::com::internal::vsomeip::types::MethodId get_method_id
        = 0xbb9;
    static constexpr bool is_getter_reliable = true;
    static constexpr ara::com::internal::vsomeip::types::EventGroupId event_groups[]{0x3};
    static constexpr ara::com::internal::vsomeip::types::MethodId set_method_id
        = 0xbba;
    static constexpr bool is_setter_reliable = true;
};

struct brakeEvent : public internal::Service
{
    static constexpr ara::com::internal::vsomeip::types::EventId event_id
        = 0x9c41;
    static constexpr ara::com::internal::vsomeip::types::EventGroupId event_groups[]
        {0x1};
};

struct parkingBrakeEvent : public internal::Service
{
    static constexpr ara::com::internal::vsomeip::types::EventId event_id
        = 0x9c42;
    static constexpr ara::com::internal::vsomeip::types::EventGroupId event_groups[]
        {0x2};
};

struct driveEvent : public internal::Service
{
    static constexpr ara::com::internal::vsomeip::types::EventId event_id
        = 0x9c47;
    static constexpr ara::com::internal::vsomeip::types::EventGroupId event_groups[]
        {0x7};
};

struct brakeTrigger : public internal::Service
{
    static constexpr ara::com::internal::vsomeip::types::EventId event_id
        = 0x9c48;
    static constexpr ara::com::internal::vsomeip::types::EventGroupId event_groups[]
        {0x8};
};

}  // namespace descriptors
}  // namespace vsomeip
}  // namespace radar_binding
}  // namespace da
}  // namespace apd

#endif  // APD_DA_SERVICE_DESC_RADAR_H_
