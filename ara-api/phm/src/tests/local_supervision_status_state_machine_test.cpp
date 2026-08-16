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

#include "gtest/gtest.h"

#include "ara/phm/types.h"
#include "ara/phm/local_supervision_status_state_machine.h"

namespace ara
{
namespace phm
{

InterfaceType supervisedEntityId = "RPort_0";

// @uptrace{SWS_PHM_00203, 0000000000000000000000000000000000000000}
TEST(LocalSupervisionStatusStateMachine, InitialStatus)
{
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 0);
    EXPECT_EQ(LocalSupervisionStatus::kOK, sm.GetLocalSupervisionStatus());
}

// @uptrace{SWS_PHM_00205, 0000000000000000000000000000000000000000}
TEST(LocalSupervisionStatusStateMachine, OkStayOk)
{
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 0);
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::DEADLINE, LocalSupervision::Status::CORRECT);
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::ALIVE, LocalSupervision::Status::CORRECT);
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::LOGICAL, LocalSupervision::Status::CORRECT);
    EXPECT_EQ(LocalSupervisionStatus::kOK, sm.GetLocalSupervisionStatus());
}

TEST(LocalSupervisionStatusStateMachine, OkAliveIncorrectNoTolerance)
{
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 0);
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);  // out of bounds
    EXPECT_EQ(LocalSupervisionStatus::kExpired, sm.GetLocalSupervisionStatus());
}

// @uptrace{SWS_PHM_00206, 0000000000000000000000000000000000000000}
TEST(LocalSupervisionStatusStateMachine, OkDeadlineIncorrect)
{
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 0);
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::DEADLINE, LocalSupervision::Status::INCORRECT);
    EXPECT_EQ(LocalSupervisionStatus::kExpired, sm.GetLocalSupervisionStatus());
}

// @uptrace{SWS_PHM_00206, 0000000000000000000000000000000000000000}
TEST(LocalSupervisionStatusStateMachine, OkLogicalIncorrect)
{
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 0);
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::LOGICAL, LocalSupervision::Status::INCORRECT);
    EXPECT_EQ(LocalSupervisionStatus::kExpired, sm.GetLocalSupervisionStatus());
}

// @uptrace{SWS_PHM_00207, 0000000000000000000000000000000000000000}
TEST(LocalSupervisionStatusStateMachine, OkAliveIncorrectTolerance)
{
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 2);
    sm.UpdateLocalSupervisionStatus(
        LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);  // within tolerance
    EXPECT_EQ(LocalSupervisionStatus::kFailed, sm.GetLocalSupervisionStatus());
    EXPECT_EQ(1, sm.GetFailedSupervisionReferenceCycles());
}

// @uptrace{SWS_PHM_00208, 0000000000000000000000000000000000000000}
TEST(LocalSupervisionStatusStateMachine, FailedAliveIncorrectIncrement)
{
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 5);
    // transition to FAILED to start
    sm.UpdateLocalSupervisionStatus(
        LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);  // within tolerance
    // check for correct start point
    EXPECT_EQ(LocalSupervisionStatus::kFailed, sm.GetLocalSupervisionStatus());
    EXPECT_EQ(1, sm.GetFailedSupervisionReferenceCycles());

    // fail again
    sm.UpdateLocalSupervisionStatus(
        LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);  // within tolerance
    EXPECT_EQ(2, sm.GetFailedSupervisionReferenceCycles());

    EXPECT_EQ(LocalSupervisionStatus::kFailed, sm.GetLocalSupervisionStatus());
}

// @uptrace{SWS_PHM_00209, 0000000000000000000000000000000000000000}
TEST(LocalSupervisionStatusStateMachine, FailedCorrectRecover)
{
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 2);
    sm.UpdateLocalSupervisionStatus(
        LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);  // within tolerance
    // FAIL at first
    EXPECT_EQ(LocalSupervisionStatus::kFailed, sm.GetLocalSupervisionStatus());
    EXPECT_EQ(1, sm.GetFailedSupervisionReferenceCycles());

    // recover
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::DEADLINE, LocalSupervision::Status::CORRECT);
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::ALIVE, LocalSupervision::Status::CORRECT);
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::LOGICAL, LocalSupervision::Status::CORRECT);

    EXPECT_EQ(LocalSupervisionStatus::kOK, sm.GetLocalSupervisionStatus());
    EXPECT_EQ(0, sm.GetFailedSupervisionReferenceCycles());
}

