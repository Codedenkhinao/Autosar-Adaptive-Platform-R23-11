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

#include "user_data_observer.h"

#include "ara/com/internal/dds_idl/common.h"
#include "ara/core/string.h"

#include <dds/DCPS/BuiltInTopicUtils.h>

namespace ara
{
namespace com
{
namespace internal
{
namespace dds
{

void UserDataObserver::ReadAvailableData(::DDS::DataReader_ptr reader) noexcept
{
    if (!callback_) {
        common::logger().LogWarn() << "UserDataObserver::ReadAvailableData(): no data callback";
        return;
    }

    ::DDS::ParticipantBuiltinTopicDataDataReader_var builtinTopicDataReader
        = ::DDS::ParticipantBuiltinTopicDataDataReader::_narrow(reader);
    if (::CORBA::is_nil(builtinTopicDataReader.in())) {
        return;
    }

    ::DDS::ParticipantBuiltinTopicDataSeq participantData;
    ::DDS::SampleInfoSeq samples;

    auto returnCode = builtinTopicDataReader->take(participantData,
        samples,
        DDS::LENGTH_UNLIMITED,
        DDS::ANY_SAMPLE_STATE,
        DDS::ANY_VIEW_STATE,
        DDS::ANY_INSTANCE_STATE);
    if (::DDS::RETCODE_OK != returnCode) {
        common::logger().LogError() << "UserDataObserver::ReadAvailableData(): take failed";
        return;
    }

    for (unsigned i = 0; i < samples.length(); ++i) {
        const auto& sample = samples[i];
        if (sample.valid_data) {

            const auto& userData = participantData[i].user_data.value;
            auto buffer = reinterpret_cast<char const*>(userData.get_buffer());
            ara::core::String s(buffer, buffer + userData.length());
            common::logger().LogInfo() << "UserDataObserver::ReadAvailableData(): added USER_DATA =" << s
                                       << "for instance" << sample.instance_handle;
            availableUserDataQos_[sample.instance_handle] = s;
        } else if (sample.instance_state & ::DDS::NOT_ALIVE_INSTANCE_STATE) {
            common::logger().LogInfo() << "UserDataObserver::ReadAvailableData(): removed USER_DATA for instance"
                                       << sample.instance_handle;
            availableUserDataQos_.erase(sample.instance_handle);
        }
    }
    ara::core::Vector<ara::core::StringView> userDataQos;

    std::transform(availableUserDataQos_.begin(),
        availableUserDataQos_.end(),
        std::back_inserter(userDataQos),
        [](const auto& it) { return ara::core::StringView(it.second); });

    common::logger().LogDebug() << "UserDataObserver::ReadAvailableData(): Current availableUserDataQos_";
    for (const auto& qos : availableUserDataQos_) {
        common::logger().LogDebug() << "[" << qos.first << "] =" << qos.second;
    }

    callback_(userDataQos);

    builtinTopicDataReader->return_loan(participantData, samples);
}

void UserDataObserver::on_requested_deadline_missed(::DDS::DataReader_ptr reader,
    const ::DDS::RequestedDeadlineMissedStatus& status)
{
    static_cast<void>(reader);
    static_cast<void>(status);
}

void UserDataObserver::on_requested_incompatible_qos(::DDS::DataReader_ptr reader,
    const ::DDS::RequestedIncompatibleQosStatus& status)
{
    static_cast<void>(reader);
    static_cast<void>(status);
}

void UserDataObserver::on_sample_rejected(::DDS::DataReader_ptr reader, const ::DDS::SampleRejectedStatus& status)
{
    static_cast<void>(reader);
    static_cast<void>(status);
}

void UserDataObserver::on_liveliness_changed(::DDS::DataReader_ptr reader, const ::DDS::LivelinessChangedStatus& status)
{
    static_cast<void>(reader);
    static_cast<void>(status);
}

void UserDataObserver::on_subscription_matched(::DDS::DataReader_ptr reader,
    const ::DDS::SubscriptionMatchedStatus& status)
{
    static_cast<void>(reader);
    static_cast<void>(status);
}

void UserDataObserver::on_sample_lost(::DDS::DataReader_ptr reader, const ::DDS::SampleLostStatus& status)
{
    static_cast<void>(reader);
    static_cast<void>(status);
}

void UserDataObserver::on_data_available(::DDS::DataReader_ptr reader)
{
    ReadAvailableData(reader);
}

}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara
