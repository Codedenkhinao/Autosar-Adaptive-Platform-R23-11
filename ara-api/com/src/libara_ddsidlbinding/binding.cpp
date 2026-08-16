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

#include <unistd.h>
#include "ara/com/internal/binding_registry.h"
#include "ara/com/internal/dds_idl/binding.h"
#include "ara/com/internal/dds_idl/proxy_factory_impl.h"
#include "ara/com/internal/dds_idl/service_registry.h"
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

void Register()
{
    static runtime::ServiceInstanceManifest manifest;

    if (!manifest.parseJsonFile("./etc/SI_MANIFEST.json")) {
        common::logger().LogError() << "runtime::Register(): Failed service instance manifest:";
    }

    static runtime::DdsProxyFactoryImpl proxyFactory(manifest);
    internal::runtime::ProxyFactoryBuilderList& proxyFactoryBuilderList
        = internal::runtime::ProxyFactoryBuilderList::GetInstance();
    proxyFactoryBuilderList.push_back(proxyFactory);

    static runtime::DdsServiceRegistryImpl serviceRegistry(manifest);
    internal::runtime::ServiceRegistryList& serviceRegistryList = internal::runtime::ServiceRegistryList::GetInstance();
    serviceRegistryList.push_back(serviceRegistry);
}

}  // namespace runtime
}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara
