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

#include "ara/core/vector.h"
#include "ara/log/logger.h"

#include "ara/phm/logical_supervision.h"
#include "ara/phm/types.h"

namespace ara
{
namespace phm
{

/*
 * Currently, the control flow is valid if the Checkpoint IDs are incrementing
 * e.g. 0 -> 1 -> 2
 * and invalid if not
 * e.g. 2 -> 1 or 1 -> 3
 */

extern ProcessId pid;
ara::core::Vector<SupervisionCheckpoint> initialCheckpoints{
    SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 0, "apd-phm-testlocalsupervision")};
ara::core::Vector<SupervisionCheckpoint> finalCheckpoints{
    SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 9, "apd-phm-testlocalsupervision")};
ara::core::Vector<std::pair<SupervisionCheckpoint, SupervisionCheckpoint> > transitions{
    {SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 1, "apd-phm-testlocalsupervision"),
        SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 0, "apd-phm-testlocalsupervision")},
    {SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 2, "apd-phm-testlocalsupervision"),
        SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 1, "apd-phm-testlocalsupervision")},
    {SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 3, "apd-phm-testlocalsupervision"),
        SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 2, "apd-phm-testlocalsupervision")},
    {SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 4, "apd-phm-testlocalsupervision"),
        SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 3, "apd-phm-testlocalsupervision")},
    {SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 5, "apd-phm-testlocalsupervision"),
        SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 4, "apd-phm-testlocalsupervision")},
    {SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 6, "apd-phm-testlocalsupervision"),
        SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 5, "apd-phm-testlocalsupervision")},
    {SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 7, "apd-phm-testlocalsupervision"),
        SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 6, "apd-phm-testlocalsupervision")},
    {SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 8, "apd-phm-testlocalsupervision"),
        SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 7, "apd-phm-testlocalsupervision")},
    {SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 9, "apd-phm-testlocalsupervision"),
        SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", 8, "apd-phm-testlocalsupervision")}};

SupervisionCheckpoint notInGraph("RPort_0", "SwComponentPrototype_0", 100, "apd-phm-testlocalsupervision");

