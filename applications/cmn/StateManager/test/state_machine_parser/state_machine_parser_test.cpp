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
#include "config/state_machine_parser.h"

using namespace apd::sm::config;

TEST(StateMachineParserTest, Loading)
{
    StateMachineParser stateMachineParser("sm_config.json");

    ASSERT_EQ(stateMachineParser.GetStateMachines().size(), 2U);
    const StateMachine& stateMachineData_0 = stateMachineParser.GetStateMachines()[0];
    EXPECT_STREQ("StateMachineA", stateMachineData_0.name.c_str());
    EXPECT_STREQ("State1", stateMachineData_0.states[0].name.c_str());
    EXPECT_STREQ("actionList1", stateMachineData_0.states[0].actionList.c_str());

    const StateMachine& stateMachineData_1 = stateMachineParser.GetStateMachines()[1];
    EXPECT_STREQ("StateMachineB", stateMachineData_1.name.c_str());
    EXPECT_STREQ("StateX", stateMachineData_1.states[0].name.c_str());
    EXPECT_STREQ("actionList1", stateMachineData_1.states[0].actionList.c_str());

    ASSERT_EQ(stateMachineParser.GetActionLists().size(), 2U);
    const ActionList& actionList_0 = stateMachineParser.GetActionLists()[0];
    EXPECT_STREQ("actionList1", actionList_0.name.c_str());
    EXPECT_EQ(0U, actionList_0.actionItems[0].order);
    EXPECT_STREQ("FunctionGroupStateActionItem1", actionList_0.actionItems[0].actionItem.c_str());

    const ActionList& actionList_1 = stateMachineParser.GetActionLists()[1];
    EXPECT_STREQ("actionList2", actionList_1.name.c_str());
    EXPECT_EQ(1U, actionList_0.actionItems[1].order);
    EXPECT_STREQ("SyncActionItem", actionList_1.actionItems[1].actionItem.c_str());

    ASSERT_EQ(stateMachineParser.GetFunctionGroupStateActionItems().size(), 3U);
    const FunctionGroupStateActionItem& functionGroupStateActionItem_0
        = stateMachineParser.GetFunctionGroupStateActionItems()[0];
    EXPECT_STREQ("FunctionGroupStateActionItem1", functionGroupStateActionItem_0.name.c_str());
    EXPECT_STREQ("FG1.On", functionGroupStateActionItem_0.function_group_state.c_str());

    const FunctionGroupStateActionItem& functionGroupStateActionItem_1
        = stateMachineParser.GetFunctionGroupStateActionItems()[1];
    EXPECT_STREQ("FunctionGroupStateActionItem2", functionGroupStateActionItem_1.name.c_str());
    EXPECT_STREQ("FG1.Verify", functionGroupStateActionItem_1.function_group_state.c_str());

    ASSERT_EQ(stateMachineParser.GetStateMachineActionItems().size(), 3U);
    const StateMachineActionItem& stateMachineActionItem_0 = stateMachineParser.GetStateMachineActionItems()[0];
    EXPECT_STREQ("StateMachineActionItem1", stateMachineActionItem_0.name.c_str());
    EXPECT_STREQ("StateMachineA", stateMachineActionItem_0.start.c_str());
    EXPECT_STREQ("StateMachineB", stateMachineActionItem_0.stop.c_str());

    const StateMachineActionItem& stateMachineActionItem_1 = stateMachineParser.GetStateMachineActionItems()[1];
    EXPECT_STREQ("StateMachineActionItem2", stateMachineActionItem_1.name.c_str());
    EXPECT_STREQ("StateMachineA", stateMachineActionItem_1.start.c_str());

    const StateMachineActionItem& stateMachineActionItem_2 = stateMachineParser.GetStateMachineActionItems()[2];
    EXPECT_STREQ("StateMachineActionItem3", stateMachineActionItem_2.name.c_str());
    EXPECT_STREQ("StateMachineB", stateMachineActionItem_2.stop.c_str());

    ASSERT_EQ(stateMachineParser.GetSyncActionItems().size(), 1U);
    const SyncActionItem& syncActionItem = stateMachineParser.GetSyncActionItems()[0];
    EXPECT_STREQ("SyncActionItem", syncActionItem.name.c_str());
}
