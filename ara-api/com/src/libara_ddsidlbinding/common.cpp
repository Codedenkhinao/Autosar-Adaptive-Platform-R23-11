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

#include "ara/com/internal/dds_idl/common.h"
#include "ara/com/instance_identifier.h"

#include "ara/core/string.h"

#include <regex>

namespace
{
ara::core::String kInstanceIdentifierHeader = "DDS:";
// This magical number represents not specific, any id to use.
constexpr uint16_t kDDSAnyInstance = 0xffff;
}  // namespace

namespace ara
{
namespace com
{
namespace internal
{
namespace dds
{
namespace common
{

ara::core::String makeServiceString(const ServiceInfo info)
{
    auto optionalId = ToTransportIdentifier(info.instanceId);
    if (!optionalId) {
        return "";
    }

    return info.serviceId + '_' + std::to_string(static_cast<uint32_t>(*optionalId));
}

ara::core::String makeServiceString(const ExtendedServiceInfo info)
{
    auto optionalId = ToTransportIdentifier(info.instanceId);
    if (!optionalId) {
        return "";
    }

    return info.serviceId + '_' + std::to_string(static_cast<uint32_t>(*optionalId)) + '-'
        + std::to_string(static_cast<uint32_t>(info.majorServiceVersion)) + '.'
        + std::to_string(static_cast<uint32_t>(info.minorServiceVersion));
}

ara::core::Vector<ExtendedServiceInfo> parseServiceString(ara::core::StringView services)
{
    static const std::regex e("[A-Za-z0-9]+_[0-9]{1,6}-[0-9]{1,6}.[0-9]{1,6}");

    std::smatch m;
    std::string s(services.begin(), services.end());
    ara::core::Vector<ExtendedServiceInfo> result;
    while (std::regex_search(s, m, e)) {
        for (auto x : m) {
            std::string record(x.str());

            auto undescorePos = record.find("_");
            auto dashPos = record.find("-");
            auto dotPos = record.find(".");
            types::ServiceId serviceId = std::string(record, 0, undescorePos);
            types::InstanceId instanceId
                = FromTransportIdentifier(std::stoul(std::string(record, undescorePos + 1, dashPos)));
            types::ServiceVersionMajor major = std::stoul(std::string(record, dashPos + 1, dotPos));
            types::ServiceVersionMinor minor = std::stoul(std::string(record, dotPos + 1));

            result.push_back({serviceId, instanceId, major, minor});
        }
        s = m.suffix().str();
    }

    return result;
}

ara::core::Optional<uint16_t> ToTransportIdentifier(const InstanceIdentifier& input)
{
    if (input.IsAny()) {
        return kDDSAnyInstance;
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
    uint16_t id = 0;
    try {
        id = static_cast<uint16_t>(std::stoi(valueStr.c_str()));
    } catch (const std::exception& e) {
        // this means that valueStr is not a number, return empty optional
        return {};
    }

    return id;
}

InstanceIdentifier FromTransportIdentifier(const uint16_t& input)
{
    if (input == kDDSAnyInstance) {
        return InstanceIdentifier(ara::core::String(kInstanceIdentifierHeader) + InstanceIdentifier::ANY());
    }

    int id = static_cast<int>(input);
    return InstanceIdentifier(ara::core::String(kInstanceIdentifierHeader) + std::to_string(id));
}

}  // namespace common
}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara
