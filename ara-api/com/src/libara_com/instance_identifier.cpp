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

/* OBJECT HISTORY */
/* Author and version information from Version Management Tool */
/**
 * @file binding_registry.cpp
 *
 */

#include "ara/com/instance_identifier.h"

#include "ara/core/instance_specifier.h"
#include "ara/core/map.h"
#include "ara/core/vector.h"
#include "apd/manifestreader/manifest_reader.h"
#include "apd/manifestreader/manifest_node.h"

#include <algorithm>  // for std::copy
#include <mutex>  // for std::call_once

namespace
{
constexpr auto executionManifestPath = "./etc/CM_MANIFEST.json";
constexpr auto serviceInstanceManifestPath = "./etc/SI_MANIFEST.json";

struct InstanceSpecifier2ServiceInstance
{
    ara::core::String instanceSpecifier_;
    ara::core::String serviceInstance_;
};

struct ServiceInstance2InstanceIdentifier
{
    ara::core::String serviceInstance_;
    ara::core::String instanceIdentifier_;
};

struct
{
    ara::core::Map<ara::core::InstanceSpecifier, ara::com::InstanceIdentifierContainer> data_;
    std::once_flag flag_;
} g_translations;

void InitializeTranslations()
{
    auto execManifestRes = apd::manifestreader::OpenManifest(executionManifestPath);
    if (!execManifestRes) {
        return;
    }

    auto is2siRes = execManifestRes.Value()->GetArray<InstanceSpecifier2ServiceInstance>(
        "service_instance_to_port_prototype_mapping");
    if (!is2siRes) {
        return;
    }
    auto is2si = std::move(is2siRes).Value();

    auto siManifestRes = apd::manifestreader::OpenManifest(serviceInstanceManifestPath);
    if (!siManifestRes) {
        return;
    }
    auto siManifest = std::move(siManifestRes).Value();
    ara::core::Vector<ServiceInstance2InstanceIdentifier> si2ii;

    auto requiredSIArrayRes = siManifest->GetArray<ServiceInstance2InstanceIdentifier>(
        "ap_service_instances.required_ap_service_instances");
    if (requiredSIArrayRes) {
        std::copy(requiredSIArrayRes.Value().begin(), requiredSIArrayRes.Value().end(), std::back_inserter(si2ii));
    }

    auto providedSIArrayRes = siManifest->GetArray<ServiceInstance2InstanceIdentifier>(
        "ap_service_instances.provided_ap_service_instances");
    if (providedSIArrayRes) {
        std::copy(providedSIArrayRes.Value().begin(), providedSIArrayRes.Value().end(), std::back_inserter(si2ii));
    }

    for (const auto& data : is2si) {
        auto isRes = ara::core::InstanceSpecifier::Create(data.instanceSpecifier_);
        if (!isRes) {
            continue;
        }

        auto dataIterator = g_translations.data_.insert({isRes.Value(), ara::com::InstanceIdentifierContainer()}).first;

        for (auto iter = si2ii.rbegin(); iter != si2ii.rend(); iter++) {
            if (iter->serviceInstance_ == data.serviceInstance_) {
                dataIterator->second.push_back(ara::com::InstanceIdentifier(iter->instanceIdentifier_));

                // use std::next and base() to convert reverse_iterator into iterator pointing on the same object,
                // because erase do not allow reverse iterators
                si2ii.erase(std::next(iter).base());
            }
        }
    }
}

}  // namespace

MR_HEADER(InstanceSpecifier2ServiceInstance)
    MR_FIELD("instance_specifier", instanceSpecifier_)
    MR_FIELD("service_instance", serviceInstance_)
MR_FOOTER

MR_HEADER(ServiceInstance2InstanceIdentifier)
    MR_FIELD("name", serviceInstance_)
    MR_FIELD("instance_id", instanceIdentifier_)
MR_FOOTER

namespace ara
{
namespace com
{
namespace runtime
{

/// @uptrace{SWS_CM_00118, a30a22c423a8ad4fcd3f89931854b17aa4a03407}
InstanceIdentifierContainer ResolveInstanceIDs(ara::core::InstanceSpecifier modelName)
{
    std::call_once(g_translations.flag_, []() { InitializeTranslations(); });

    auto iter = g_translations.data_.find(modelName);
    if (iter != g_translations.data_.end()) {
        return iter->second;
    }

    return InstanceIdentifierContainer();
}

}  // namespace runtime
}  // namespace com
}  // namespace ara
