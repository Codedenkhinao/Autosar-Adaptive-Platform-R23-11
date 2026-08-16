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

#ifndef ARA_COM_LIBE2EXF_CONFIG_HELPERS_H
#define ARA_COM_LIBE2EXF_CONFIG_HELPERS_H

#include <memory>

#include <ara/com/e2exf/config.h>
#include <ara/com/e2exf/types.h>

namespace ara
{
namespace com
{
namespace e2exf
{

template <typename ProfileType, typename ProfileConfigType>
void RegisterProfileProtector(Config& transformerConfig,
    const DataIdentifier dataIdentifier,
    const ProfileConfigType& profileConfig)
{
    if (transformerConfig.profileProtectors.find(dataIdentifier) != transformerConfig.profileProtectors.end()) {
        throw std::invalid_argument{"Wrong configuration of E2E: overlapping configuration"};
    }
    transformerConfig.profileProtectors[dataIdentifier] = std::make_shared<ProfileType>(profileConfig);
}

template <typename ProfileType, typename ProfileConfigType>
void RegisterProfileChecker(Config& transformerConfig,
    const DataIdentifier dataIdentifier,
    const ProfileConfigType& profileConfig)
{
    if (transformerConfig.profileCheckers.find(dataIdentifier) != transformerConfig.profileCheckers.end()) {
        throw std::invalid_argument{"Wrong configuration of E2E: overlapping configuration"};
    }
    transformerConfig.profileCheckers[dataIdentifier] = std::make_shared<ProfileType>(profileConfig);
}

template <typename ProtectorType, typename CheckerType, typename ProfileConfigType>
void RegisterProfile(Config& config,
    const DataIdentifier dataIdentifier,
    const ProfileConfigType& profileConfig,
    bool isProtector,
    bool isChecker)
{
    if (isProtector) {
        RegisterProfileProtector<ProtectorType>(config, dataIdentifier, profileConfig);
    }
    if (isChecker) {
        RegisterProfileChecker<CheckerType>(config, dataIdentifier, profileConfig);
    }
}

inline void RegisterStateMachine(Config& transformerConfig,
    const DataIdentifier dataIdentifier,
    const ara::com::e2e::Config& stateMachineConfig)
{
    if (transformerConfig.stateMachines.find(dataIdentifier) != transformerConfig.stateMachines.end()) {
        throw std::invalid_argument{"Wrong configuration of E2E: overlapping configuration"};
    }

    transformerConfig.stateMachines[dataIdentifier] = std::make_shared<com::e2e::StateMachine>(stateMachineConfig);
}

}  // namespace e2exf
}  // namespace com
}  // namespace ara

#endif  // ARA_COM_LIBE2EXF_CONFIG_HELPERS_H
