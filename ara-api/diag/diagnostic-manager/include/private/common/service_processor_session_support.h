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

#ifndef ARA_DIAG_COMMON_SERVICE_PROCESSOR_SESSION_SUPPORT_H_
#define ARA_DIAG_COMMON_SERVICE_PROCESSOR_SESSION_SUPPORT_H_

#include <set>
#include "ara/core/string.h"

#include "boost/property_tree/ptree_fwd.hpp"

#include "ara/core/map.h"
#include "ara/core/optional.h"

#include "ara/diag/uds_transport/uds_message.h"
#include "uds/session_type.h"

namespace ara
{
namespace diag
{

/**
 * \brief Delegate for ServiceProcessors that can be used to determine whether a given Service is supported in a given
 * Session.
 */
class ServiceProcessorSessionSupport
{
public:
    virtual ~ServiceProcessorSessionSupport() = default;

    virtual bool IsServiceSupportedInActiveSession(const ara::diag::uds::SessionType& session) const;

    virtual bool IsServiceSubfunctionSupportedInActiveSession(const ara::diag::uds::SessionType& session,
        const unsigned subFunction) const;

    virtual void ParseConfig(const boost::property_tree::ptree& config,
        const ara::core::String& service_processor_name);

private:
    /**
     * \brief Set of Sessions
     */
    typedef std::set<ara::diag::uds::SessionType> SessionWhitelist;

    /**
     * \brief Set of SessionType, in which this Service is allowed.
     */
    ara::core::Optional<SessionWhitelist> m_sessionWhitelist;

    /**
     * \brief Provides an ability to override session-based access permissions for particular sub-function(s) of a
     * service.
     */
    ara::core::Map<uint8_t, SessionWhitelist> m_subFunctionSessionWhitelist;

    /**
     * \brief The name of the configuration parameter containing the session information
     */
    static constexpr auto kAllowedSessionsParameterName = "allowedSessions";

    /**
     * \brief The name of the configuration parameter containing the sub-function information
     */
    static constexpr auto kSubFunctionsParameterName = "subFunctions";
};

} /* namespace diag */
} /* namespace ara */

#endif /* ARA_DIAG_COMMON_SERVICE_PROCESSOR_SESSION_SUPPORT_H_ */
