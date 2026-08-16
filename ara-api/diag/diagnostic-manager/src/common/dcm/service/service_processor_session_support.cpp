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

#include "common/service_processor_session_support.h"

#include <exception>
#include <sstream>
#include "boost/property_tree/ptree.hpp"

#include "uds/session_type.h"
using ara::diag::uds::SessionType;

namespace ara
{
namespace diag
{

bool ServiceProcessorSessionSupport::IsServiceSupportedInActiveSession(const SessionType& session) const
{
    if (m_sessionWhitelist) {
        // option in config was given on the level of service
        return m_sessionWhitelist->find(session) != m_sessionWhitelist->end();
    } else {
        // no option was given in config => allow by default
        return true;
    }
}

bool ServiceProcessorSessionSupport::IsServiceSubfunctionSupportedInActiveSession(const SessionType& session,
    const unsigned subFunction) const
{
    if (subFunction && m_subFunctionSessionWhitelist.find(subFunction) != m_subFunctionSessionWhitelist.end()) {
        // sub-function is given and corresponding option in config file was present => check it directly
        const auto& whitelist = m_subFunctionSessionWhitelist.at(subFunction);
        return whitelist.find(session) != whitelist.end();
    } else {
        return IsServiceSupportedInActiveSession(session);
    }
}

void ServiceProcessorSessionSupport::ParseConfig(const boost::property_tree::ptree& config,
    const ara::core::String& service_processor_name)
{
    auto allowedSessionsPtree = config.get_child_optional(kAllowedSessionsParameterName);
    if (allowedSessionsPtree) {
        SessionWhitelist wl;
        for (auto& it : allowedSessionsPtree.get()) {
            wl.emplace(static_cast<SessionType>(it.second.get_value<unsigned>()));
        }
        m_sessionWhitelist.emplace(std::move(wl));
    } else {
        // Intentionally empty.
        // If the user has not provided the option, then it's implicitly allowed in all sessions.
        // This, imho, makes it easier to write config file.
        // The user still has the choice of disallowing the service in all sessions by providing the
        // option, which is empty ([]) in the config file. Although it doesn't make much sense...
    }

    auto subFunctionsPtree = config.get_child_optional(kSubFunctionsParameterName);
    if (subFunctionsPtree) {
        for (const auto& sf : subFunctionsPtree.get()) {
            auto subFunctionIdPtree = sf.second.get_child_optional("id");
            if (!subFunctionIdPtree) {
                std::stringstream stream;
                stream << "Missing configuration Option 'id' for ServiceProcessor '" << service_processor_name.c_str()
                       << "' subfunction.";
                throw std::runtime_error(stream.str());
            }
            auto subFunctionId = subFunctionIdPtree.get().get_value<uint8_t>();
            auto subFunctionAllowedSessions = sf.second.get_child_optional(kAllowedSessionsParameterName);
            if (subFunctionAllowedSessions) {
                SessionWhitelist wl;
                for (const auto& it : subFunctionAllowedSessions.get()) {
                    wl.emplace(static_cast<SessionType>(it.second.get_value<unsigned>()));
                }
                m_subFunctionSessionWhitelist[subFunctionId] = std::move(wl);
            } else {
                // intentionally empty, inherited from parent (service / SID) in this case
            }
        }
    }
}

} /* namespace diag */
} /* namespace ara */
