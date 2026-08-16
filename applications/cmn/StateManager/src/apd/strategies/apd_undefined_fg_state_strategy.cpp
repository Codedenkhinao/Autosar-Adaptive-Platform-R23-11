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

#include "apd/strategies/apd_undefined_fg_state_strategy.h"
#include "constants.h"
#include "ara/log/logger.h"

namespace apd
{
namespace sm
{
namespace
{
ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger = ara::log::CreateLogger("SMUS", "Undefined State");
    return logger;
}
}  // namespace

void APDUndefinedFGStateStrategy::Act(ara::core::StringView functionGroupName,
    std::shared_ptr<StateRequestBuffer> stateRequestBuffer) const
{

    std::shared_ptr<StateRequest> stateRequest
        = std::make_shared<StateRequest>(ara::core::String(functionGroupName), kOff);
    stateRequest->maxNumberOfAttempts = kUndefinedFGStateRetries;
    std::uint8_t prio = kUndefinedFGStatePrio;

    if (functionGroupName == kMachineFG) {
        stateRequest->newState = kSafeMachineFGState;
        prio = kUndefinedMachineFGStatePrio;
    }

    Log().LogInfo() << "Trying to set" << stateRequest->functionGroup << "from Undefined State to"
                    << stateRequest->newState << "state.";

    stateRequestBuffer->Insert(stateRequest, prio);
}

}  // namespace sm
}  // namespace apd
