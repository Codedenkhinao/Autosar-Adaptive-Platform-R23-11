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

#ifndef ARA_COM_SAMPLE_PROXY_IMPL_RADAR_H_
#define ARA_COM_SAMPLE_PROXY_IMPL_RADAR_H_

#include "ara/com/internal/dds_idl/proxy/proxy_base.h"
#include "ara/com/internal/dds_idl/error_domains.h"
#include "service_desc_radar.h"
#include "ara/com/sample/radar_proxy.h"
#include "ara/com/sample/type_info_radar_field_reply.h"
#include "ara/com/sample/type_info_radar_field_request.h"
#include "ara/com/sample/type_info_radar_method_reply.h"
#include "ara/com/sample/type_info_radar_method_request.h"
#include "ara/com/sample/type_info_radarobjectseventtype.h"
#include "type_info_uint16_tfieldnotifiertype.h"
#include "type_info_uint32_tfieldnotifiertype.h"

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

struct MethodAdjust
{
    using request_t = ::dds_types::ara::com::sample::Radar_Method_Request;
    using reply_t = ::dds_types::ara::com::sample::Radar_Method_Reply;

    using input_t = ::dds_types::ara::com::sample::Radar_Method_Adjust_In;
    using output_t = ::dds_types::ara::com::sample::Radar_Method_Adjust_Out;
    using result_t = ::dds_types::ara::com::sample::Radar_Method_Adjust_Result;

    using ara_output_t = ara::com::sample::radar::AdjustOutput;
    using signature_t = ara_output_t(
        const ::ara::com::sample::Position& target_position
    );

    static void SetRequestData(request_t& request, input_t const& data)
    {
        request.data.Adjust(data);
    }

    template <typename Promise>
    static void SetPromiseValue(Promise& promise, reply_t const& reply)
    {
        if (reply.data.Adjust()._d() == DDS::RETCODE_OK) {
            promise.set_value(ara::com::internal::dds::ConvertFromIdl(reply.data.Adjust().result()));
        } else if (reply.data.Adjust()._d() == DDS::RETCODE_ERROR) {
            promise.SetError(ara::com::internal::dds::ConvertFromIdl(reply.data.Adjust().error()));
        } else {
            assert(false);
        }
    }
};

struct MethodCalibrate
{
    using request_t = ::dds_types::ara::com::sample::Radar_Method_Request;
    using reply_t = ::dds_types::ara::com::sample::Radar_Method_Reply;

    using input_t = ::dds_types::ara::com::sample::Radar_Method_Calibrate_In;
    using output_t = ::dds_types::ara::com::sample::Radar_Method_Calibrate_Out;
    using result_t = ::dds_types::ara::com::sample::Radar_Method_Calibrate_Result;

    using ara_output_t = ara::com::sample::radar::CalibrateOutput;
    using signature_t = ara_output_t(
        const ::String& configuration,
        const ::ara::com::sample::FusionVariant& variant
    );

    static void SetRequestData(request_t& request, input_t const& data)
    {
        request.data.Calibrate(data);
    }

    template <typename Promise>
    static void SetPromiseValue(Promise& promise, reply_t const& reply)
    {
        if (reply.data.Calibrate()._d() == DDS::RETCODE_OK) {
            promise.set_value(ara::com::internal::dds::ConvertFromIdl(reply.data.Calibrate().result()));
        } else if (reply.data.Calibrate()._d() == DDS::RETCODE_ERROR) {
            promise.SetError(ara::com::internal::dds::ConvertFromIdl(reply.data.Calibrate().error()));
        } else {
            assert(false);
        }
    }
};

struct MethodFireAndForget
{
    using request_t = ::dds_types::ara::com::sample::Radar_Method_Request;
    using reply_t = ::dds_types::ara::com::sample::Radar_Method_Reply;

    using input_t = ::dds_types::ara::com::sample::Radar_Method_FireAndForget_In;
    using output_t = ::dds_types::ara::com::sample::Radar_Method_FireAndForget_Out;
    using result_t = ::dds_types::ara::com::sample::Radar_Method_FireAndForget_Result;

    using ara_output_t = void;
    using signature_t = ara_output_t(
        const ::ara::com::sample::Position& position,
        const ::ara::com::sample::FusionVariant& variant
    );

