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

#ifndef PLUGINS_DUMMYMIDDLEWARE_MIDDLEWARE_MIDDLEWARE_STUB_H_
#define PLUGINS_DUMMYMIDDLEWARE_MIDDLEWARE_MIDDLEWARE_STUB_H_

#include <memory>

#include "ara/core/map.h"

#include "middleware/proxy_stub.h"
#include "middleware/skeleton_stub.h"

namespace ara
{
namespace diag
{
namespace plugins
{
namespace dummy_middleware
{
namespace middleware
{

/**
 * \brief Dummy-Implementation of a Middleware to show how applications and the DCM would interact with an actual
 * middleware.
 */
class MiddlewareStub
{
public:
    /**
     * \brief A pointer to MiddlewareStub.
     */
    typedef MiddlewareStub* Ptr;

    /**
     * \brief InstanceId type.
     */
    typedef uint16_t InstanceId;

    MiddlewareStub();
    virtual ~MiddlewareStub() = default;

    /**
     * \brief Offer a service.
     *
     * \param service The service skeleton.
     * \param id The instance ID.
     */
    InstanceId OfferService(SkeletonStub::Ptr service, InstanceId id);

    /**
     * \brief Find a service.
     */
    template <class ProxyClass>
    typename ProxyClass::Ptr FindService(InstanceId id) const
    {
        auto it{registry_.find(id)};
        if (registry_.end() == it) {
            throw std::out_of_range("ID " + std::to_string(id) + " not found during MiddlewareStub::FindService");
        }
        typename ProxyClass::Ptr proxy_ptr{std::dynamic_pointer_cast<ProxyClass>(it->second)};
        if (proxy_ptr) {
            return proxy_ptr;
        } else {
            throw std::runtime_error("ID " + std::to_string(id) + " does not refer to Proxy of requested type.");
        }
    }

    /**
     * \brief Stop the service offer.
     *
     * \param id The instance id to stop the service offer.
     */
    void StopOfferService(InstanceId id);

    /**
     * \brief GetRuntime.
     */
    static MiddlewareStub* GetRuntime();

private:
    static std::unique_ptr<MiddlewareStub> instance_;

    ara::core::Map<InstanceId, SkeletonStub::Ptr> registry_;
};

} /* namespace middleware */
} /* namespace dummy_middleware */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */

#endif /* PLUGINS_DUMMYMIDDLEWARE_MIDDLEWARE_MIDDLEWARE_STUB_H_ */
