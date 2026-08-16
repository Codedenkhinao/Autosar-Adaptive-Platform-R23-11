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

#ifndef SOURCE_DCM_SERVICE_PROCESSORS_0X27_SECURITY_ACCESS_H_
#define SOURCE_DCM_SERVICE_PROCESSORS_0X27_SECURITY_ACCESS_H_

#include <atomic>
#include <memory>

#include "boost/property_tree/ptree.hpp"
#include "ara/core/map.h"
#include "ara/core/optional.h"

#include "0x27_security_access_config.h"

#include "uds_transport/uds_message_ext.h"
#include "uds/session_type.h"
#include "dcm/conversation/conversation.h"
#include "common/service_processor_with_sid.h"
#include "dcm/service/registry/session_registry.h"

#include "ara/diag/diagnostic_manager/securityaccess_proxy.h"
#include "ara/log/logger.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

/**
 * \brief class which provides SecurityAccess handling.
 *
 * \uptrace{SWS_DM_00236}
 */
class SecurityAccess : public ara::diag::ServiceProcessorWithSid
{
    using Proxy = ara::diag::diagnostic_manager::proxy::SecurityAccessProxy;

public:
    /**
     * \brief Constructor for the SecurityAccess ServiceProcessor.
     *
     * \param sid The UDS Service ID that this ServiceProcessorWithSid shall handle.
     * \param config The configuration subtree for this service processor.
     */
    explicit SecurityAccess(const boost::property_tree::ptree& config);
    virtual ~SecurityAccess();

    inline bool HasSubFunctions() const override
    {
        return true;
    }

    /**
     * \brief The handler for SecurityAccess.
     *
     * \param message The request message of the service.
     * \param conversation The conversation context in which the service will be handled.
     *
     * \uptrace{SWS_DM_00249}
     * \uptrace{SWS_DM_00362}
     * \uptrace{SWS_DM_00363}
     * \uptrace{SWS_DM_00270}
     * \uptrace{SWS_DM_00271}
     * \uptrace{SWS_DM_00272}
     */
    ServiceProcessor::Response HandleMessage(const ara::diag::uds_transport::UdsMessageExt& message,
        conversation::Conversation& conversation) override;

private:
    ServiceProcessor::Response HandleRequestSeedMessage(const ara::diag::uds_transport::UdsMessageExt& request_message,
        const uint8_t subFunction,
        const uds_transport::ByteVector& securityAccessDataRecord);
    ServiceProcessor::Response HandleSendKeyMessage(const ara::diag::uds_transport::UdsMessageExt& request_message,
        const uint8_t subFunction,
        const uds_transport::ByteVector& securityKey);

    virtual std::unique_ptr<Proxy> GetProxyFor(const ara::core::Optional<ara::com::InstanceIdentifier> id);
    virtual bool IsServiceAvailable(const std::unique_ptr<Proxy>& proxy)
    {
        return proxy.get() != nullptr;
    }
    virtual auto GetSeed(const std::unique_ptr<Proxy>& proxy,
        const ByteVectorType& securityAccessDataRecord,
        const ara::diag::MetaInfoType& metaInfo) -> decltype(proxy->GetSeed(securityAccessDataRecord, metaInfo))
    {
        return proxy->GetSeed(securityAccessDataRecord, metaInfo);
    }
    virtual auto CompareKey(const std::unique_ptr<Proxy>& proxy,
        const ByteVectorType& securityKey,
        const ara::diag::MetaInfoType& metaInfo) -> decltype(proxy->CompareKey(securityKey, metaInfo))
    {
        return proxy->CompareKey(securityKey, metaInfo);
    }
    virtual auto Cancel(const std::unique_ptr<Proxy>& proxy, const ara::diag::MetaInfoType& metaInfo)
        -> decltype(proxy->Cancel(metaInfo))
    {
        return proxy->Cancel(metaInfo);
    }

    void IncrementAttCnt(const unsigned limit);
    void StoreAttCnt();
    void OnSessionChange(const ara::core::Optional<const ara::diag::uds::SessionType> newSession);

    ara::log::Logger& m_log{ara::log::CreateLogger("DMSA", "DM SecurityAccess context")};
    SecurityAccessConfig m_config;
    ara::core::Optional<unsigned> m_requestedSeedId{};  // aka ISO "sub-function xx"
    std::atomic_uint m_attCnt{0};
    ara::core::Map<unsigned, ara::core::Optional<uds_transport::ByteVector>> m_staticSeed{};
    ara::core::Optional<SessionRegistry::SubscriberId> m_subscriberId;

protected:
    ara::core::Optional<unsigned> m_unlockedLevel{};
};

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_SERVICE_PROCESSORS_0X27_SECURITY_ACCESS_H_
