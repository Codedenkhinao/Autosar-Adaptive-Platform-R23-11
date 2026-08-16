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

#include "ara/com/internal/dds_idl/domain_participant.h"

#include <type_traits>

#include <dds/DCPS/Service_Participant.h>
#include <dds/DCPS/BuiltInTopicUtils.h>

#include "participant_factory.h"
#include "user_data_observer.h"

using ara::com::internal::dds::DomainParticipant;
using ara::com::internal::dds::types::DomainId;

namespace
{

DomainParticipant::ParticipantRegistry g_participants;

}  // namespace

namespace ara
{
namespace com
{
namespace internal
{
namespace dds
{

std::shared_ptr<DomainParticipant> DomainParticipant::get(types::DomainId domainId, ara::core::StringView qosProfile)
{
    return g_participants.Get(domainId,
        [domainId, qosProfile]() { return std::make_shared<DomainParticipant>(PrivateTag(), domainId, qosProfile); });
}

DomainParticipant::DomainParticipant(PrivateTag, types::DomainId domainId, ara::core::StringView qosProfile)
    : domainId_(domainId)
{
    factory_ = ParticipantFactory::get();
    participant_ = factory_->createParticipant(domainId_, qosProfile);
    if (::CORBA::is_nil(participant_.in())) {
        common::logger().LogError() << "DomainParticipant::DomainParticipant(): createParticipant failed for domain id "
                                    << domainId_;
    }
}

DomainParticipant::~DomainParticipant()
{
    publishers_.clear();
    subscribers_.clear();
    UnregisterTypes();

    // Destroy userdata observer (if one exists)
    SetUserDataChangedCallback(nullptr);

    participant_->delete_contained_entities();

    factory_->deleteParticipant(participant_.in());
    participant_ = DDS::DomainParticipant::_nil();
}

ara::core::String DomainParticipant::GetUserData() const
{
    ::DDS::DomainParticipantQos participantQos;
    auto returnCode = participant_->get_qos(participantQos);
    if (::DDS::RETCODE_OK != returnCode) {
        common::logger().LogError() << "DomainParticipant::GetUserData(): get_qos failed";
        return ara::core::String();
    }

    auto const& userData = participantQos.user_data.value;
    return userData.length() ? ara::core::String(userData.get_buffer(), userData.get_buffer() + userData.length())
                             : ara::core::String();
}

void DomainParticipant::SetUserData(ara::core::StringView newData)
{
    ::DDS::DomainParticipantQos participantQos;
    auto returnCode = participant_->get_qos(participantQos);
    if (::DDS::RETCODE_OK != returnCode) {
        common::logger().LogError() << "DomainParticipant::SetUserData(): get_qos failed";
        return;
    }

    auto& userData = participantQos.user_data.value;
    userData.length(static_cast<unsigned>(newData.size()));
    std::memcpy(userData.get_buffer(), &newData.front(), newData.size());

    returnCode = participant_->set_qos(participantQos);
    if (::DDS::RETCODE_OK != returnCode) {
        common::logger().LogError() << "DomainParticipant::SetUserData(): set_qos failed";
    }
}

void DomainParticipant::SetUserDataChangedCallback(UserDataChangedCallback callback)
{
    static_assert(std::is_same<UserDataChangedCallback, UserDataObserver::callback_t>::value,
        "DomainParticipant and UserDataObserver callback types should match each other!");

    auto builtinSubscriber = participant_->get_builtin_subscriber();
    if (::CORBA::is_nil(builtinSubscriber)) {
        common::logger().LogError() << "DomainParticipant::SetUserDataChangedCallback(): get_builtin_subscriber failed";
        return;
    }

    auto builtinReader = builtinSubscriber->lookup_datareader(OpenDDS::DCPS::BUILT_IN_PARTICIPANT_TOPIC);
    if (::CORBA::is_nil(builtinReader)) {
        common::logger().LogError() << "DomainParticipant::SetUserDataChangedCallback(): lookup_datareader failed";
        return;
    }

    auto userDataObserver = callback ? std::make_unique<UserDataObserver>(callback) : nullptr;

    if (userDataObserver) {
        userDataObserver->ReadAvailableData(builtinReader);
        userDataObserver_ = userDataObserver.release();
    } else {
        userDataObserver_ = ::DDS::DataReaderListener::_nil();
    }

    auto returnCode = builtinReader->set_listener(userDataObserver_, ::DDS::DATA_AVAILABLE_STATUS);

    if (::DDS::RETCODE_OK != returnCode) {
        common::logger().LogError() << "DomainParticipant::SetUserDataChangedCallback(): set_listener failed";
    }
}

bool DomainParticipant::IsUserDataChangedCallbackSet() const
{
    return !::CORBA::is_nil(userDataObserver_.in());
}

std::shared_ptr<Publisher> DomainParticipant::GetPublisher(const common::ServiceInfo info)
{
    return publishers_.Get(info, [this, info]() { return CreatePublisher(info); });
}

std::shared_ptr<Subscriber> DomainParticipant::GetSubscriber(const common::ServiceInfo info)
{
    return subscribers_.Get(info, [this, info]() { return CreateSubscriber(info); });
}

void DomainParticipant::UnregisterTypes()
{
    for (auto& typeInfo : registeredTypes_) {
        auto result = typeInfo.second->unregister_type(participant_.in(), typeInfo.first.c_str());
        if (::DDS::RETCODE_OK != result) {
            common::logger().LogError() << "DomainParticipant::UnregisterTypes(): failed to unregister type \""
                                        << typeInfo.first.c_str() << '\"';
        }
    }
    registeredTypes_.clear();
}

std::shared_ptr<Publisher> DomainParticipant::CreatePublisher(const common::ServiceInfo info)
{
    ::DDS::PublisherQos publisherQos;
    auto returnCode = participant_->get_default_publisher_qos(publisherQos);
    if (::DDS::RETCODE_OK != returnCode) {
        common::logger().LogError() << "DomainParticipant::CreatePublisher(): get_default_publisher_qos failed";
        return nullptr;
    }

    SetPartition(info, publisherQos.partition);
    auto publisher = participant_->create_publisher(publisherQos, nullptr, ::OpenDDS::DCPS::ALL_STATUS_MASK);
    if (::CORBA::is_nil(publisher)) {
        common::logger().LogError() << "DomainParticipant::CreatePublisher(): create_publisher failed";
        return nullptr;
    }

    return std::make_shared<Publisher>(publisher, [this](DDS::Publisher_ptr pub) {
        auto result = participant_->delete_publisher(pub);
        if (::DDS::RETCODE_OK != result) {
            common::logger().LogError() << "Publisher::~Publisher(): delete_publisher failed";
        }
    });
}

std::shared_ptr<Subscriber> DomainParticipant::CreateSubscriber(const common::ServiceInfo info)
{
    ::DDS::SubscriberQos subscriberQos;
    auto returnCode = participant_->get_default_subscriber_qos(subscriberQos);
    if (::DDS::RETCODE_OK != returnCode) {
        common::logger().LogError() << "DomainParticipant::CreateSubscriber(): get_default_subscriber_qos failed";
        return nullptr;
    }

    SetPartition(info, subscriberQos.partition);
    auto subscriber = participant_->create_subscriber(subscriberQos, nullptr, ::OpenDDS::DCPS::ALL_STATUS_MASK);
    if (::CORBA::is_nil(subscriber)) {
        common::logger().LogError() << "DomainParticipant::CreateSubscriber(): create_subscriber failed";
        return nullptr;
    }

    return std::make_shared<Subscriber>(subscriber, [this](DDS::Subscriber_ptr sub) {
        auto result = participant_->delete_subscriber(sub);
        if (::DDS::RETCODE_OK != result) {
            common::logger().LogError() << "Subscriber::~Subscriber(): delete_subscriber failed";
        }
    });
}

ara::core::String DomainParticipant::MakeServicePartitionName(const common::ServiceInfo info)
{
    return ara::core::String(common::PREFIX) + common::makeServiceString(info);
}

void DomainParticipant::SetPartition(const common::ServiceInfo info, DDS::PartitionQosPolicy& partition)
{
    auto newName = MakeServicePartitionName(info);
    auto& names = partition.name;
    names.length(1);
    names[0] = newName.c_str();
}

}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara
