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

#ifndef SOURCE_DCM_SERVICE_REGISTRY_SECURITY_REGISTRY_H_
#define SOURCE_DCM_SERVICE_REGISTRY_SECURITY_REGISTRY_H_

#include <cstdint>
#include <functional>
#include <mutex>
#include <unordered_set>

#include "ara/core/optional.h"
#include "ara/diag/uds_transport/uds_message.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

/**
 * \brief Class for storing active security level.
 *
 * Only one security leve can be active at any time according to ISO.
 * Supports notifications via callback mechanism.
 *
 */
class SecurityRegistry
{
public:
    SecurityRegistry() = default;
    virtual ~SecurityRegistry() = default;

    using ClientAddress = ara::diag::uds_transport::UdsMessage::Address;
    using SecurityLevelType = unsigned;

    void UpdateSecurityLevel(const ClientAddress clientAddress, const SecurityLevelType newLevel);
    void LockEcu(const ClientAddress clientAddress);
    ara::core::Optional<SecurityLevelType> CurrentSecurityLevel(const ClientAddress clientAddress);

    using Callback = std::function<void(const ClientAddress, const ara::core::Optional<const SecurityLevelType>)>;
    using SubscriberId = std::uintmax_t;
    SubscriberId Subscribe(const Callback newCallback);
    void Unsubscribe(const SubscriberId id);

private:
    /**
     * \brief Active security level.
     */
    ara::core::Optional<SecurityLevelType> m_securityLevel;
    ara::core::Optional<ClientAddress> m_lastClient;
    /**
     * \brief Subscribers.
     */
    SubscriberId m_nextId{0};
    ara::core::Map<SubscriberId, Callback> m_subscribers;
    /**
     * \brief Mutex to synchronize parallel access.
     */
    std::mutex m_mutex;
    /**
     * \brief Unsubscribe queue (to support unsubscribe inside callback).
     */
    std::unordered_set<SubscriberId> m_unsubscribeRequests;
    std::mutex m_unsubscribeMutex;

    void NotifySubscribers(const ClientAddress clientAddress,
        const ara::core::Optional<const SecurityLevelType> newLevel);
    void ProcessUnsubscribeRequests();
};

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_SERVICE_REGISTRY_SECURITY_REGISTRY_H_
