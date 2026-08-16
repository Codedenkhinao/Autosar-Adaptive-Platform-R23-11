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

#ifndef ARA_COM_SAMPLE_SERVICE_DESC_RADAR_H_
#define ARA_COM_SAMPLE_SERVICE_DESC_RADAR_H_

#include "ara/com/sample/radar_common.h"
#include "ara/com/sample/radar_commonC.h"

#include "ara/com/internal/dds_idl/types.h"


namespace ara
{
namespace com
{
namespace sample
{
namespace radar_binding
{
namespace dds
{
namespace descriptors
{

namespace internal
{
struct Service
{
    static constexpr ara::com::internal::dds::types::ServiceVersionMajor kMajorVersion
        = 0x1;
    static constexpr ara::com::internal::dds::types::ServiceVersionMinor kMinorVersion
        = 0x0;
    static constexpr ara::com::internal::dds::types::DomainId kDomainId = 42;
    static constexpr char const* kServiceId = "Radar";
    static constexpr char const* service_qos_profile = "default";
    static constexpr uint32_t blacklisted_versions_length = 0;
    static constexpr ara::com::internal::dds::types::BlacklistedVersion blacklisted_versions[]{
        // Just a placeholder due to blacklisted versions absence.
        // Value will never be used but required for compilation.
        {0x0, 0x0}
    };
};
}  // namespace internal

struct brakeEvent : public internal::Service
{
    static constexpr char const* topic_name = "DdsTopicBrakeEvent";
    static constexpr char const* qos_profile = "default";
};

struct parkingBrakeEvent : public internal::Service
{
    static constexpr char const* topic_name = "DdsTopicParkingBrakeEvent";
    static constexpr char const* qos_profile = "default";
};

struct brakeTrigger : public internal::Service
{
    static constexpr char const* topic_name = "DdsTopicBrakeTrigger";
    static constexpr char const* qos_profile = "default";
};

struct parkingBrakeTrigger : public internal::Service
{
    static constexpr char const* topic_name = "DdsTopicParkingBrakeTrigger";
    static constexpr char const* qos_profile = "default";
};

struct Adjust : public internal::Service
{
    static constexpr char const* input_topic_name = "DdsTopicMethodRequest";
    static constexpr char const* output_topic_name = "DdsTopicMethodReply";
    static constexpr int32_t kMethodHash
        = ::dds_types::ara::com::sample::Radar_Method_Adjust_Hash;
    static constexpr char const* qos_profile = "default";
};

struct Calibrate : public internal::Service
{
    static constexpr char const* input_topic_name = "DdsTopicMethodRequest";
    static constexpr char const* output_topic_name = "DdsTopicMethodReply";
    static constexpr int32_t kMethodHash
        = ::dds_types::ara::com::sample::Radar_Method_Calibrate_Hash;
    static constexpr char const* qos_profile = "default";
};

struct FireAndForget : public internal::Service
{
    static constexpr char const* input_topic_name = "DdsTopicMethodRequest";
    static constexpr char const* output_topic_name = "DdsTopicMethodReply";
    static constexpr int32_t kMethodHash
        = ::dds_types::ara::com::sample::Radar_Method_FireAndForget_Hash;
    static constexpr char const* qos_profile = "default";
};

struct FrontObjectDistanceFieldEvent : public internal::Service
{
    static constexpr auto topic_name = "DdsTopicFrontObjectDistanceNotifier";
    static constexpr auto qos_profile = "default";
};

/// @uptrace{SWS_CM_11144, cb95589c0af5f2ba36bee52dfa49c4c50e1c7c86}
struct ObjectDetectionLimitFieldSetter : public internal::Service
{
    static constexpr char const* input_topic_name = "DdsTopicFieldRequest";
    static constexpr char const* output_topic_name = "DdsTopicFieldReply";
    static constexpr int32_t kMethodHash = ::dds_types::ara::com::sample::Radar_Field_Set_ObjectDetectionLimit_Hash;
    static constexpr char const* qos_profile = "default";
};

/// @uptrace{SWS_CM_11144, cb95589c0af5f2ba36bee52dfa49c4c50e1c7c86}
struct RearObjectDistanceFieldGetter : public internal::Service
{
    static constexpr char const* input_topic_name = "DdsTopicFieldRequest";
    static constexpr char const* output_topic_name = "DdsTopicFieldReply";
    static constexpr int32_t kMethodHash = ::dds_types::ara::com::sample::Radar_Field_Get_RearObjectDistance_Hash;
    static constexpr char const* qos_profile = "default";
};

struct UpdateRateFieldEvent : public internal::Service
{
    static constexpr auto topic_name = "DdsTopicUpdateRateNotifier";
    static constexpr auto qos_profile = "default";
};

/// @uptrace{SWS_CM_11144, cb95589c0af5f2ba36bee52dfa49c4c50e1c7c86}
struct UpdateRateFieldGetter : public internal::Service
{
    static constexpr char const* input_topic_name = "DdsTopicFieldRequest";
    static constexpr char const* output_topic_name = "DdsTopicFieldReply";
    static constexpr int32_t kMethodHash = ::dds_types::ara::com::sample::Radar_Field_Get_UpdateRate_Hash;
    static constexpr char const* qos_profile = "default";
};

/// @uptrace{SWS_CM_11144, cb95589c0af5f2ba36bee52dfa49c4c50e1c7c86}
struct UpdateRateFieldSetter : public internal::Service
{
    static constexpr char const* input_topic_name = "DdsTopicFieldRequest";
    static constexpr char const* output_topic_name = "DdsTopicFieldReply";
    static constexpr int32_t kMethodHash = ::dds_types::ara::com::sample::Radar_Field_Set_UpdateRate_Hash;
    static constexpr char const* qos_profile = "default";
};

}  // namespace descriptors
}  // namespace dds
}  // namespace radar_binding
}  // namespace sample
}  // namespace com
}  // namespace ara

#endif  // ARA_COM_SAMPLE_SERVICE_DESC_RADAR_H_