    static void SetRequestData(request_t& request, input_t const& data)
    {
        request.data.FireAndForget(data);
    }

    template <typename Promise>
    static void SetPromiseValue(Promise& promise, reply_t const& reply)
    {
        if (reply.data.FireAndForget()._d() == DDS::RETCODE_OK) {
            promise.set_value();
        } else if (reply.data.FireAndForget()._d() == DDS::RETCODE_ERROR) {
            promise.SetError(ara::com::internal::dds::ConvertFromIdl(reply.data.FireAndForget().error()));
        } else {
            assert(false);
        }
    }
};

struct FieldFrontObjectDistance
{
    using data_t = std::uint16_t;
    static constexpr bool has_notifier = true;
    using event_descriptor_t = descriptors::FrontObjectDistanceFieldEvent;
    static constexpr bool has_getter = false;
    using getter_descriptor_t = ara::com::internal::dds::types::NullType;
    using getter_t = ara::com::internal::dds::types::NullType;
    static constexpr bool has_setter = false;
    using setter_descriptor_t = ara::com::internal::dds::types::NullType;
    using setter_t = ara::com::internal::dds::types::NullType;
};

struct MethodSetObjectDetectionLimit
{
    using request_t = ::dds_types::ara::com::sample::Radar_Field_Request;
    using reply_t = ::dds_types::ara::com::sample::Radar_Field_Reply;

    using input_t = ::dds_types::ara::com::sample::Radar_Field_Set_ObjectDetectionLimit_In;
    using output_t = ::dds_types::ara::com::sample::Radar_Field_Set_ObjectDetectionLimit_Out;
    using result_t = ::dds_types::ara::com::sample::Radar_Field_Set_ObjectDetectionLimit_Result;

    using signature_t = std::uint16_t(
        ara::com::internal::ConstBaseRef<std::uint16_t>);

    /// @uptrace{SWS_CM_11151, 807d3b5b70c20f76d09cc5990d5c6665aa594c24}
    static void SetRequestData(request_t& request, input_t const& data)
    {
        request.data.setObjectDetectionLimit(data);
    }

    template <typename Promise>
    static void SetPromiseValue(Promise& promise, reply_t const& reply)
    {
        if (reply.data.setObjectDetectionLimit()._d() == DDS::RETCODE_OK) {
            promise.set_value(ara::com::internal::dds::ConvertFromIdl(reply.data.setObjectDetectionLimit().result().result_));
        } else if (reply.data.setObjectDetectionLimit()._d() == DDS::RETCODE_ERROR) {
            promise.SetError(ara::com::internal::dds::ConvertFromIdl(reply.data.setObjectDetectionLimit().error()));
        } else {
            assert(false);
        }
    }
};

struct FieldObjectDetectionLimit
{
    using data_t = std::uint16_t;
    static constexpr bool has_notifier = false;
    using event_descriptor_t = ara::com::internal::dds::types::NullType;
    static constexpr bool has_getter = false;
    using getter_descriptor_t = ara::com::internal::dds::types::NullType;
    using getter_t = ara::com::internal::dds::types::NullType;
    static constexpr bool has_setter = true;
    using setter_descriptor_t = descriptors::ObjectDetectionLimitFieldSetter;
    using setter_t = MethodSetObjectDetectionLimit;
};

struct MethodGetRearObjectDistance
{
    using request_t = ::dds_types::ara::com::sample::Radar_Field_Request;
    using reply_t = ::dds_types::ara::com::sample::Radar_Field_Reply;

    using input_t = ::dds_types::ara::com::sample::Radar_Field_Get_RearObjectDistance_In;
    using output_t = ::dds_types::ara::com::sample::Radar_Field_Get_RearObjectDistance_Out;
    using result_t = ::dds_types::ara::com::sample::Radar_Field_Get_RearObjectDistance_Result;

    using signature_t = std::uint16_t();

    /// @uptrace{SWS_CM_11151, 807d3b5b70c20f76d09cc5990d5c6665aa594c24}
    static void SetRequestData(request_t& request, input_t const& data)
    {
        request.data.getRearObjectDistance(data);
    }

