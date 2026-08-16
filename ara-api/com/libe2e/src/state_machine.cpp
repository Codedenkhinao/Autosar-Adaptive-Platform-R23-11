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

#include "ara/com/e2e/state_machine.h"
#include "ara/com/e2e/e2e_types.h"
#include <cassert>

namespace ara
{

namespace com
{

namespace e2e
{

StateMachine::StateMachine(const e2e::Config& cfg)
    : config{cfg}
    , genericProfileCheckStatusWindow{config.windowSize, e2e::ProfileCheckStatus::kNotAvailable}
    , windowTopIndex{0U}
    , okCount{0U}
    , errorCount{0U}
    , state{e2e::SMState::kNoData}
    , stateMachineMutex{}
{ }

StateMachine::StateMachine(const e2e::StateMachine& oth)
    : config{oth.config}
    , genericProfileCheckStatusWindow(oth.genericProfileCheckStatusWindow)
    , windowTopIndex{oth.windowTopIndex}
    , okCount{oth.okCount}
    , errorCount{oth.errorCount}
    , state{oth.state}
    , stateMachineMutex{}
{ }

StateMachine::StateMachine(StateMachine&& oth) noexcept
    : config{oth.config}
    , genericProfileCheckStatusWindow(std::move(oth.genericProfileCheckStatusWindow))
    , windowTopIndex{oth.windowTopIndex}
    , okCount{oth.okCount}
    , errorCount{oth.errorCount}
    , state{oth.state}
    , stateMachineMutex{}

{ }

StateMachine& StateMachine::operator=(const e2e::StateMachine& oth)
{
    if (this != &oth) {
        config = oth.config;
        genericProfileCheckStatusWindow = oth.genericProfileCheckStatusWindow;
        windowTopIndex = oth.windowTopIndex;
        okCount = oth.okCount;
        errorCount = oth.errorCount;
        state = oth.state;
        // We do not copy the stateMachineMutex
    }
    return *this;
}

StateMachine& StateMachine::operator=(StateMachine&& oth) noexcept
{
    if (this != &oth) {
        config = oth.config;
        genericProfileCheckStatusWindow = std::move(oth.genericProfileCheckStatusWindow);
        windowTopIndex = oth.windowTopIndex;
        okCount = oth.okCount;
        errorCount = oth.errorCount;
        state = oth.state;
        // We do not move the stateMachineMutex
    }
    return *this;
}

/**
 * @startuml
 *
 * [*] --> State::NODATA : State::DEINIT / Transition through init()
 *
 * State::NODATA : Check(ProfileStatus, Config, State)
 * State::NODATA --> State::NODATA : [ProfileStatus != ERROR] /
 * AddStatus(ProfileStatus, State)
 * State::NODATA --> State::INIT : [ELSE]
 *
 * State::INIT : Check(ProfileStatus, Config, State) /
 * AddStatus(ProfileStatus, State)
 * State::INIT --> State::VALID : [(State->errorCount <=
 * Config->maxErrorStateInit) && (State->okCount >=
 * Config->minOkStateInit)]
 * State::INIT --> State::INVALID : [(State->errorCount >
 * Config->maxErrorStateInit)]
 * State::INIT --> State::INIT : [ELSE]
 *
 * State::VALID : Check(ProfileStatus, Config, State) /
 * AddStatus(ProfileStatus, State)
 * State::VALID --> State::VALID : [(State->errorCount <=
 * Config->maxErrorStateValid) && (State->okCount
 * >= Config->minOkStateValid)]
 * State::VALID --> State::INVALID : [ELSE]
 *
 * State::INVALID : check(ProfileStatus, Config, State) /
 * addStatus(ProfileStatus, State)
 * State::INVALID --> State::VALID : [(State->errorCount <=
 * Config->MaxErrorStateInwalid) &&
 * (State->okCount >= Config->minOkStateInvalid)]
 * State::INVALID --> State::INVALID : [ELSE]
 *
 * @enduml
 */
void StateMachine::Check(const e2e::ProfileCheckStatus genericProfileCheckStatus, e2e::SMState& smState) noexcept
{
    std::lock_guard<std::mutex> lock(stateMachineMutex);
    switch (state) {
    case SMState::kNoData:
        HandleStateNoData(genericProfileCheckStatus);
        break;
    case SMState::kInit:
        HandleStateInit(genericProfileCheckStatus);
        break;
    case SMState::kValid:
        HandleStateValid(genericProfileCheckStatus);
        break;
    case SMState::kInvalid:
        HandleStateInvalid(genericProfileCheckStatus);
        break;
    case SMState::kStateMDisabled:
        break;  // Keep the same state
    default:
        assert(false && "Unhandled special ENUM constant");
    }
    smState = state;
}
/**@}*/
/* ==================================================================================================================
 */

/**
 * @addtogroup StaticFunctionsDefinitions Static functions definitions
 *  @{
 */

void StateMachine::HandleStateNoData(const ProfileCheckStatus profileStatus) noexcept
{
    if ((profileStatus != ProfileCheckStatus::kError) && (profileStatus != ProfileCheckStatus::kNoNewData)) {
        state = SMState::kInit;
    } else {
        // Keep the same state
    }
}

void StateMachine::HandleStateInit(const ProfileCheckStatus profileStatus) noexcept
{
    AddStatus(profileStatus);
    if ((errorCount <= config.maxErrorStateInit) && (okCount >= config.minOkStateInit)) {
        state = SMState::kValid;
    } else if (errorCount > config.maxErrorStateInit) {
        state = SMState::kInvalid;
    } else {
        state = SMState::kInit;
    }
}

void StateMachine::HandleStateValid(const ProfileCheckStatus profileStatus) noexcept
{
    AddStatus(profileStatus);
    if ((errorCount <= config.maxErrorStateValid) && (okCount >= config.minOkStateValid)) {
        state = SMState::kValid;
    } else {
        state = SMState::kInvalid;
    }
}

void StateMachine::HandleStateInvalid(const ProfileCheckStatus profileStatus) noexcept
{
    AddStatus(profileStatus);
    if ((errorCount <= config.maxErrorStateInvalid) && (okCount >= config.minOkStateInvalid)) {
        state = SMState::kValid;
    } else {
        // Keep the same state
    }
}

void StateMachine::AddStatus(const ProfileCheckStatus genericProfileCheckStatus) noexcept
{
    // update counter according to oldest value (overridden in next step)
    switch (genericProfileCheckStatusWindow[windowTopIndex]) {
    case ProfileCheckStatus::kError:
        --errorCount;
        break;
    case ProfileCheckStatus::kOk:
        --okCount;
        break;
    default:
        break;
    }

    // update status
    genericProfileCheckStatusWindow[windowTopIndex] = genericProfileCheckStatus;

    // set new window top index
    if (windowTopIndex == (config.windowSize - 1U)) {
        windowTopIndex = 0U;
    } else {
        ++windowTopIndex;
    }

    // update counters according to new value
    switch (genericProfileCheckStatus) {
    case ProfileCheckStatus::kError:
        ++errorCount;
        break;
    case ProfileCheckStatus::kOk:
        ++okCount;
        break;
    default:
        break;
    }
}
}  // namespace e2e
}  // namespace com
}  // namespace ara
