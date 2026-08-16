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

#include "ara/phm/phm_error_domain.h"
#include "ara/phm/recovery_action.h"
#include "ara/phm/handler.h"
#include "ara/log/logger.h"

namespace ara
{
namespace phm
{

void Handler::RegisterHandler(const std::string& rHandler)
{
    auto& logger_{ara::log::CreateLogger(
        "RegisterHandler", "SAFETY_APP Register's Handler with PHM_DAEMON", ara::log::LogLevel::kVerbose)};

    regHandler_ = rHandler;
    logger_.LogInfo() << "Recovery Handler Registered";
}

ara::core::Result<void> Handler::Offer()
{
    handlerStatus_ = true;
    return ara::core::Result<void>::FromValue();
    // TODO [SWS_PHM_01143]
}

void Handler::StopOffer()
{
    handlerStatus_ = false;
}

ara::core::Result<bool> Handler::GetHandlerEnableStatus() const
{
    return handlerStatus_;
}

void Handler::SendMessageToPhm(const std::string& responseStatus)
{
    this->responseStatus_ = responseStatus;
}

std::string Handler::GetResponseStatus() const
{
    return responseStatus_;
}
int Handler::GetKTimeout() const
{
    return kTimeout_;
}

// explicit  RecoveryHandler::ApplicationRecoveryAction (ara::core::InstanceSpecifier const &instance)
// {
//      //TODO
// }

}  // namespace phm
}  // namespace ara
