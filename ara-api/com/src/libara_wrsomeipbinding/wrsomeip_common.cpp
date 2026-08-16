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

#include "ara/com/internal/wrsomeip/wrsomeip_common.h"
#include "ara/com/internal/wrsomeip/wrsomeip_connection.h"
#include "ara/com/internal/wrsomeip/wrsomeip_service_mapping_impl.h"
#include "ara/com/internal/wrsomeip/wrapper/wrsomeip_application_wrapper.h"
#include "ara/com/internal/wrsomeip/wrsomeip_marshalling.h"
#include "ara/com/internal/runtime.h"
#include "ara/com/instance_identifier.h"

namespace
{
ara::core::String kInstanceIdentifierHeader = "SOME/IP:";
ara::com::internal::wrsomeip::types::InstanceId kSomeIpAnyInstance = 0xffff;
}  // namespace

namespace ara
{
namespace com
{
namespace internal
{
namespace wrsomeip
{
namespace common
{

constexpr UTF_8::bom_type UTF_8::bom_;

void registerMethodHandler(types::ServiceApplication* pSrvApp,
    types::ServiceId service,
    types::InstanceId instance,
    types::MethodId method,
    onMsg callback)
{
    if (!pSrvApp) {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << "] no valid service provided";
        return;
    }
    wrapper::WrsomeipApplication app = runtime::WrSomeIPConnection::getInstance().getApplication();
    app.register_message_handler(pSrvApp, service, instance, method, callback);
}

void unregisterMethodHandler(types::ServiceApplication* pSrvApp,
    types::ServiceId service,
    types::InstanceId instance,
    types::MethodId method)
{
    if (!pSrvApp) {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << "] no valid service provided";
        return;
    }
    wrapper::WrsomeipApplication app = runtime::WrSomeIPConnection::getInstance().getApplication();
    app.unregister_message_handler(pSrvApp, service, instance, method);
}

void abort(bool condition)
{
    if (!condition) {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << "] event/method assertion failed, aborting";
        std::abort();
    }
}

bool ServiceInstance::operator==(const ServiceInstance& other) const
{
    return (service_id_ == other.service_id_) && (instance_id_ == other.instance_id_);
}

bool ServiceInstance::operator<(const ServiceInstance& other) const
{
    return (service_id_ == other.service_id_) ? (instance_id_ < other.instance_id_) : (service_id_ < other.service_id_);
}

InstanceIdentifier FromTransportIdentifier(const types::InstanceId& input)
{
    if (input == kSomeIpAnyInstance) {
        return InstanceIdentifier(ara::core::String(kInstanceIdentifierHeader) + InstanceIdentifier::ANY());
    }

    int id = static_cast<int>(input);
    return InstanceIdentifier(ara::core::String(kInstanceIdentifierHeader) + std::to_string(id));
}

ara::core::Optional<types::InstanceId> ToTransportIdentifier(const ara::com::InstanceIdentifier& input)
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
    types::InstanceId id = 0;
    try {
        id = static_cast<types::InstanceId>(std::stoi(valueStr.c_str()));
    } catch (const std::exception& e) {
        // this means that valueStr is not a number, return empty optional
        return {};
    }

    return id;
}

}  // namespace common
}  // namespace wrsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
