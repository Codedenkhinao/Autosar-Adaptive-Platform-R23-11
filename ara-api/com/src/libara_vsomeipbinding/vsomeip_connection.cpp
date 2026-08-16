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

/**
 * \file
 */

#include <thread>
#include <future>

#include "ara/com/internal/vsomeip/vsomeip_connection.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace vsomeip
{
namespace runtime
{

VSomeIPConnection VSomeIPConnection::instance_;

VSomeIPConnection::VSomeIPConnection()
    : runtime_(::vsomeip::runtime::get())
{ }

VSomeIPConnection::~VSomeIPConnection()
{
    if (application_) {
        application_->stop();
    }

    if (dispatchThread_.joinable()) {
        dispatchThread_.join();
    }
}

void VSomeIPConnection::init(const ara::core::String& name)
{
    application_ = runtime_->create_application(name.c_str());
    application_->init();

    std::promise<void> sync;
    application_->register_state_handler([&sync](::vsomeip::state_type_e) { sync.set_value(); });

    dispatchThread_ = std::thread(&VSomeIPConnection::dispatch, this);

    sync.get_future().wait();
    application_->unregister_state_handler();
}

void VSomeIPConnection::dispatch()
{
    application_->start();
}

std::set<::vsomeip::instance_t> VSomeIPConnection::QueryAvailableInstances(::vsomeip::service_t service_id,
    ::vsomeip::instance_t instance_id,
    ::vsomeip::major_version_t required_major_version,
    ::vsomeip::minor_version_t required_minor_version,
    bool is_minimum_minor_policy_enabled,
    uint32_t num_of_blacklisted_versions,
    const types::BlacklistedVersion* blacklisted_versions)
{
    std::set<::vsomeip::instance_t> result;

    // Check if we need to issue a request_service call to vsomeipd.
    // This request will be "static" if there is no existing request as we will never ever remove this request again.
    // If, however, some proxy or a pending StartFindService is already actively managing the refcount, we'll be ok.
    common::ServiceInstance service_instance{service_id, instance_id, required_major_version, required_minor_version};
    GuardedRequestServiceRefcountList::LockedPtr refcounts = *request_service_refcounts_;
    if (refcounts->count(service_instance) == 0) {
        refcounts.unlock();
        DoRequestService(service_instance);
    }

    ::vsomeip::application::available_t services;
    ::vsomeip::minor_version_t minor_to_query
        = is_minimum_minor_policy_enabled ? ::vsomeip::ANY_MINOR : required_minor_version;
    if (application_->are_available(services, service_id, instance_id, required_major_version, minor_to_query)) {
        using instance_list
            = std::map<::vsomeip::instance_t, std::map<::vsomeip::major_version_t, ::vsomeip::minor_version_t>>;
        ::vsomeip::application::available_t::iterator service = services.find(service_id);
        if (service != services.end()) {
            for (instance_list::value_type& instance : service->second) {
                if (ValidateServiceVersion(instance.second.begin()->first,  // available major version
                        instance.second.begin()->second,  // available minor version
                        required_major_version,
                        required_minor_version,
                        is_minimum_minor_policy_enabled,
                        num_of_blacklisted_versions,
                        blacklisted_versions)) {
                    result.insert(instance.first);
                }
            }
        }
    }

    return result;
}

void VSomeIPConnection::DoRequestService(const common::ServiceInstance& service_instance)
{
    VSomeIPConnection& connection = VSomeIPConnection::getInstance();
    GuardedRequestServiceRefcountList::LockedPtr refcounts = connection.request_service_refcounts_.Get();
    RequestServiceRefcountList::iterator entry = refcounts->find(service_instance);
    if (entry != refcounts->end()) {
        ++entry->second;
    } else {
        refcounts->emplace(service_instance, 1);
        connection.getApplication().request_service(service_instance.GetService(),
            service_instance.GetInstance(),
            service_instance.GetMajor(),
            ::vsomeip::ANY_MINOR);
    }
}

void VSomeIPConnection::DoReleaseService(const common::ServiceInstance& service_instance)
{
    VSomeIPConnection& connection = VSomeIPConnection::getInstance();
    GuardedRequestServiceRefcountList::LockedPtr refcounts = connection.request_service_refcounts_.Get();
    RequestServiceRefcountList::iterator entry = refcounts->find(service_instance);
    if (entry != refcounts->end()) {
        if (entry->second <= 1) {
            refcounts->erase(entry);
            connection.getApplication().release_service(service_instance.GetService(), service_instance.GetInstance());
        } else {
            --entry->second;
        }
    }
}

bool VSomeIPConnection::ValidateServiceVersion(::vsomeip::major_version_t available_major_version,
    ::vsomeip::minor_version_t available_minor_version,
    ::vsomeip::major_version_t required_major_version,
    ::vsomeip::minor_version_t required_minor_version,
    bool is_minumum_minor_policy_enabled,
    uint32_t num_of_blacklisted_versions,
    const types::BlacklistedVersion* blacklisted_versions)
{
    if (available_major_version != required_major_version) {
        return false;
    }

    if (is_minumum_minor_policy_enabled) {
        if (available_minor_version < required_minor_version) {
            return false;
        }
    } else if (required_minor_version != ::vsomeip::ANY_MINOR) {
        if (available_minor_version != required_minor_version) {
            return false;
        }
    }

    for (uint32_t idx = 0; idx < num_of_blacklisted_versions; idx++) {
        if (blacklisted_versions[idx].minor == available_minor_version
            && (blacklisted_versions[idx].major == types::UndefinedBlServiceVersionMajor
                || blacklisted_versions[idx].major == available_major_version)) {
            return false;
        }
    }

    return true;
}

bool VSomeIPConnection::ValidateAvailableServiceVersion(::vsomeip::service_t service_id,
    ::vsomeip::instance_t instance_id,
    ::vsomeip::major_version_t required_major_version,
    ::vsomeip::minor_version_t required_minor_version,
    bool is_minumum_minor_policy_enabled,
    uint32_t num_of_blacklisted_versions,
    const types::BlacklistedVersion* blacklisted_versions)
{
    // Figure out available major and minor version thru vsomeip are_available API
    ::vsomeip::application::available_t availableServiceInstances;
    if (!application_->are_available(availableServiceInstances, service_id, instance_id)) {
        return false;
    }

    auto service_id_map_it = availableServiceInstances.find(service_id);
    if (service_id_map_it == availableServiceInstances.end()) {
        return false;
    }

    auto instance_id_map_it = service_id_map_it->second.find(instance_id);
    if (instance_id_map_it == service_id_map_it->second.end()) {
        return false;
    }

    auto major_version_map_it = instance_id_map_it->second.find(required_major_version);
    if (major_version_map_it == instance_id_map_it->second.end()) {
        return false;
    }

    return ValidateServiceVersion(major_version_map_it->first,  // available major version
        major_version_map_it->second,  // available minor version
        required_major_version,
        required_minor_version,
        is_minumum_minor_policy_enabled,
        num_of_blacklisted_versions,
        blacklisted_versions);
}

}  // namespace runtime
}  // namespace vsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