TEST(LogicalSupervision, InitialStatus)
{
    std::shared_ptr<LogicalSupervision> ls = std::make_shared<LogicalSupervision>(
        ara::log::CreateLogger("PHM", "PHM context"), initialCheckpoints, finalCheckpoints, transitions);
    EXPECT_EQ(LogicalSupervision::Status::CORRECT, ls->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00296, 9f9a32bee6bc715e3bd0fa254fb5d0434c4704c8}
TEST(LogicalSupervision, GraphInitialActivityStatus)
{
    std::shared_ptr<LogicalSupervision> ls = std::make_shared<LogicalSupervision>(
        ara::log::CreateLogger("PHM", "PHM context"), initialCheckpoints, finalCheckpoints, transitions);
    EXPECT_EQ(false, ls->GetGraphActivityStatus());
}

/// @uptrace{ASWS_HM_00252, f090187bcf8c2184dc3192e342885b65c411d151}
/// @uptrace{ASWS_HM_00273, ac45e7cc93d05552a931c7fe08801178fd31ab9f}
TEST(LogicalSupervision, GraphInactiveInitialCheckpointActivate)
{
    std::shared_ptr<LogicalSupervision> ls = std::make_shared<LogicalSupervision>(
        ara::log::CreateLogger("PHM", "PHM context"), initialCheckpoints, finalCheckpoints, transitions);
    ls->NextCheckpointReached(initialCheckpoints.front(), pid);
    EXPECT_EQ(true, ls->GetGraphActivityStatus());
    EXPECT_EQ(LogicalSupervision::Status::CORRECT, ls->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00252, f090187bcf8c2184dc3192e342885b65c411d151}
TEST(LogicalSupervision, GraphInactiveNonInitialCheckpoint)
{
    std::shared_ptr<LogicalSupervision> ls = std::make_shared<LogicalSupervision>(
        ara::log::CreateLogger("PHM", "PHM context"), initialCheckpoints, finalCheckpoints, transitions);
    // non-initial
    ls->NextCheckpointReached(transitions.at(4).first, pid);

    EXPECT_EQ(false, ls->GetGraphActivityStatus());
    EXPECT_EQ(LogicalSupervision::Status::INCORRECT, ls->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00252, f090187bcf8c2184dc3192e342885b65c411d151}
TEST(LogicalSupervision, GraphActiveValidSuccessor)
{
    std::shared_ptr<LogicalSupervision> ls = std::make_shared<LogicalSupervision>(
        ara::log::CreateLogger("PHM", "PHM context"), initialCheckpoints, finalCheckpoints, transitions);
    ls->NextCheckpointReached(initialCheckpoints.front(), pid);
    ls->NextCheckpointReached(transitions.at(0).first, pid);
    EXPECT_EQ(true, ls->GetGraphActivityStatus());
    EXPECT_EQ(LogicalSupervision::Status::CORRECT, ls->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00252, f090187bcf8c2184dc3192e342885b65c411d151}
TEST(LogicalSupervision, GraphActiveInvalidSuccessor)
{
    std::shared_ptr<LogicalSupervision> ls = std::make_shared<LogicalSupervision>(
        ara::log::CreateLogger("PHM", "PHM context"), initialCheckpoints, finalCheckpoints, transitions);
    ls->NextCheckpointReached(initialCheckpoints.front(), pid);
    ls->NextCheckpointReached(transitions.at(1).first, pid);
    EXPECT_EQ(true, ls->GetGraphActivityStatus());
    EXPECT_EQ(LogicalSupervision::Status::INCORRECT, ls->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00252, f090187bcf8c2184dc3192e342885b65c411d151}
TEST(LogicalSupervision, GraphActiveInvalidSuccessorStopsSupervision)
{
    std::shared_ptr<LogicalSupervision> ls = std::make_shared<LogicalSupervision>(
        ara::log::CreateLogger("PHM", "PHM context"), initialCheckpoints, finalCheckpoints, transitions);
    ls->NextCheckpointReached(initialCheckpoints.front(), pid);
    ls->NextCheckpointReached(transitions.at(1).first, pid);  // invalid
    ls->NextCheckpointReached(transitions.at(2).first, pid);  // would be valid again
    EXPECT_EQ(true, ls->GetGraphActivityStatus());
    EXPECT_EQ(LogicalSupervision::Status::INCORRECT, ls->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00252, f090187bcf8c2184dc3192e342885b65c411d151}
TEST(LogicalSupervision, GraphActiveInvalidSuccessorStopsSupervision2)
{
    std::shared_ptr<LogicalSupervision> ls = std::make_shared<LogicalSupervision>(
        ara::log::CreateLogger("PHM", "PHM context"), initialCheckpoints, finalCheckpoints, transitions);
    ls->NextCheckpointReached(initialCheckpoints.front(), pid);
    ls->NextCheckpointReached(transitions.at(1).first, pid);  // invalid
    ls->NextCheckpointReached(transitions.at(0).first, pid);  // would be valid to initial
    EXPECT_EQ(true, ls->GetGraphActivityStatus());
    EXPECT_EQ(LogicalSupervision::Status::INCORRECT, ls->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00331, 2901a87895d765e0966d85869cdb820178ce876c}
TEST(LogicalSupervision, GraphValidFlowToFinal)
{
    std::shared_ptr<LogicalSupervision> ls = std::make_shared<LogicalSupervision>(
        ara::log::CreateLogger("PHM", "PHM context"), initialCheckpoints, finalCheckpoints, transitions);
    for (int i = 0; i < 10; i++) {
        ls->NextCheckpointReached(
            SupervisionCheckpoint("RPort_0", "SwComponentPrototype_0", i, "apd-phm-testlocalsupervision"), pid);
    }
    EXPECT_EQ(false, ls->GetGraphActivityStatus());
    EXPECT_EQ(LogicalSupervision::Status::CORRECT, ls->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00297, 3ae49083c76214a8507fcf601def22db9766c6e3}
TEST(LogicalSupervision, GraphInactiveIgnoreCheckpointNotInGraph)
{
    std::shared_ptr<LogicalSupervision> ls = std::make_shared<LogicalSupervision>(
        ara::log::CreateLogger("PHM", "PHM context"), initialCheckpoints, finalCheckpoints, transitions);
    ls->NextCheckpointReached(notInGraph, pid);
    EXPECT_EQ(false, ls->GetGraphActivityStatus());
    EXPECT_EQ(LogicalSupervision::Status::CORRECT, ls->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00297, 3ae49083c76214a8507fcf601def22db9766c6e3}
TEST(LogicalSupervision, GraphActiveIgnoreCheckpointNotInGraph)
{
    std::shared_ptr<LogicalSupervision> ls = std::make_shared<LogicalSupervision>(
        ara::log::CreateLogger("PHM", "PHM context"), initialCheckpoints, finalCheckpoints, transitions);
    ls->NextCheckpointReached(initialCheckpoints.front(), pid);
    ls->NextCheckpointReached(notInGraph, pid);
    EXPECT_EQ(true, ls->GetGraphActivityStatus());
    EXPECT_EQ(LogicalSupervision::Status::CORRECT, ls->GetSupervisionStatus());
}

}  // namespace phm
}  // namespace ara
