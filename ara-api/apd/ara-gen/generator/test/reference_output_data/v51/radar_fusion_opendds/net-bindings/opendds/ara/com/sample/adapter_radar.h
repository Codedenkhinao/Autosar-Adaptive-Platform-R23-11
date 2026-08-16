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

#ifndef ARA_COM_SAMPLE_ADAPTER_RADAR_H_
#define ARA_COM_SAMPLE_ADAPTER_RADAR_H_

#include "ara/com/internal/dds_idl/skeleton/skeleton_base.h"
#include "service_desc_radar.h"
#include "ara/com/sample/radar_skeleton.h"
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
    using invoker_t = std::function<ara::core::Future<ara_output_t>(request_t const&)>;

    static void SetReplyData(reply_t& reply, ara::core::Result<ara_output_t> const& data)
    {
        result_t result;
        if (data.HasValue()) {
            result.result(ara::com::internal::dds::ConvertToIdl(data.Value()));
        } else {
            result.error(ara::com::internal::dds::ConvertToIdl(data.Error()));
        }

        reply.data.Adjust(result);
    }

    template <class T>
    static auto CreateInvoker(T& service)
    {
        return [&](MethodAdjust::request_t const& request) {
            auto input = request.data.Adjust();
            return service.Adjust(
                ara::com::internal::dds::ConvertFromIdl(input.target_position)
            );
        };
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
    using invoker_t = std::function<ara::core::Future<ara_output_t>(request_t const&)>;

    static void SetReplyData(reply_t& reply, ara::core::Result<ara_output_t> const& data)
    {
        result_t result;
        if (data.HasValue()) {
            result.result(ara::com::internal::dds::ConvertToIdl(data.Value()));
        } else {
            result.error(ara::com::internal::dds::ConvertToIdl(data.Error()));
        }

        reply.data.Calibrate(result);
    }

    template <class T>
    static auto CreateInvoker(T& service)
    {
        return [&](MethodCalibrate::request_t const& request) {
            auto input = request.data.Calibrate();
            return service.Calibrate(
                ara::com::internal::dds::ConvertFromIdl(input.configuration),
                ara::com::internal::dds::ConvertFromIdl(input.variant)
            );
        };
    }
};
struct MethodFireAndForget
{
    using request_t = ::dds_types::ara::com::sample::Radar_Method_Request;
    using reply_t = ::dds_types::ara::com::sample::Radar_Method_Reply;

    using input_t = ::dds_types::ara::com::sample::Radar_Method_FireAndForget_In;
    using output_t = ::dds_types::ara::com::sample::Radar_Method_FireAndForget_Out;
    using result_t = ::dds_types::ara::com::sample::Radar_Method_FireAndForget_Result;

    using invoker_t = std::function<ara::core::Future<void>(request_t const&)>;

    static void SetReplyData(reply_t& reply, ara::core::Result<void> const& data)
    {
        result_t result;
        if (data.HasValue()) {
            result.result(output_t());
        } else {
            result.error(ara::com::internal::dds::ConvertToIdl(data.Error()));
        }

        reply.data.FireAndForget(result);
    }

