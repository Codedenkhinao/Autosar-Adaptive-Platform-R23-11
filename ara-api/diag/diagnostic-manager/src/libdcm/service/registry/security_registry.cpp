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

#include "dcm/service/registry/security_registry.h"

#include <algorithm>

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

void SecurityRegistry::NotifySubscribers(const ClientAddress clientAddress,
    const ara::core::Optional<const SecurityLevelType> newLevel)
{
    // first, process the ubsubscribe queue to make sure
    // we don't notify already unsubscribed clients
    ProcessUnsubscribeRequests();
    // send notifications
    for (auto& cb : m_subscribers) {
        cb.second(clientAddress, newLevel);
    }
    // some clients might have unsubscribed upon notification
    ProcessUnsubscribeRequests();
}

void SecurityRegistry::UpdateSecurityLevel(const ClientAddress clientAddress, const SecurityLevelType newLevel)
{
    std::lock_guard<std::mutex> lock{m_mutex};
    if (m_lastClient && clientAddress != *m_lastClient) {
        NotifySubscribers(*m_lastClient, {});
        m_lastClient = clientAddress;
        m_securityLevel = newLevel;
        NotifySubscribers(clientAddress, newLevel);
    } else if (!m_lastClient) {
        m_lastClient = clientAddress;
        m_securityLevel = newLevel;
        NotifySubscribers(clientAddress, newLevel);
    } else if (!m_securityLevel || newLevel != *m_securityLevel) {
        m_securityLevel = newLevel;
        NotifySubscribers(clientAddress, newLevel);
    }
}

void SecurityRegistry::LockEcu(const ClientAddress /*clientAddress*/)
{
    std::lock_guard<std::mutex> lock{m_mutex};
    if (m_lastClient) {
        m_securityLevel.reset();
        NotifySubscribers(*m_lastClient, {});
        m_lastClient.reset();
    }
}

ara::core::Optional<SecurityRegistry::SecurityLevelType> SecurityRegistry::CurrentSecurityLevel(
    const ClientAddress clientAddress)
{
    std::lock_guard<std::mutex> lock{m_mutex};
    if (m_securityLevel && m_lastClient && clientAddress == *m_lastClient) {
        return m_securityLevel;
    }

    return {};
}

SecurityRegistry::SubscriberId SecurityRegistry::Subscribe(const Callback newCallback)
{
    std::lock_guard<std::mutex> lock{m_mutex};
    // first, process the deletion/unsubscribe queue
    ProcessUnsubscribeRequests();
    // now add the new listener
    const auto id = m_nextId++;
    m_subscribers.emplace(std::make_pair(id, newCallback));
    return id;
}

void SecurityRegistry::Unsubscribe(const SubscriberId id)
{
    if (m_mutex.try_lock()) {
        // mutex successfully locked, deleting directly
        std::lock_guard<std::mutex> lock{m_mutex, std::adopt_lock};
        m_subscribers.erase(id);
    } else {
        // locked by other thread, add to deletion queue
        std::lock_guard<std::mutex> lock{m_unsubscribeMutex};
        m_unsubscribeRequests.emplace(id);
    }
}

void SecurityRegistry::ProcessUnsubscribeRequests()
{
    std::lock_guard<std::mutex> lock{m_unsubscribeMutex};
    for (auto& id : m_unsubscribeRequests) {
        m_subscribers.erase(id);
    }
    m_unsubscribeRequests.clear();
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
