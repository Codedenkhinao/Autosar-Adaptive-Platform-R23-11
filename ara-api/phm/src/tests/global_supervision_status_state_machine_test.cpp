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

#include "ara/phm/global_supervision_status_state_machine.h"

namespace ara
{
namespace phm
{

// @uptrace{SWS_PHM_00218, 0000000000000000000000000000000000000000}
TEST(GlobalSupervisionStatusStateMachine, InitialStatus)
{
    std::uint32_t supervisionCycle = 7;
    std::uint32_t expiredSupervisionCyclesTolerance = 1;

    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);
    EXPECT_EQ(GlobalSupervisionStatus::kOK, sm.UpdateGlobalSupervisionStatus(0, 0));
}

// @uptrace{SWS_PHM_00221, d4e9264ad6d95a2e4e069d445f8f899580fffe07} status OK
TEST(GlobalSupervisionStatusStateMachine, kOK)
{
    std::uint32_t supervisionCycle = 7;
    std::uint32_t expiredSupervisionCyclesTolerance = 1;
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;

    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));
}

// @uptrace{SWS_PHM_00223, eb3efc3f5ab7fb44a70560f5a38a9f27d8d52c2f} OK change to Failed
TEST(GlobalSupervisionStatusStateMachine, kOKtokFailed)
{
    std::uint32_t supervisionCycle = 7;
    std::uint32_t expiredSupervisionCyclesTolerance = 1;
    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);

    // Switch kDeactivate to kOK as initial state
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Validate state change from kOK to kFailed
    localStatusCounterFAILED = 1;
    localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kFailed,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));
}

// @uptrace{SWS_PHM_00224, b9537749c1384a6d0820bdbfd5d42ecd7f406549} OK change to Expired
TEST(GlobalSupervisionStatusStateMachine, kOKtokExpired)
{
    std::uint32_t supervisionCycle = 7;
    std::uint32_t expiredSupervisionCyclesTolerance = 1;
    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);

    // Switch kDeactivate to kOK as initial state
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Validate state change from kOK to kExpired
    localStatusCounterFAILED = 0;
    localStatusCounterEXPIRED = 1;

    EXPECT_EQ(GlobalSupervisionStatus::kExpired,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));
}

// @uptrace{SWS_PHM_00225, d682ece02d94f5bb4d800ee4ab44c7eb8f6a77d6} OK change to Stopped
TEST(GlobalSupervisionStatusStateMachine, kOKtokStopped)
{
    std::uint32_t supervisionCycle = 7;
    std::uint32_t expiredSupervisionCyclesTolerance = 0;
    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);

    // Switch kDeactivate to kOK as initial state
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Validate state change from kOK to kStopped
    localStatusCounterFAILED = 0;
    localStatusCounterEXPIRED = 1;

    EXPECT_EQ(GlobalSupervisionStatus::kStopped,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));
}

// @uptrace{SWS_PHM_00226, abf9682388a6aceb88cc3b0ce5c0668f5631f6ea} stay in Failed
TEST(GlobalSupervisionStatusStateMachine, kFailed)
{
    std::uint32_t supervisionCycle = 7;
    std::uint32_t expiredSupervisionCyclesTolerance = 1;
    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);

    // Switch kDeactivate to kOK as initial state
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Switch state from kOK to kFailed
    localStatusCounterFAILED = 1;
    localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kFailed,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Validate state remains kFailed
    localStatusCounterFAILED = 1;
    localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kFailed,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));
}

// @uptrace{SWS_PHM_00227, 54b3d4c61af0ed0f40499db5b562bfd3fb438ede} Failed change to OK
TEST(GlobalSupervisionStatusStateMachine, kFailedtokOK)
{
    std::uint32_t supervisionCycle = 7;
    std::uint32_t expiredSupervisionCyclesTolerance = 1;
    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);

    // Switch kDeactivate to kOK as initial state
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Switch state from kOK to kFailed
    localStatusCounterFAILED = 1;
    localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kFailed,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Validate state change from kFailed to kOK
    localStatusCounterFAILED = 0;
    localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));
}

