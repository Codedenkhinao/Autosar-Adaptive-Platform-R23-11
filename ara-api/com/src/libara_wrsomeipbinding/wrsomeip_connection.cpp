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

#include <thread>
#include <future>

#include "ara/com/internal/wrsomeip/wrsomeip_connection.h"
#include "ara/com/internal/wrsomeip/wrapper/wrsomeip_logger_wrapper.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace wrsomeip
{
namespace runtime
{

std::mutex WrSomeIPConnection::clientAppMutex_;
WrSomeIPConnection WrSomeIPConnection::instance_;
serviceApplication* WrSomeIPConnection::pClientApp = nullptr;

WrSomeIPConnection::WrSomeIPConnection()
{ }

WrSomeIPConnection::~WrSomeIPConnection()
{
    if (pClientApp) {
        servAppStop(pClientApp);
        servAppDelete(pClientApp);
    }
    if (dispatchThread_.joinable()) {
        dispatchThread_.join();
    }
}

void WrSomeIPConnection::init()
{
    STATUS app_status;
    app_status = servAppCreate(pClientApp);
    if (E_NOT_OK == app_status) {
        throw std::invalid_argument("Cannot create wrsomeip application");
    }
    dispatchThread_ = std::thread(&WrSomeIPConnection::dispatch, this);
}

void WrSomeIPConnection::dispatch()
{
    servAppStart(pClientApp);
    return;
}

std::set<types::instance_t> WrSomeIPConnection::QueryAvailableInstances(types::ServiceId service_id,
    types::InstanceId instance_id)
{
    std::set<types::instance_t> result;
    common::ServiceInstance service_instance{service_id, instance_id};
    GuardedRequestServiceRefcountList::LockedPtr refcounts = *request_service_refcounts_;
    if (refcounts->count(service_instance) == 0) {
        refcounts.unlock();
        DoRequestService(service_instance);
    }
    if (instance_id && instance_id != SOMEIP_ANY_INSTANCE) {
        result.insert(instance_id);
    }

    return result;
}

void WrSomeIPConnection::DoRequestService(const common::ServiceInstance& service_instance)
{
    WrSomeIPConnection& connection = WrSomeIPConnection::getInstance();
    GuardedRequestServiceRefcountList::LockedPtr refcounts = connection.request_service_refcounts_.Get();
    RequestServiceRefcountList::iterator entry = refcounts->find(service_instance);
    if (entry != refcounts->end()) {
        ++entry->second;
    } else {
        wrapper::WrsomeipApplication app = connection.getApplication();
        refcounts->emplace(service_instance, 1);
        STATUS ret = app.request_service(connection.pClientApp,
            service_instance.GetService(),
            service_instance.GetInstance(),
            DEFAULT_MAJOR,
            DEFAULT_MINOR);
        if (ret != OK) {
            logger::log().LogDebug() << "[BINDING][" << __FUNCTION__
                                     << "] Cannot request service: " << service_instance.GetService()
                                     << " with instance: " << service_instance.GetInstance();
        }
    }
}

void WrSomeIPConnection::DoReleaseService(const common::ServiceInstance& service_instance)
{
    WrSomeIPConnection& connection = WrSomeIPConnection::getInstance();
    GuardedRequestServiceRefcountList::LockedPtr refcounts = connection.request_service_refcounts_.Get();
    RequestServiceRefcountList::iterator entry = refcounts->find(service_instance);
    if (entry != refcounts->end()) {
        if (entry->second <= 1) {
            wrapper::WrsomeipApplication app = connection.getApplication();
            refcounts->erase(entry);
            STATUS ret = app.release_service(connection.pClientApp,
                service_instance.GetService(),
                service_instance.GetInstance(),
                DEFAULT_MAJOR,
                DEFAULT_MINOR);
            if (ret != OK) {
                logger::log().LogDebug() << "[BINDING][" << __FUNCTION__
                                         << "] Cannot release service: " << service_instance.GetService()
                                         << " with instance: " << service_instance.GetInstance();
            }
        } else {
            --entry->second;
        }
    }
}

}  // namespace runtime
}  // namespace wrsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