// @uptrace{SWS_PHM_00208, 0000000000000000000000000000000000000000}
TEST(LocalSupervisionStatusStateMachine, FailedAliveIncorrectNoTolerance)
{
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 3);
    sm.UpdateLocalSupervisionStatus(
        LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);  // within tolerance
    // fail at first
    EXPECT_EQ(LocalSupervisionStatus::kFailed, sm.GetLocalSupervisionStatus());
    EXPECT_EQ(1, sm.GetFailedSupervisionReferenceCycles());

    // alive incorrect and tolerance exceeded
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);  // out of bounds
    EXPECT_EQ(LocalSupervisionStatus::kExpired, sm.GetLocalSupervisionStatus());
}

// @uptrace{SWS_PHM_00210, 0000000000000000000000000000000000000000}
TEST(LocalSupervisionStatusStateMachine, FailedDeadlineIncorrect)
{
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 1);
    sm.UpdateLocalSupervisionStatus(
        LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);  // within tolerance
    // fail at first
    EXPECT_EQ(LocalSupervisionStatus::kFailed, sm.GetLocalSupervisionStatus());
    EXPECT_EQ(1, sm.GetFailedSupervisionReferenceCycles());

    // deadline incorrect
    sm.UpdateLocalSupervisionStatus(
        LocalSupervisionType::DEADLINE, LocalSupervision::Status::INCORRECT);  // out of bounds
    EXPECT_EQ(LocalSupervisionStatus::kExpired, sm.GetLocalSupervisionStatus());
}

// @uptrace{SWS_PHM_00210, 0000000000000000000000000000000000000000}
TEST(LocalSupervisionStatusStateMachine, FailedLogicalIncorrect)
{
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 1);
    sm.UpdateLocalSupervisionStatus(
        LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);  // within tolerance
    // fail at first
    EXPECT_EQ(LocalSupervisionStatus::kFailed, sm.GetLocalSupervisionStatus());
    EXPECT_EQ(1, sm.GetFailedSupervisionReferenceCycles());

    // deadline incorrect
    sm.UpdateLocalSupervisionStatus(
        LocalSupervisionType::LOGICAL, LocalSupervision::Status::INCORRECT);  // out of bounds
    EXPECT_EQ(LocalSupervisionStatus::kExpired, sm.GetLocalSupervisionStatus());
}

// @uptrace{SWS_PHM_00208, 0000000000000000000000000000000000000000}
TEST(LocalSupervisionStatusStateMachine, FailedStayFailed)
{
#include <iostream>
    LocalSupervisionStatusStateMachine sm(supervisedEntityId, 5);
    sm.UpdateLocalSupervisionStatus(
        LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);  // within tolerance
    // fail in the first place
    EXPECT_EQ(LocalSupervisionStatus::kFailed, sm.GetLocalSupervisionStatus());
    EXPECT_EQ(1, sm.GetFailedSupervisionReferenceCycles());

    // fail again
    sm.UpdateLocalSupervisionStatus(
        LocalSupervisionType::ALIVE, LocalSupervision::Status::INCORRECT);  // within tolerance
    EXPECT_EQ(2, sm.GetFailedSupervisionReferenceCycles());

    // decrement
    sm.UpdateLocalSupervisionStatus(LocalSupervisionType::DEADLINE, LocalSupervision::Status::CORRECT);
    // TODO currently, another correct deadline or logical supervision also decrements -> transition to OK

    // still failed, but decremented
    EXPECT_EQ(LocalSupervisionStatus::kFailed, sm.GetLocalSupervisionStatus());
    EXPECT_EQ(1, sm.GetFailedSupervisionReferenceCycles());
}

}  // namespace phm
}  // namespace ara
