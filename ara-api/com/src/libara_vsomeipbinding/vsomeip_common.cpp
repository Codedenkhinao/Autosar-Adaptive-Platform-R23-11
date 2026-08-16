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

/// \file

#include "ara/com/internal/vsomeip/vsomeip_common.h"
#include "ara/com/internal/vsomeip/vsomeip_connection.h"
#include "ara/com/internal/vsomeip/vsomeip_marshalling.h"

#include "ara/com/internal/runtime.h"
#include "ara/com/instance_identifier.h"

namespace
{
ara::core::String kInstanceIdentifierHeader = "SOME/IP:";
::vsomeip::instance_t kSomeIpAnyInstance = 0xffff;
}  // namespace

namespace ara
{
namespace com
{
namespace internal
{
namespace vsomeip
{
namespace common
{

constexpr UTF_8::bom_type UTF_8::bom_;

void registerMethodHandler(types::ServiceId service_id,
    types::InstanceId instance_id,
    types::MethodId method_id,
    std::function<void(const std::shared_ptr<::vsomeip::message>&)> callback)
{
    if (common::isMethodUndefined(method_id)) {
        common::logger().LogInfo() << "Skip registering undefined method";
        return;
    }
    runtime::VSomeIPConnection::getInstance().getApplication().register_message_handler(
        service_id, instance_id, method_id, callback);
}

void unregisterMethodHandler(types::ServiceId service_id, types::InstanceId instance_id, types::MethodId method_id)
{
    if (common::isMethodUndefined(method_id)) {
        common::logger().LogInfo() << "Skip unregistering undefined method";
        return;
    }
    runtime::VSomeIPConnection::getInstance().getApplication().unregister_message_handler(
        service_id, instance_id, method_id);
}

bool isEventUndefined(types::EventId event_id) noexcept
{
    return (event_id == ara::com::internal::vsomeip::types::UndefinedEventId);
}

bool isMethodUndefined(types::MethodId method_id) noexcept
{
    return (method_id == ara::com::internal::vsomeip::types::UndefinedMethodId);
}

void abort(bool condition)
{
    if (!condition) {
        common::logger().LogFatal() << "Event or method id assertion has failed, aborting";
        std::abort();
    }
}

bool checkMessageMetaData(const ::vsomeip::message& message,
    types::ServiceId service_id,
    types::MethodId method_id,
    types::InterfaceVersion interface_version,
    types::MessageType allowed_msg_type1,
    types::MessageType allowed_msg_type2,
    bool check_protocol_version,
    bool check_return_code)
{
    bool result = true;

    auto length = message.get_length();
    if (length < types::MinMessageLength) {
        result = false;
        common::logger().LogWarn() << "Incorrect message length: '" << length
                                   << "', smaller than the minimum length: " << types::MinMessageLength;
    }

    auto serviceId = message.get_service();
    if (serviceId != service_id) {
        result = false;
        common::logger().LogWarn() << "Incorrect service id: '" << serviceId << "', should be " << service_id;
    }

    auto methodId = message.get_method();
    if (methodId != method_id) {
        result = false;
        common::logger().LogWarn() << "Incorrect method id: '" << methodId << "', should be " << method_id;
    }

    auto interfaceVersion = message.get_interface_version();
    if (interfaceVersion != interface_version) {
        result = false;
        common::logger().LogWarn() << "Incorrect interface version: '" << +uint8_t(interfaceVersion) << "', should be "
                                   << +uint8_t(interface_version);
    }

    auto messageType = message.get_message_type();
    if (allowed_msg_type2 == types::MessageType::MT_UNKNOWN && messageType != allowed_msg_type1) {
        result = false;
        common::logger().LogWarn() << "Incorrect message type: '" << +uint8_t(messageType) << "', should be "
                                   << +uint8_t(allowed_msg_type1);
    } else if (not(messageType == allowed_msg_type1 || messageType == allowed_msg_type2)) {
        result = false;
        common::logger().LogWarn() << "Incorrect message type: '" << +uint8_t(messageType) << "', should be "
                                   << +uint8_t(allowed_msg_type1) << " or " << +uint8_t(allowed_msg_type2);
    }

    if (check_return_code) {
        auto returnCode = message.get_return_code();
        if (returnCode != ::vsomeip::return_code_e::E_OK) {
            result = false;
            common::logger().LogWarn() << "Incorrect return code: '" << +uint8_t(returnCode) << "', should be "
                                       << +uint8_t(::vsomeip::return_code_e::E_OK);
        }
    }

    if (check_protocol_version) {
        auto protocolVersion = message.get_protocol_version();
        if (protocolVersion != types::ProtocolVersion) {
            result = false;
            common::logger().LogWarn() << "Incorrect protocol version: '" << protocolVersion << "',should be "
                                       << types::ProtocolVersion;
        }
    }

    return result;
}

bool ServiceInstance::operator==(const ServiceInstance& other) const
{
    return (service_id_ == other.service_id_) && (instance_id_ == other.instance_id_)
        && (service_version_major_ == other.service_version_major_)
        && (service_version_minor_ == other.service_version_minor_);
}

bool ServiceInstance::operator<(const ServiceInstance& other) const
{
    bool same_service_id = service_id_ == other.service_id_;
    bool same_instance_id = instance_id_ == other.instance_id_;
    bool same_major_version = service_version_major_ == other.service_version_major_;

    if (same_service_id && same_instance_id && same_major_version) {
        return service_version_minor_ < other.service_version_minor_;
    }

    if (same_service_id && same_instance_id) {
        return service_version_major_ < other.service_version_major_;
    }

    if (same_service_id) {
        return instance_id_ < other.instance_id_;
    }

    return service_id_ < other.service_id_;
}

ara::core::Optional<::vsomeip::instance_t> ToTransportIdentifier(const InstanceIdentifier& input)
{
    if (input.IsAny()) {
        return kSomeIpAnyInstance;
    }

    ara::core::String inputStr(input.ToString());
    size_t prefixLength = kInstanceIdentifierHeader.size();

    if (inputStr.size() <= prefixLength) {
        return {};
    }

    auto typeStr = inputStr.substr(0, prefixLength);

    if (typeStr != kInstanceIdentifierHeader) {
        return {};
    }

    auto valueStr = inputStr.substr(prefixLength);
    ::vsomeip::instance_t id = 0;
    try {
        id = static_cast<::vsomeip::instance_t>(std::stoi(valueStr.c_str()));
    } catch (const std::exception& e) {
        // this means that valueStr is not a number, return empty optional
        return {};
    }

    return id;
}

InstanceIdentifier FromTransportIdentifier(const ::vsomeip::instance_t& input)
{
    if (input == kSomeIpAnyInstance) {
        return InstanceIdentifier(ara::core::String(kInstanceIdentifierHeader) + InstanceIdentifier::ANY());
    }

    int id = static_cast<int>(input);
    return InstanceIdentifier(ara::core::String(kInstanceIdentifierHeader) + std::to_string(id));
}

}  // namespace common
}  // namespace vsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