    template <typename Promise>
    static void SetPromiseValue(Promise& promise, reply_t const& reply)
    {
        if (reply.data.getRearObjectDistance()._d() == DDS::RETCODE_OK) {
            promise.set_value(ara::com::internal::dds::ConvertFromIdl(reply.data.getRearObjectDistance().result().result_));
        } else if (reply.data.getRearObjectDistance()._d() == DDS::RETCODE_ERROR) {
            promise.SetError(ara::com::internal::dds::ConvertFromIdl(reply.data.getRearObjectDistance().error()));
        } else {
            assert(false);
        }
    }
};

struct FieldRearObjectDistance
{
    using data_t = std::uint16_t;
    static constexpr bool has_notifier = false;
    using event_descriptor_t = ara::com::internal::dds::types::NullType;
    static constexpr bool has_getter = true;
    using getter_descriptor_t = descriptors::RearObjectDistanceFieldGetter;
    using getter_t = MethodGetRearObjectDistance;
    static constexpr bool has_setter = false;
    using setter_descriptor_t = ara::com::internal::dds::types::NullType;
    using setter_t = ara::com::internal::dds::types::NullType;
};

struct MethodGetUpdateRate
{
    using request_t = ::dds_types::ara::com::sample::Radar_Field_Request;
    using reply_t = ::dds_types::ara::com::sample::Radar_Field_Reply;

    using input_t = ::dds_types::ara::com::sample::Radar_Field_Get_UpdateRate_In;
    using output_t = ::dds_types::ara::com::sample::Radar_Field_Get_UpdateRate_Out;
    using result_t = ::dds_types::ara::com::sample::Radar_Field_Get_UpdateRate_Result;

    using signature_t = std::uint32_t();

    /// @uptrace{SWS_CM_11151, 807d3b5b70c20f76d09cc5990d5c6665aa594c24}
    static void SetRequestData(request_t& request, input_t const& data)
    {
        request.data.getUpdateRate(data);
    }

    template <typename Promise>
    static void SetPromiseValue(Promise& promise, reply_t const& reply)
    {
        if (reply.data.getUpdateRate()._d() == DDS::RETCODE_OK) {
            promise.set_value(ara::com::internal::dds::ConvertFromIdl(reply.data.getUpdateRate().result().result_));
        } else if (reply.data.getUpdateRate()._d() == DDS::RETCODE_ERROR) {
            promise.SetError(ara::com::internal::dds::ConvertFromIdl(reply.data.getUpdateRate().error()));
        } else {
            assert(false);
        }
    }
};

struct MethodSetUpdateRate
{
    using request_t = ::dds_types::ara::com::sample::Radar_Field_Request;
    using reply_t = ::dds_types::ara::com::sample::Radar_Field_Reply;

    using input_t = ::dds_types::ara::com::sample::Radar_Field_Set_UpdateRate_In;
    using output_t = ::dds_types::ara::com::sample::Radar_Field_Set_UpdateRate_Out;
    using result_t = ::dds_types::ara::com::sample::Radar_Field_Set_UpdateRate_Result;

    using signature_t = std::uint32_t(
        ara::com::internal::ConstBaseRef<std::uint32_t>);

    /// @uptrace{SWS_CM_11151, 807d3b5b70c20f76d09cc5990d5c6665aa594c24}
    static void SetRequestData(request_t& request, input_t const& data)
    {
        request.data.setUpdateRate(data);
    }

    template <typename Promise>
    static void SetPromiseValue(Promise& promise, reply_t const& reply)
    {
        if (reply.data.setUpdateRate()._d() == DDS::RETCODE_OK) {
            promise.set_value(ara::com::internal::dds::ConvertFromIdl(reply.data.setUpdateRate().result().result_));
        } else if (reply.data.setUpdateRate()._d() == DDS::RETCODE_ERROR) {
            promise.SetError(ara::com::internal::dds::ConvertFromIdl(reply.data.setUpdateRate().error()));
        } else {
            assert(false);
        }
    }
};

