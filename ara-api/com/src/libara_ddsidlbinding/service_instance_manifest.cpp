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

#include "rapidjson/istreamwrapper.h"
#include "ara/com/internal/dds_idl/service_instance_manifest.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace dds
{
namespace runtime
{

uint32_t ServiceInstanceManifest::parseJsonFile(ara::core::StringView path)
{
    std::string fileJson(path.data(), path.size());
    std::ifstream ifs;
    ifs.open(fileJson.c_str(), std::ifstream::in);
    rapidjson::IStreamWrapper isw(ifs);
    rapidjson::Document document;
    document.ParseStream(isw);
    ifs.close();

    if (document.HasParseError()) {
        common::logger().LogError() << "ServiceInstanceManifest::parseJsonFile(): Manifest file parsing error: "
                                    << path;
        return 0;
    }

    if (!document.HasMember("ap_service_instances")) {
        common::logger().LogError() << "ServiceInstanceManifest::parseJsonFile(): No member [ap_service_instances]";
        return 0;
    }

    if (!document["ap_service_instances"].HasMember("provided_ap_service_instances")) {
        common::logger().LogError()
            << "ServiceInstanceManifest::parseJsonFile(): No member [provided_ap_service_instances]";
        return 0;
    }
    const rapidjson::Value& provided_instances = document["ap_service_instances"]["provided_ap_service_instances"];

    if (!provided_instances.IsArray()) {
        common::logger().LogError()
            << "ServiceInstanceManifest::parseJsonFile(): [provided_ap_service_instances] is not array";
        return 0;
    }

    domainProvidedServiceProperties_.clear();
    auto result = LoadInstanceProperties(domainProvidedServiceProperties_, provided_instances);

    if (!document["ap_service_instances"].HasMember("required_ap_service_instances")) {
        common::logger().LogError()
            << "ServiceInstanceManifest::parseJsonFile(): No member [required_ap_service_instances]";
        return 0;
    }
    const rapidjson::Value& required_instances = document["ap_service_instances"]["required_ap_service_instances"];

    if (!required_instances.IsArray()) {
        common::logger().LogError()
            << "ServiceInstanceManifest::parseJsonFile(): [required_ap_service_instances] is not array";
        return 0;
    }

    domainReqiredServiceProperties_.clear();
    return result + LoadInstanceProperties(domainReqiredServiceProperties_, required_instances);
}

uint32_t ServiceInstanceManifest::LoadInstanceProperties(ara::core::Vector<DdsServiceInstanceProperties>& props,
    const rapidjson::Value& doc)
{
    for (auto& m : doc.GetArray()) {
        if (!m.GetObject().HasMember("type")) {
            common::logger().LogError() << "ServiceInstanceManifest::parseJsonFile(): has no member [type] ";
            return 0;
        }
        if ((m["type"] == "dds") && checkConsistency(m)) {
            DdsServiceInstanceProperties prop(
                InstanceIdentifier(m["instance_id"].GetString()), m["service_id"].GetInt());
            prop.domainId_ = m["domain_id"].GetInt();
            prop.qosProfile_ = m["qos_profile"].GetString();
            props.push_back(prop);
        }
    }
    return props.size();
}

ara::core::Result<const DdsServiceInstanceProperties*> ServiceInstanceManifest::getInstanceProperties(
    ara::core::Vector<DdsServiceInstanceProperties>& props,
    const ara::com::InstanceIdentifier& id)
{
    auto result = std::find_if(
        props.begin(), props.end(), [id](DdsServiceInstanceProperties& pr) -> bool { return pr.instanceId_ == id; });
    if (result != props.end()) {
        return ara::core::Result<const DdsServiceInstanceProperties*>::FromValue(&(*result));
    }
    return ara::core::Result<const DdsServiceInstanceProperties*>::FromError(
        ara::com::ComErrorDomainErrc::kServiceNotAvailable);
}

ara::core::Vector<DdsServiceInstanceProperties> ServiceInstanceManifest::getRequiredServiceProperties(
    const ServiceId id)
{
    ara::core::Vector<DdsServiceInstanceProperties> result;
    for (const auto& itm : domainReqiredServiceProperties_) {
        if (itm.serviceId_ == id) {
            result.push_back(itm);
        }
    }
    return result;
}

bool ServiceInstanceManifest::checkConsistency(const rapidjson::Value& doc) const
{
    if (!doc.HasMember("instance_id") || !doc["instance_id"].IsString()) {
        common::logger().LogError() << "ServiceInstanceManifest::parseJsonFile(): [instance_id] member is not found.";
        return false;
    }

    if (!doc.HasMember("service_id") || !doc["service_id"].IsInt()) {
        common::logger().LogError() << "ServiceInstanceManifest::parseJsonFile(): [service_id] member is not found.";
        return false;
    }

    if (!doc.HasMember("domain_id") || !doc["domain_id"].IsInt()) {
        common::logger().LogError() << "ServiceInstanceManifest::parseJsonFile(): [domain_id] member is not found.";
        return false;
    }

    if (!doc.HasMember("qos_profile") || !doc["qos_profile"].IsString()) {
        common::logger().LogError() << "ServiceInstanceManifest::parseJsonFile(): [qos_profile] member is not found.";
        return false;
    }

    return true;
}

}  // namespace runtime
}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara
