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

#ifndef SOURCE_DCM_SERVICE_PROCESSORS_0X27_SECURITY_ACCESS_CONFIG_H_
#define SOURCE_DCM_SERVICE_PROCESSORS_0X27_SECURITY_ACCESS_CONFIG_H_

#include <bitset>
#include <chrono>
#include <sstream>
#include <stdexcept>
#include <tuple>

#include "boost/optional.hpp"
#include "boost/property_tree/ptree.hpp"

#include "ara/com/instance_identifier.h"
#include "ara/core/map.h"
#include "ara/core/optional.h"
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
 * \brief Helper class which provides SecurityAccess configuration handling.
 */
class SecurityAccessConfig final
{
public:
    SecurityAccessConfig() = default;
    explicit SecurityAccessConfig(const boost::property_tree::ptree& config);
    explicit SecurityAccessConfig(const SecurityAccessConfig& other)
        : m_supportedSubFunctions(other.m_supportedSubFunctions)
        , m_instances(other.m_instances)
    { }

    SecurityAccessConfig& operator=(const SecurityAccessConfig& other)
    {
        m_supportedSubFunctions = other.m_supportedSubFunctions;
        m_instances = other.m_instances;
        return *this;
    }

    // configuration for each instance/level
    struct Config
    {
        // SWS_AdaptiveDiagnostics, Table A.51:
        // * accessDataRecordSize -> implemented as integer (when present)
        // * keySize -> integer
        // * numFailedSecurityAccess (aka ISO Att_Cnt) -> integer
        // * securityDelayTime (aka ISO Delay_Timer) -> integer (number of seconds)
        // * seedSize -> integer
        boost::optional<unsigned> accessDataRecordSize;
        boost::optional<unsigned> keySize;
        boost::optional<unsigned> numFailedSecurityAccess;
        boost::optional<unsigned> securityDelayTime;
        boost::optional<unsigned> seedSize;
        // ISO 14229-1, Table I.1:
        // A boolean value where true indicates that a seed is stored and re-used in a positive
        // response to a seed request under certain conditions according to Table I.2.
        // A value of false indicates that a random seed is used every time a new seed request is received.
        boost::optional<bool> useStaticSeed;

        void splice(const Config& other)
        {
            if (!accessDataRecordSize)
                accessDataRecordSize = other.accessDataRecordSize;
            if (!keySize)
                keySize = other.keySize;
            if (!numFailedSecurityAccess)
                numFailedSecurityAccess = other.numFailedSecurityAccess;
            if (!securityDelayTime)
                securityDelayTime = other.securityDelayTime;
            if (!seedSize)
                seedSize = other.seedSize;
            if (!useStaticSeed)
                useStaticSeed = other.useStaticSeed;
        };
    };

    ara::core::Optional<std::reference_wrapper<const Config>> GetConfigFor(const unsigned subfunction) const;
    ara::core::Optional<ara::com::InstanceIdentifier> GetInstanceIdFor(const unsigned subfunction) const;
    bool IsSubFunctionSupported(const unsigned subFunction) const
    {
        return m_supportedSubFunctions[subFunction];
    }

private:
    // attribute names (config key names)
    static constexpr auto m_accessDataRecordSizeString = "accessDataRecordSize";
    static constexpr auto m_keySizeString = "keySize";
    static constexpr auto m_numFailedSecurityAccessString = "numFailedSecurityAccess";
    static constexpr auto m_securityDelayTimeString = "securityDelayTime";
    static constexpr auto m_seedSizeString = "seedSize";
    static constexpr auto m_staticSeedString = "staticSeed";

    // possible value for sub-function according to ISO 14229-1 is [0 .. 0x7f]
    static constexpr unsigned m_maxId = 0x7F;
    static constexpr unsigned m_maxParam = m_maxId / 2;
    std::bitset<m_maxId> m_supportedSubFunctions = {};
    ara::core::Map<unsigned, std::tuple<ara::com::InstanceIdentifier, Config>> m_instances = {};

    ara::log::Logger& m_log = ara::log::CreateLogger("DMSA", "DM SecurityAccess context");

    Config ParseConfigEntry(const boost::property_tree::ptree& config);
    static constexpr unsigned SubFunctionToParamId(const unsigned subFunction)
    {
        unsigned paramId = 0;

        if (subFunction < m_maxId) {
            if (subFunction % 2 == 1) {
                paramId = (subFunction + 1) / 2;
            } else {
                paramId = subFunction / 2;
            }
        }

        return paramId;
    }
    template <typename T>
    static void CheckMandatoryAttribute(const boost::optional<T>& attr,
        const std::string& name,
        const unsigned requestId)
    {
        if (!attr) {
            std::ostringstream err{};
            err << "Attribute " << name << " not found for request id " << requestId;
            throw std::runtime_error(err.str());
        }
    }
};

inline bool operator==(const SecurityAccessConfig::Config& lhs, const SecurityAccessConfig::Config& rhs)
{
    return lhs.accessDataRecordSize == rhs.accessDataRecordSize && lhs.keySize == rhs.keySize
        && lhs.numFailedSecurityAccess == rhs.numFailedSecurityAccess && lhs.securityDelayTime == rhs.securityDelayTime
        && lhs.seedSize == rhs.seedSize && lhs.useStaticSeed == rhs.useStaticSeed;
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_SERVICE_PROCESSORS_0X27_SECURITY_ACCESS_CONFIG_H_
