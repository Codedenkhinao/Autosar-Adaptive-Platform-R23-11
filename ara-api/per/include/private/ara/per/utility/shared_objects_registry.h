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

#ifndef ARA_PER_UTILITY_SHARED_OBJECTS_REGISTRY_H_
#define ARA_PER_UTILITY_SHARED_OBJECTS_REGISTRY_H_

#include "ara/per/utility/logging.h"
#include "ara/per/shared_handle.h"
#include "ara/per/manifestaccess/manifest_helper.h"

#include "ara/core/map.h"
#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "ara/core/instance_specifier.h"

#include <mutex>

namespace ara
{
namespace per
{
namespace utility
{

template <typename StoredType, typename InterfaceType = StoredType>
class SharedObjectsRegistry
{
public:
    using result_t = ara::core::Result<ara::per::SharedHandle<InterfaceType>>;
    ara::core::Map<ara::core::InstanceSpecifier, ara::core::String> kvs_instances_;
    ara::core::Map<ara::core::InstanceSpecifier, ara::core::String> filestorage_instances_;

    result_t Get(ara::core::InstanceSpecifier const& specifier) noexcept
    {
        logger().LogDebug() << "Getting instance for" << specifier;
        std::lock_guard<std::recursive_mutex> lock(guard_);
        logger().LogDebug() << "Backup all instances for update scenario" << specifier;
        if (typeid(StoredType) == typeid(KeyValueStorageImpl)) {
            auto kvs_instance = kvs_instances_.find(specifier);
            if (kvs_instance == kvs_instances_.end()) {
                auto path = ManifestHelper::GetPortPath(specifier);
                if (!path) {
                    return result_t::FromError(path.Error());
                }
                kvs_instances_[specifier] = path.Value();
            }
        } else {
            auto filestorage_instance = filestorage_instances_.find(specifier);
            if (filestorage_instance == filestorage_instances_.end()) {
                auto path = ManifestHelper::GetPortPath(specifier);
                if (!path) {
                    return result_t::FromError(path.Error());
                }
                filestorage_instances_[specifier] = path.Value();
            }
        }

        auto instance = instances_.find(specifier);

        if (instance != instances_.end() && !instance->second.expired()) {
            logger().LogDebug() << "Found existing instance for" << specifier;
            return result_t::FromValue(instance->second.lock());
        }

        auto object = std::make_shared<StoredType>();
        logger().LogInfo() << "Created new instance for" << specifier;
        auto result = object->Initialize(specifier);

        if (result) {
            logger().LogDebug() << "Successfully initialized new instance for" << specifier;
            instances_[specifier] = object;
            return result_t::FromValue(object);
        }
        logger().LogError() << "Failed to initialize new instance for" << specifier;

        return result_t::FromError(result.Error());
    }

    void OnObjectDestroyed(ara::core::InstanceSpecifier const& specifier)
    {
        logger().LogInfo() << "Destroy instance for" << specifier;
        std::lock_guard<std::recursive_mutex> lock(guard_);
        auto instance = instances_.find(specifier);
        if (instance != instances_.end() && instance->second.expired()) {
            instances_.erase(instance);
        }
    }

    bool HasObject(ara::core::InstanceSpecifier const& specifier) const noexcept
    {
        std::lock_guard<std::recursive_mutex> lock(guard_);

        auto instance = instances_.find(specifier);
        return (instance != instances_.end() && !instance->second.expired());
    }

private:
    mutable std::recursive_mutex guard_;
    ara::core::Map<ara::core::InstanceSpecifier, std::weak_ptr<StoredType>> instances_;
};

}  // namespace utility
}  // namespace per
}  // namespace ara

#endif  // ARA_PER_UTILITY_SHARED_OBJECTS_REGISTRY_H_
