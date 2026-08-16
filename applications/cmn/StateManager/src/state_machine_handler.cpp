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

#include "state_machine_handler.h"
#include "constants.h"

namespace apd
{
namespace sm
{
namespace
{
ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger = ara::log::CreateLogger("SM", "State Machine");
    return logger;
}

}  // namespace

StateMachineHandler::StateMachineHandler(std::unique_ptr<apd::sm::config::StateMachineParser> stateManagerParser)
    : stateManagerParser_{std::move(stateManagerParser)}
{
    auto stateMachines = stateManagerParser_->GetStateMachines();
    for (auto stateMachine : stateMachines) {
        stateMachines_[stateMachine.name] = stateMachine.states;
    }

    auto actionLists = stateManagerParser_->GetActionLists();
    for (auto actionList : actionLists) {
        actionLists_[actionList.name] = actionList.actionItems;
    }
}

bool StateMachineHandler::SwitchState(ara::core::String const& machine, ara::core::String const& state)
{
    auto stateMachineItreator = stateMachines_.find(machine);
    if (stateMachineItreator != stateMachines_.end()) {
        for (auto states : stateMachineItreator->second) {
            if (states.name.compare(state)) {
                return true;
            }
        }
    }
    return false;
}

}  // namespace sm
}  // namespace apd