// @uptrace{SWS_PHM_00228, 5f49a011b3fe75fa3160b332d074195bd176ef3b} Failed change to Expired
TEST(GlobalSupervisionStatusStateMachine, kFailedtokExpired)
{
    std::uint32_t supervisionCycle = 7;
    std::uint32_t expiredSupervisionCyclesTolerance = 1;
    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);

    // Switch kDeactivate to kOK as initial state
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Switch state from kOK to kFailed
    localStatusCounterFAILED = 1;
    localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kFailed,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Validate state change from kFailed to kExpired
    localStatusCounterFAILED = 0;
    localStatusCounterEXPIRED = 1;
    EXPECT_EQ(GlobalSupervisionStatus::kExpired,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));
}

// @uptrace{SWS_PHM_00229, 6ac4cf0d3bde79b3f0463780a417f55d084b4639} Failed change to Stopped
TEST(GlobalSupervisionStatusStateMachine, kFailedtokStopped)
{
    std::uint32_t supervisionCycle = 7;
    std::uint32_t expiredSupervisionCyclesTolerance = 0;
    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);

    // Switch kDeactivate to kOK as initial state
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Switch state from kOK to kFailed
    localStatusCounterFAILED = 1;
    localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kFailed,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Validate state change from kFailed to kStopped
    localStatusCounterFAILED = 0;
    localStatusCounterEXPIRED = 1;
    EXPECT_EQ(GlobalSupervisionStatus::kStopped,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));
}

// @uptrace{SWS_PHM_00230, a1b9e682c8aa23e060a80c3b903a7f35fb3bf8a2} Stay in Expired
TEST(GlobalSupervisionStatusStateMachine, kExpired)
{
    std::uint32_t supervisionCycle = 7;
    // To Validate the state remains kExpired when tolerance > Expired count
    std::uint32_t expiredSupervisionCyclesTolerance = 2;
    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);

    // Switch kDeactivate to kOK as initial state
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Switch state from kOK to kExpired
    localStatusCounterFAILED = 0;
    localStatusCounterEXPIRED = 1;
    EXPECT_EQ(GlobalSupervisionStatus::kExpired,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Validate state remains kExpired as tolerance is 2
    localStatusCounterFAILED = 0;
    localStatusCounterEXPIRED = 1;
    EXPECT_EQ(GlobalSupervisionStatus::kExpired,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));
}

// @uptrace{SWS_PHM_00231, a50a69b2c2c2639b8ac16472e45cba7d3af829a1} Expired to Stopped
TEST(GlobalSupervisionStatusStateMachine, kExpiredtokStopped)
{
    std::uint32_t supervisionCycle = 7;
    std::uint32_t expiredSupervisionCyclesTolerance = 1;
    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);

    // Switch kDeactivate to kOK as initial state
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Switch state from kOK to kExpired
    localStatusCounterFAILED = 0;
    localStatusCounterEXPIRED = 1;
    EXPECT_EQ(GlobalSupervisionStatus::kExpired,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Validate state change from kExpired to kStopped
    localStatusCounterFAILED = 0;
    localStatusCounterEXPIRED = 1;
    EXPECT_EQ(GlobalSupervisionStatus::kStopped,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));
}

// @uptrace{SWS_PHM_00232, 8774b8eae18d09468da61a6c8f00d8c3827cf8de} Stay in Stopped
TEST(GlobalSupervisionStatusStateMachine, kStopped)
{
    std::uint32_t supervisionCycle = 7;
    std::uint32_t expiredSupervisionCyclesTolerance = 0;
    GlobalSupervisionStatusStateMachine sm(supervisionCycle, expiredSupervisionCyclesTolerance);

    // Switch kDeactivate to kOK as initial state
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;
    EXPECT_EQ(GlobalSupervisionStatus::kOK,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Switch from kOK to kStopped
    localStatusCounterFAILED = 0;
    localStatusCounterEXPIRED = 1;
    EXPECT_EQ(GlobalSupervisionStatus::kStopped,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));

    // Validate state remains kStopped
    localStatusCounterFAILED = 0;
    localStatusCounterEXPIRED = 1;
    EXPECT_EQ(GlobalSupervisionStatus::kStopped,
        sm.UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED));
}
}  // namespace phm
}  // namespace ara
