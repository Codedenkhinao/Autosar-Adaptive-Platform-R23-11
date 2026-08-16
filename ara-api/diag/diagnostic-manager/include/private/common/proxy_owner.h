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

#ifndef LIB_LIBDMCOMMON_INCLUDE_PROXY_OWNER_H_
#define LIB_LIBDMCOMMON_INCLUDE_PROXY_OWNER_H_

#include <memory>

#include "ara/core/vector.h"
#include "ara/log/logger.h"

namespace ara
{
namespace diag
{

static inline ara::log::Logger& logger()
{
    static ara::log::Logger& loggerInstance
        = ara::log::CreateLogger("PO", "Proxy Owner context", ara::log::LogLevel::kVerbose);
    return loggerInstance;
}

/// @brief Common base class for typed ProxyOwners.
///
/// This class is a helper for storing different ProxyOwners within a Vector or a Map.
/// This base class is needed by the dcm_caluclator_plugin_typed plugin
class ProxyOwnerBase
{
public:
    virtual ~ProxyOwnerBase() = default;
};

/// @brief Base class for all Handlers that require the use of a single proxy object.
///
/// This class requests a single proxy object of the given type with the given instance ID from the middleware.
template <class Proxy>
class ProxyOwner : public ProxyOwnerBase
{
public:
    /// @brief Constructor that directly requests a proxy.
    ///
    /// The service is provided as template parameter and is requested with the given Instance ID.
    /// Do not currently use InstanceId::Any. InstanceId::Any is not currently supported
    /// by vSomeIPd.
    ///
    /// @param instanceId The Middleware Instance ID (currently: SomeIP Service Instance ID) of
    /// the proxy to request.
    explicit ProxyOwner(const uint16_t instanceId)
    {
        auto result = Proxy::StartFindService(
            [this](ara::com::ServiceHandleContainer<typename Proxy::HandleType> handles,
                ara::com::FindServiceHandle id) { this->StartFindServiceHandler(handles, id); },
            (ara::com::InstanceIdentifier(("SOME/IP:" + std::to_string(static_cast<uint32_t>(instanceId))).c_str())));
        handle_ = result.ValueOrThrow();
    }

    virtual ~ProxyOwner()
    {
        Proxy::StopFindService(handle_);
    }

    /// @brief Returns a pointer to the stored proxy object.
    ///
    /// @returns
    std::shared_ptr<Proxy> GetProxy() const
    {
        return proxy_;
    }

    /// @brief Simple callback definition providing the new proxy status as argument
    using AvailabilityChangedCallback = std::function<void(bool proxyAvailable)>;

    /// @brief Registers a callback
    ///
    /// Callback @a callback is invoked whenever the availanility of this proxy changes
    ///
    /// @param callback The callback function to be invoked when the availability changes
    virtual void OnServiceAvailabilityChanged(AvailabilityChangedCallback callback)
    {
        callbacks_.push_back(callback);
    }

protected:
    /// @brief The stored ARA::COM proxy object.
    std::shared_ptr<Proxy> proxy_;
    /// @brief Stores the registered callback functions
    ara::core::Vector<AvailabilityChangedCallback> callbacks_;

private:
    /// @brief handle to call StopFindService therewith in the destructor.
    ara::com::FindServiceHandle handle_;

    /// @brief Handler for StartFindService to call when service availability changes
    ///
    /// @param handles the current available handles for the service
    void StartFindServiceHandler(ara::com::ServiceHandleContainer<typename Proxy::HandleType> handles,
        ara::com::FindServiceHandle /*id*/)
    {
        if (handles.size() == 1) {
            // one proxy handler is found, register it in proxy_
            logger().LogInfo() << typeid(ProxyOwner<Proxy>).name() << ": StartFindService found a Proxy";
            this->proxy_ = std::make_shared<Proxy>(handles[0]);
            Notify(true);
        } else if ((handles.size() == 0) && this->proxy_) {
            // previously registered handle is now no longer present, reset proxy_
            logger().LogInfo() << typeid(ProxyOwner<Proxy>).name()
                               << ": StartFindService reports Proxy is no longer available";

            this->proxy_.reset();
            Notify(false);
        } else if (handles.size() > 1) {
            // behavior is not defined in case of multiple service handlers
            logger().LogError() << typeid(ProxyOwner<Proxy>).name() << ": StartFindService found too many Proxies Type "
                                << typeid(Proxy).name() << ".";
        } else {
            // means handles.size() is 0 and proxy is not assigned, though this should not happen it's no problem
            Notify(false);
        }
    }

    /// @brief Notifies registerd callbacks about new proxy status
    ///
    /// @param proxyAvailable The new status (true=available, false=unavailable)
    void Notify(bool proxyAvailable)
    {
        for (auto& callback : callbacks_) {
            callback(proxyAvailable);
        }
    }
};

}  // namespace diag
}  // namespace ara

#endif  // LIB_LIBDMCOMMON_INCLUDE_PROXY_OWNER_H_
