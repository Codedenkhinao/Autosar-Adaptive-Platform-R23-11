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

#include "chrono"
#include "thread"
#include "ara/log/logger.h"

#include "ara/phm/alive_supervision.h"
#include "ara/phm/types.h"
#include "ara/phm/health_channel.h"
#include "ara/phm/supervised_entity.h"

namespace ara
{
namespace phm
{

std::chrono::milliseconds aliveReferenceCycle(50);
unsigned int expectedAliveIndications = 5;
unsigned int maxMargin = 1;
unsigned int minMargin = 1;
std::uint32_t phmCheckpointId = 0;
SupervisionCheckpoint suCheckpoint("RPort_0",
    "SwComponentPrototype_0",
    phmCheckpointId,
    "apd-phm-testlocalsupervision");
ProcessId pid = getpid();

TEST(AliveSupervision, InitialStatus)
{
    std::shared_ptr<AliveSupervision> as
        = std::make_shared<AliveSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            aliveReferenceCycle,
            expectedAliveIndications,
            maxMargin,
            minMargin,
            suCheckpoint);
    EXPECT_EQ(AliveSupervision::Status::CORRECT, as->GetSupervisionStatus());
    EXPECT_EQ(0, as->GetAliveSupervisionCycles());
}

TEST(AliveSupervision, IncorrectProcessName)
{
    const std::string incorrectNames[6] = {"INCORRECT_Process_name_configuration",
        "",
        "aaaaaaaaa",
        "zzzzzzz",
        "apd-phm-testlocalsupervisionPOSTFIX",
        "Apd-phm-testlocalsupervision"};

    for (std::string name : incorrectNames) {
        SupervisionCheckpoint suCheckpointIncorrectProcess("RPort_0", "SwComponentPrototype_0", phmCheckpointId, name);
        std::shared_ptr<AliveSupervision> as
            = std::make_shared<AliveSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
                aliveReferenceCycle,
                expectedAliveIndications,
                maxMargin,
                minMargin,
                suCheckpointIncorrectProcess);
        as->StartSupervision();
        as->NextCheckpointReached(suCheckpointIncorrectProcess, pid);
        std::this_thread::sleep_for(std::chrono::milliseconds(60));
        EXPECT_EQ(AliveSupervision::Status::INCORRECT, as->GetSupervisionStatus());
        EXPECT_EQ(0, as->GetAliveSupervisionCycles()) << "supervision name: " << name;
    }
}

TEST(AliveSupervision, DifferentCheckpointWithSameContent)
{
    SupervisionCheckpoint suCheckpointDifferent(
        "RPort_0", "SwComponentPrototype_0", phmCheckpointId, "apd-phm-testlocalsupervision");
    std::shared_ptr<AliveSupervision> as
        = std::make_shared<AliveSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            aliveReferenceCycle,
            expectedAliveIndications,
            maxMargin,
            minMargin,
            suCheckpoint);
    as->StartSupervision();
    as->NextCheckpointReached(suCheckpointDifferent, pid);
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    EXPECT_EQ(AliveSupervision::Status::INCORRECT, as->GetSupervisionStatus());
    EXPECT_EQ(1, as->GetAliveSupervisionCycles());
}

TEST(AliveSupervision, TooFew)
{
    std::shared_ptr<AliveSupervision> as
        = std::make_shared<AliveSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            aliveReferenceCycle,
            expectedAliveIndications,
            maxMargin,
            minMargin,
            suCheckpoint);
    as->StartSupervision();
    as->NextCheckpointReached(suCheckpoint, pid);
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    EXPECT_EQ(AliveSupervision::Status::INCORRECT, as->GetSupervisionStatus());
    EXPECT_EQ(1, as->GetAliveSupervisionCycles());
}

TEST(AliveSupervision, WithinMargins)
{
    std::shared_ptr<AliveSupervision> as
        = std::make_shared<AliveSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            aliveReferenceCycle,
            expectedAliveIndications,
            maxMargin,
            minMargin,
            suCheckpoint);
    as->StartSupervision();
    for (int i = 0; i < 5; i++) {
        as->NextCheckpointReached(suCheckpoint, pid);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    EXPECT_EQ(AliveSupervision::Status::CORRECT, as->GetSupervisionStatus());
    EXPECT_EQ(5, as->GetAliveSupervisionCycles());
}

TEST(AliveSupervision, TooManyCheckBeforeExpiry)
{
    std::shared_ptr<AliveSupervision> as
        = std::make_shared<AliveSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            aliveReferenceCycle,
            expectedAliveIndications,
            maxMargin,
            minMargin,
            suCheckpoint);
    as->StartSupervision();
    for (int i = 0; i < 8; i++) {
        as->NextCheckpointReached(suCheckpoint, pid);
    }
    EXPECT_EQ(AliveSupervision::Status::INCORRECT, as->GetSupervisionStatus());
    EXPECT_EQ(8, as->GetAliveSupervisionCycles());
}

TEST(AliveSupervision, TooManyCheckOnExpiry)
{
    std::shared_ptr<AliveSupervision> as
        = std::make_shared<AliveSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            aliveReferenceCycle,
            expectedAliveIndications,
            maxMargin,
            minMargin,
            suCheckpoint);
    as->StartSupervision();
    for (int i = 0; i < 8; i++) {
        as->NextCheckpointReached(suCheckpoint, pid);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(60));  // expire
    EXPECT_EQ(AliveSupervision::Status::INCORRECT, as->GetSupervisionStatus());
    EXPECT_EQ(8, as->GetAliveSupervisionCycles());
}

}  // namespace phm
}  // namespace ara
