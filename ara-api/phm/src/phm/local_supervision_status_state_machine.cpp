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

#include "ara/phm/local_supervision_status_state_machine.h"

namespace ara
{
namespace phm
{

LocalSupervisionStatus LocalSupervisionStatusStateMachine::UpdateLocalSupervisionStatus(LocalSupervisionType type,
    LocalSupervision::Status status)
{
    if (LocalSupervisionType::ALIVE == type) {
        if (LocalSupervision::Status::CORRECT == status) {
            aliveCorrect_++;
        } else {
            aliveIncorrect_++;
        }
    } else if (LocalSupervisionType::DEADLINE == type) {
        if (LocalSupervision::Status::CORRECT == status) {
            deadlineCorrect_++;
        } else {
            deadlineIncorrect_++;
        }
    } else {  // logical
        if (LocalSupervision::Status::CORRECT == status) {
            logicalCorrect_++;
        } else {
            logicalIncorrect_++;
        }
    }
    StateMachineUpdate();  // perform state transition (if necessary)
    return status_;
}

void LocalSupervisionStatusStateMachine::StateMachineUpdate()
{
    switch (status_) {
    case LocalSupervisionStatus::kOK:
        // @uptrace{SWS_PHM_00206, 0000000000000000000000000000000000000000}
        if ((0 < aliveIncorrect_ && 0 == failedSupervisionCyclesTolerance_) || 0 < deadlineIncorrect_
            || 0 < logicalIncorrect_) {
            status_ = LocalSupervisionStatus::kExpired;
            ResetSupervisionResultCounters();
        }

        // @uptrace{SWS_PHM_00207, 0000000000000000000000000000000000000000}
        else if ((0 < aliveIncorrect_ && 0 < failedSupervisionCyclesTolerance_)
            && (0 == deadlineIncorrect_ && 0 == logicalIncorrect_)) {
            status_ = LocalSupervisionStatus::kFailed;
            failedSupervisionReferenceCycles_++;
            ResetSupervisionResultCounters();
        }

        // @uptrace{SWS_PHM_00205, 0000000000000000000000000000000000000000}
        else {
            // stay in OK
        }
        break;

    case LocalSupervisionStatus::kFailed:
        // @uptrace{SWS_PHM_00208, 0000000000000000000000000000000000000000}
        if ((0 < aliveIncorrect_ && failedSupervisionReferenceCycles_ < failedSupervisionCyclesTolerance_)
            && (0 == deadlineIncorrect_ && 0 == logicalIncorrect_)) {
            // stay in failed
            failedSupervisionReferenceCycles_++;
            ResetSupervisionResultCounters();
        }

        // @uptrace{SWS_PHM_00208, 0000000000000000000000000000000000000000}
        else if ((0 == aliveIncorrect_ && 1 < failedSupervisionReferenceCycles_)
            && (0 == deadlineIncorrect_ && 0 == logicalIncorrect_)) {
            // stay in failed
            failedSupervisionReferenceCycles_--;
        }

        // @uptrace{SWS_PHM_00209, 0000000000000000000000000000000000000000}
        else if ((0 == aliveIncorrect_ && 1 == failedSupervisionReferenceCycles_)
            && (0 == deadlineIncorrect_ && 0 == logicalIncorrect_)) {
            status_ = LocalSupervisionStatus::kOK;
            failedSupervisionReferenceCycles_--;  // = 0
            ResetSupervisionResultCounters();
        }

        // @uptrace{SWS_PHM_00210, 0000000000000000000000000000000000000000}
        else if ((0 < aliveIncorrect_ && failedSupervisionReferenceCycles_ >= failedSupervisionCyclesTolerance_)
            || (0 < deadlineIncorrect_ || 0 < logicalIncorrect_)) {
            status_ = LocalSupervisionStatus::kExpired;
            ResetSupervisionResultCounters();
        }

        else {
            // nothing, stay in FAILED
        }
        break;

    case LocalSupervisionStatus::kExpired:
        // no exit from expired -> status gets stuck here
        break;

    case LocalSupervisionStatus::kDeactivated:
        // TODO ASWS_HM_00208 ASWS_HM_00209
        break;

    default:
        // undefined state, should never happen
        break;
    }
}

void LocalSupervisionStatusStateMachine::ResetSupervisionResultCounters()
{
    aliveCorrect_ = 0;
    aliveIncorrect_ = 0;

    deadlineCorrect_ = 0;
    deadlineIncorrect_ = 0;

    logicalCorrect_ = 0;
    logicalIncorrect_ = 0;
}

LocalSupervisionStatusStateMachine::LocalSupervisionStatusStateMachine(InterfaceType supervisedEntityId,
    std::uint32_t failedSupervisionCyclesTolerance)
    : supervisedEntityId_{supervisedEntityId}
    , failedSupervisionCyclesTolerance_{failedSupervisionCyclesTolerance}
    , status_{LocalSupervisionStatus::kOK}
    , failedSupervisionReferenceCycles_{0}
{
    ResetSupervisionResultCounters();
}
}  // namespace phm
}  // namespace ara
