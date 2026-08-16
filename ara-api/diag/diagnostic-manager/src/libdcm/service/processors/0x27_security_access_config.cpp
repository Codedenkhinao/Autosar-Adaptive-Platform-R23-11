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

#include "0x27_security_access_config.h"

#include <chrono>
using std::chrono::seconds;
#include "boost/property_tree/ptree.hpp"
using boost::property_tree::ptree;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

SecurityAccessConfig::SecurityAccessConfig(const ptree& config)
{
    // Allow global (common) instance settings to reduce the amount of copy/paste
    // in the actual instances declaration.
    // E.g. all instances inherit global values unless they override them.
    const auto commonSettings = ParseConfigEntry(config);

    auto instances = config.get_child_optional("instances");
    if (instances) {
        for (const auto& item : *instances) {
            auto secLevel = item.second.get_child_optional("securityLevel");
            ptree pt;
            auto perIdSettings = ParseConfigEntry(secLevel.value_or(pt));
            perIdSettings.splice(commonSettings);
            // non-static seed assumed by default
            if (!perIdSettings.useStaticSeed)
                perIdSettings.useStaticSeed = false;
            // zero size for accessDataRecord by default
            if (!perIdSettings.accessDataRecordSize)
                perIdSettings.accessDataRecordSize = 0;

            // If Delay_Timer and Att_Cnt are not supported, a random seed shall always be used.
            bool shouldWarnStaticSeedOverride = false;
            if (perIdSettings.numFailedSecurityAccess.value_or(0) == 0
                && perIdSettings.securityDelayTime.value_or(0) == 0) {
                if (perIdSettings.useStaticSeed.value()) {
                    // Will override useStaticSeed value, need to warn the user
                    shouldWarnStaticSeedOverride = true;
                }
                perIdSettings.useStaticSeed = false;
            }

            ara::com::InstanceIdentifier instanceId{
                ("SOME/IP:" + std::to_string(item.second.get<uint32_t>("instanceId"))).c_str()};

            // SWS_AdaptiveDiagnostics, Table A.50:
            // * requestSeedId -> implemented as integer
            // * securityAccessClass -> _NOT_ implemented, can be converted to securityLevel by generator
            // * securityLevel -> implemented as object with members (pairs)
            const auto requestSeedId = item.second.get<unsigned>("requestSeedId");
            if (requestSeedId % 2 == 0) {
                std::ostringstream err{};
                err << "Request seed id is expected to be odd. Found an even id=" << requestSeedId;
                throw std::runtime_error(err.str());
            }

            CheckMandatoryAttribute(perIdSettings.keySize, m_keySizeString, requestSeedId);
            CheckMandatoryAttribute(
                perIdSettings.numFailedSecurityAccess, m_numFailedSecurityAccessString, requestSeedId);
            CheckMandatoryAttribute(perIdSettings.securityDelayTime, m_securityDelayTimeString, requestSeedId);
            CheckMandatoryAttribute(perIdSettings.seedSize, m_seedSizeString, requestSeedId);

            m_supportedSubFunctions.set(requestSeedId);
            m_supportedSubFunctions.set(requestSeedId + 1);
            const auto paramId = SubFunctionToParamId(requestSeedId);

            if (shouldWarnStaticSeedOverride) {
                m_log.LogWarn() << "Static seed setting has been overriden for request seed id " << requestSeedId
                                << " as per ISO requirement";
            }

            auto res = m_instances.emplace(paramId, std::make_tuple(instanceId, perIdSettings));
            if (!res.second) {
                m_log.LogWarn() << "An element with the same requestSeedId (" << requestSeedId << ") already exists";
            }
        }
    }
}

SecurityAccessConfig::Config SecurityAccessConfig::ParseConfigEntry(const ptree& config)
{
    Config result{};

    // type aliases
    using accessDataRecordSizeType = decltype(result.accessDataRecordSize)::value_type;
    using keySizeType = decltype(result.keySize)::value_type;
    using numFailedSecurityAccessType = decltype(result.numFailedSecurityAccess)::value_type;
    using securityDelayTimeType = decltype(result.securityDelayTime)::value_type;
    using seedSizeType = decltype(result.seedSize)::value_type;
    using useStaticSeedType = decltype(result.useStaticSeed)::value_type;

    result.accessDataRecordSize = config.get_optional<accessDataRecordSizeType>(m_accessDataRecordSizeString);
    result.keySize = config.get_optional<keySizeType>(m_keySizeString);
    result.numFailedSecurityAccess = config.get_optional<numFailedSecurityAccessType>(m_numFailedSecurityAccessString);
    result.securityDelayTime = config.get_optional<securityDelayTimeType>(m_securityDelayTimeString);
    result.seedSize = config.get_optional<seedSizeType>(m_seedSizeString);
    result.useStaticSeed = config.get_optional<useStaticSeedType>(m_staticSeedString);

    return result;
}

ara::core::Optional<std::reference_wrapper<const SecurityAccessConfig::Config>> SecurityAccessConfig::GetConfigFor(
    const unsigned subfunction) const
{
    auto paramId = SubFunctionToParamId(subfunction);
    auto instanceIter = m_instances.find(paramId);
    if (instanceIter != m_instances.end()) {
        return std::cref(std::get<Config>(instanceIter->second));
    }

    return {};
}

ara::core::Optional<ara::com::InstanceIdentifier> SecurityAccessConfig::GetInstanceIdFor(
    const unsigned subfunction) const
{
    auto paramId = SubFunctionToParamId(subfunction);
    auto instanceIter = m_instances.find(paramId);
    if (instanceIter != m_instances.end()) {
        return std::get<ara::com::InstanceIdentifier>(instanceIter->second);
    }

    return {};
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