    template <class T>
    static auto CreateInvoker(T& service)
    {
        return [&](MethodFireAndForget::request_t const& request) {
            auto input = request.data.FireAndForget();
            service.FireAndForget(
                ara::com::internal::dds::ConvertFromIdl(input.position),
                ara::com::internal::dds::ConvertFromIdl(input.variant)
            );
            ara::core::Promise<void> dummy;
            dummy.set_value();
            return dummy.get_future();
        };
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

    using ara_output_t = std::uint16_t;
    using invoker_t = std::function<ara::core::Future<ara_output_t>(request_t const&)>;

    static void SetReplyData(reply_t& reply, ara::core::Result<ara_output_t> const& data)
    {
        result_t result;

        if (data.HasValue()) {
            output_t output;
            output.result_ = ara::com::internal::dds::ConvertToIdl(data.Value());
            result.result(output);
        } else {
            result.error(ara::com::internal::dds::ConvertToIdl(data.Error()));
        }

        reply.data.setObjectDetectionLimit(result);
    }

    template <typename T>
    static auto WrapHandler(T& handler)
    {
        return [handler](MethodSetObjectDetectionLimit::request_t const& request) {
            return handler(
                ara::com::internal::dds::ConvertFromIdl(request.data.setObjectDetectionLimit().ObjectDetectionLimit));
        };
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

    using ara_output_t = std::uint16_t;
    using invoker_t = std::function<ara::core::Future<ara_output_t>(request_t const&)>;

    static void SetReplyData(reply_t& reply, ara::core::Result<ara_output_t> const& data)
    {
        result_t result;
        if (data.HasValue()) {
            output_t output;
            output.result_ = ara::com::internal::dds::ConvertToIdl(data.Value());
            result.result(output);
        } else {
            result.error(ara::com::internal::dds::ConvertToIdl(data.Error()));
        }

        reply.data.getRearObjectDistance(result);
    }

    template <typename T>
    static auto WrapHandler(T& handler)
    {
        return [handler](MethodGetRearObjectDistance::request_t const& request) {
            (void)request;
            return handler();
        };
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

    using ara_output_t = std::uint32_t;
    using invoker_t = std::function<ara::core::Future<ara_output_t>(request_t const&)>;

    static void SetReplyData(reply_t& reply, ara::core::Result<ara_output_t> const& data)
    {
        result_t result;
        if (data.HasValue()) {
            output_t output;
            output.result_ = ara::com::internal::dds::ConvertToIdl(data.Value());
            result.result(output);
        } else {
            result.error(ara::com::internal::dds::ConvertToIdl(data.Error()));
        }

        reply.data.getUpdateRate(result);
    }

    template <typename T>
    static auto WrapHandler(T& handler)
    {
        return [handler](MethodGetUpdateRate::request_t const& request) {
            (void)request;
            return handler();
        };
    }
};

struct MethodSetUpdateRate
{
    using request_t = ::dds_types::ara::com::sample::Radar_Field_Request;
    using reply_t = ::dds_types::ara::com::sample::Radar_Field_Reply;

    using input_t = ::dds_types::ara::com::sample::Radar_Field_Set_UpdateRate_In;
    using output_t = ::dds_types::ara::com::sample::Radar_Field_Set_UpdateRate_Out;
    using result_t = ::dds_types::ara::com::sample::Radar_Field_Set_UpdateRate_Result;

    using ara_output_t = std::uint32_t;
    using invoker_t = std::function<ara::core::Future<ara_output_t>(request_t const&)>;

    static void SetReplyData(reply_t& reply, ara::core::Result<ara_output_t> const& data)
    {
        result_t result;

        if (data.HasValue()) {
            output_t output;
            output.result_ = ara::com::internal::dds::ConvertToIdl(data.Value());
            result.result(output);
        } else {
            result.error(ara::com::internal::dds::ConvertToIdl(data.Error()));
        }

        reply.data.setUpdateRate(result);
    }

    template <typename T>
    static auto WrapHandler(T& handler)
    {
        return [handler](MethodSetUpdateRate::request_t const& request) {
            return handler(
                ara::com::internal::dds::ConvertFromIdl(request.data.setUpdateRate().UpdateRate));
        };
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

class radarServiceAdapter : public ::ara::com::internal::dds::skeleton::ServiceImpl
{
public:
    using ServiceInterface = skeleton::radarSkeleton;
    using ServiceDescriptor = descriptors::internal::Service;

    radarServiceAdapter(ServiceInterface& service,
        ara::com::InstanceIdentifier instance,
        ara::com::internal::dds::common::HandleInfo handle)
        : ::ara::com::internal::dds::skeleton::ServiceImpl(service, ServiceDescriptor::kServiceId, instance, handle)
        , brakeEvent(instance)
        , parkingBrakeEvent(instance)
        , Adjust(instance)
        , Calibrate(instance)
        , FireAndForget(instance)
        , FrontObjectDistance(instance)
        , ObjectDetectionLimit(instance)
        , RearObjectDistance(instance)
        , UpdateRate(instance)
        , brakeTrigger(instance)
        , parkingBrakeTrigger(instance)
    {
        Connect(service);
        OfferEvent(brakeEvent);
        OfferEvent(parkingBrakeEvent);
        OfferMethod(Adjust);
        OfferMethod(Calibrate);
        OfferMethod(FireAndForget);
        OfferField(FrontObjectDistance);
        OfferField(ObjectDetectionLimit);
        OfferField(RearObjectDistance);
        OfferField(UpdateRate);
        OfferEvent(brakeTrigger);
        OfferEvent(parkingBrakeTrigger);
        OfferService(ServiceDescriptor::kServiceId,
            instance,
            ServiceDescriptor::kMajorVersion,
            ServiceDescriptor::kMinorVersion);
    }

    virtual ~radarServiceAdapter()
    {
        StopOfferService();
        StopOfferField(FrontObjectDistance);
        StopOfferField(ObjectDetectionLimit);
        StopOfferField(RearObjectDistance);
        StopOfferField(UpdateRate);
        StopOfferMethod(Adjust);
        StopOfferMethod(Calibrate);
        StopOfferMethod(FireAndForget);
        StopOfferEvent(brakeEvent);
        StopOfferEvent(parkingBrakeEvent);
        StopOfferEvent(brakeTrigger);
        StopOfferEvent(parkingBrakeTrigger);
        Disconnect(dynamic_cast<ServiceInterface&>(service_));
    }

private:
    ara::com::internal::dds::skeleton::EventImpl<
        ::ara::com::sample::RadarObjects,
        descriptors::brakeEvent>
        brakeEvent;
    ara::com::internal::dds::skeleton::EventImpl<
        ::ara::com::sample::RadarObjects,
        descriptors::parkingBrakeEvent>
        parkingBrakeEvent;
    ara::com::internal::dds::skeleton::MethodImpl<
        MethodAdjust,
        descriptors::Adjust>
        Adjust;
    ara::com::internal::dds::skeleton::MethodImpl<
        MethodCalibrate,
        descriptors::Calibrate>
        Calibrate;
    ara::com::internal::dds::skeleton::MethodImpl<
        MethodFireAndForget,
        descriptors::FireAndForget>
        FireAndForget;
    ara::com::internal::dds::skeleton::FieldImpl<
        FieldFrontObjectDistance>
        FrontObjectDistance;
    ara::com::internal::dds::skeleton::MutableFieldImpl<
        FieldObjectDetectionLimit>
        ObjectDetectionLimit;
    ara::com::internal::dds::skeleton::FieldImpl<
        FieldRearObjectDistance>
        RearObjectDistance;
    ara::com::internal::dds::skeleton::MutableFieldImpl<
        FieldUpdateRate>
        UpdateRate;
    ara::com::internal::dds::skeleton::TriggerImpl<
        descriptors::brakeTrigger>
        brakeTrigger;
    ara::com::internal::dds::skeleton::TriggerImpl<
        descriptors::parkingBrakeTrigger>
        parkingBrakeTrigger;

    void Connect(ServiceInterface& service)
    {
        service.AddDelegate(*this);
        service.brakeEvent.AddDelegate(brakeEvent);
        service.parkingBrakeEvent.AddDelegate(parkingBrakeEvent);
        Adjust.SetInvoker(MethodAdjust::CreateInvoker(dynamic_cast<ServiceInterface&>(service_)));
        Calibrate.SetInvoker(MethodCalibrate::CreateInvoker(dynamic_cast<ServiceInterface&>(service_)));
        FireAndForget.SetInvoker(MethodFireAndForget::CreateInvoker(dynamic_cast<ServiceInterface&>(service_)));
        service.FrontObjectDistance.AddDelegate(FrontObjectDistance);
        service.ObjectDetectionLimit.AddDelegate(ObjectDetectionLimit);
        service.RearObjectDistance.AddDelegate(RearObjectDistance);
        service.UpdateRate.AddDelegate(UpdateRate);
        service.brakeTrigger.AddDelegate(brakeTrigger);
        service.parkingBrakeTrigger.AddDelegate(parkingBrakeTrigger);
    }

    void Disconnect(ServiceInterface& service)
    {
        service.RemoveDelegate(*this);
        service.brakeEvent.RemoveDelegate(brakeEvent);
        service.parkingBrakeEvent.RemoveDelegate(parkingBrakeEvent);
        Adjust.SetInvoker(nullptr);
        Calibrate.SetInvoker(nullptr);
        FireAndForget.SetInvoker(nullptr);
        service.FrontObjectDistance.RemoveDelegate(FrontObjectDistance);
        service.ObjectDetectionLimit.RemoveDelegate(ObjectDetectionLimit);
        service.RearObjectDistance.RemoveDelegate(RearObjectDistance);
        service.UpdateRate.RemoveDelegate(UpdateRate);
        service.brakeTrigger.RemoveDelegate(brakeTrigger);
        service.parkingBrakeTrigger.RemoveDelegate(parkingBrakeTrigger);
    }
};

}  // namespace dds
}  // namespace radar_binding
}  // namespace sample
}  // namespace com
}  // namespace ara

#endif  // ARA_COM_SAMPLE_ADAPTER_RADAR_H_