struct FieldUpdateRate
{
    using data_t = std::uint32_t;
    static constexpr bool has_notifier = true;
    using event_descriptor_t = descriptors::UpdateRateFieldEvent;
    static constexpr bool has_getter = true;
    using getter_descriptor_t = descriptors::UpdateRateFieldGetter;
    using getter_t = MethodGetUpdateRate;
    static constexpr bool has_setter = true;
    using setter_descriptor_t = descriptors::UpdateRateFieldSetter;
    using setter_t = MethodSetUpdateRate;
};

class radarImpl
    : public proxy::radarProxyBase
    , public ::ara::com::internal::dds::proxy::ProxyImplBase
{
public:
    using ProxyInterface = proxy::radarProxy;
    using ServiceDescriptor = descriptors::internal::Service;

    explicit radarImpl(
        ara::com::InstanceIdentifier instance,
        ara::com::internal::dds::common::HandleInfo handle)
        : ::ara::com::internal::dds::proxy::ProxyImplBase(ServiceDescriptor::kServiceId,
            instance,
            ServiceDescriptor::kMajorVersion,
            ServiceDescriptor::kMinorVersion,
            handle)
        , brakeEvent(instance, handle)
        , parkingBrakeEvent(instance, handle)
        , Adjust(instance, handle)
        , Calibrate(instance, handle)
        , FireAndForget(instance, handle)
        , FrontObjectDistance(instance, handle)
        , ObjectDetectionLimit(instance, handle)
        , RearObjectDistance(instance, handle)
        , UpdateRate(instance, handle)
        , brakeTrigger(instance, handle)
        , parkingBrakeTrigger(instance, handle)
    { }

    virtual ~radarImpl()
    { }

    virtual proxy::events::brakeEvent& GetbrakeEvent() override
    {
        return brakeEvent;
    }

    virtual proxy::events::parkingBrakeEvent& GetparkingBrakeEvent() override
    {
        return parkingBrakeEvent;
    }

    virtual proxy::methods::Adjust& GetAdjust() override
    {
        return Adjust;
    }

    virtual proxy::methods::Calibrate& GetCalibrate() override
    {
        return Calibrate;
    }

    virtual proxy::methods::FireAndForget& GetFireAndForget() override
    {
        return FireAndForget;
    }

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

    virtual proxy::triggers::brakeTrigger& GetbrakeTrigger() override
    {
        return brakeTrigger;
    }

    virtual proxy::triggers::parkingBrakeTrigger& GetparkingBrakeTrigger() override
    {
        return parkingBrakeTrigger;
    }

private:
    ara::com::internal::dds::proxy::EventImpl<descriptors::brakeEvent,
        ::ara::com::sample::RadarObjects>
        brakeEvent;
    ara::com::internal::dds::proxy::EventImpl<descriptors::parkingBrakeEvent,
        ::ara::com::sample::RadarObjects>
        parkingBrakeEvent;
    ara::com::internal::dds::proxy::TriggerImpl<descriptors::brakeTrigger>
        brakeTrigger;
    ara::com::internal::dds::proxy::TriggerImpl<descriptors::parkingBrakeTrigger>
        parkingBrakeTrigger;
  ara::com::internal::dds::proxy::MethodImpl<descriptors::Adjust,
      MethodAdjust,
      typename MethodAdjust::signature_t>
      Adjust;
  ara::com::internal::dds::proxy::MethodImpl<descriptors::Calibrate,
      MethodCalibrate,
      typename MethodCalibrate::signature_t>
      Calibrate;
  ara::com::internal::dds::proxy::FireAndForgetMethodImpl<descriptors::FireAndForget,
      MethodFireAndForget,
      typename MethodFireAndForget::signature_t>
      FireAndForget;
  ara::com::internal::dds::proxy::FieldImpl<FieldFrontObjectDistance>
      FrontObjectDistance;
  ara::com::internal::dds::proxy::MutableFieldImpl<FieldObjectDetectionLimit>
      ObjectDetectionLimit;
  ara::com::internal::dds::proxy::FieldImpl<FieldRearObjectDistance>
      RearObjectDistance;
  ara::com::internal::dds::proxy::MutableFieldImpl<FieldUpdateRate>
      UpdateRate;
};

}  // namespace dds
}  // namespace radar_binding
}  // namespace sample
}  // namespace com
}  // namespace ara

#endif  // ARA_COM_SAMPLE_PROXY_IMPL_RADAR_H_
