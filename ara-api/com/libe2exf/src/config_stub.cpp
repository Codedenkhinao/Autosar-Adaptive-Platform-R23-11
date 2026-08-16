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

#include <iostream>

#include <ara/com/e2e/profiles.h>

#include "config_stub.h"
#include "config_helpers.h"

namespace ara
{

namespace com
{

namespace e2exf
{

void ConfigStub::GetConfiguration(e2exf::Config& config) const
{
    e2exf::DataIdentifier dataIdentifier{1U};
    try {
        com::profile::profile04::Config profileConfig{0xABCDABCDU, 16U, 28U, 4096U, 2U};
        com::e2e::Config stateMachineConfig{1U, 1U, 1U, 1U, 1U, 1U, 1U};

        RegisterProfile<com::profile::profile04::Protector, com::profile::profile04::Checker>(
            config, dataIdentifier, profileConfig, true, true);
        RegisterStateMachine(config, dataIdentifier, stateMachineConfig);
    } catch (std::invalid_argument&) {
        std::cerr << "Could not create config for " << dataIdentifier << " id." << std::endl;
    }
}
}  // namespace e2exf
}  // namespace com
}  // namespace ara
