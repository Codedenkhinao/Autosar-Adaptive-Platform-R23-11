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

#include "boost/property_tree/ptree.hpp"

#include "gtest/gtest.h"

#include "dcm/conversation/conversation_manager.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "uds_transport/protocol_types_priv.h"
using ara::diag::uds_transport::UdsTransportProtocol;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "test/stub_connection.h"
using ara::diag::test::ConnectionStub;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace conversation
{

struct ConversationManagerFixture : ara::diag::internal::test::DiagBaseTest
{
    ConversationManagerFixture()
        : config_{common::StringToPropertyTree(R"..({
            "Conversation": {
              "WorkerThreads": 0,
              "cmwDiagStatusSvcInstId": 100,
              "p2Timings": [{
                "Session": 1,
                "timing": {
                  "p2": 50,
                  "p2_star": 100
                }
              }]
            }
          })..")}
    {
        conversation_manager_
            = std::make_shared<conversation::ConversationManager>(config_.get_child({"Conversation"}));
    }

    virtual ~ConversationManagerFixture()
    {
        // cleanup any pending stuff, but no exceptions allowed
    }

    // put in any custom data members that you need
    boost::property_tree::ptree config_;
    std::shared_ptr<conversation::ConversationManager> conversation_manager_;
};

TEST_F(ConversationManagerFixture, initiallyEmpty)
{
    EXPECT_EQ(conversation_manager_->GetConversations().size(), 0u);
}

TEST_F(ConversationManagerFixture, singleConversation)
{
    auto connection = std::make_shared<ConnectionStub>(*conversation_manager_);
    ASSERT_EQ(conversation_manager_->GetConversations().size(), 0u);

    UdsMessageExt msg1{0, 0};
    const auto& c1 = conversation_manager_->FindOrCreateConversation(msg1, connection);
    EXPECT_NE(nullptr, c1);

    EXPECT_EQ(conversation_manager_->GetConversations().size(), 1u);
}

TEST_F(ConversationManagerFixture, redoSingleConversation)
{
    auto connection = std::make_shared<ConnectionStub>(*conversation_manager_);
    ASSERT_EQ(conversation_manager_->GetConversations().size(), 0u);

    UdsMessageExt msg1{0, 0};
    const auto& c1 = conversation_manager_->FindOrCreateConversation(msg1, connection);
    EXPECT_NE(nullptr, c1);

    EXPECT_EQ(conversation_manager_->GetConversations().size(), 1u);

    const auto& c2 = conversation_manager_->FindOrCreateConversation(msg1, connection);
    EXPECT_NE(nullptr, c2);
    EXPECT_EQ(c1, c2);

    EXPECT_EQ(conversation_manager_->GetConversations().size(), 1u);

    UdsMessageExt msg2{0, 0};

    const auto& c3 = conversation_manager_->FindOrCreateConversation(msg2, connection);
    EXPECT_NE(nullptr, c3);
    EXPECT_EQ(c1, c3);
    EXPECT_EQ(c2, c3);

    EXPECT_EQ(conversation_manager_->GetConversations().size(), 1u);
}

TEST_F(ConversationManagerFixture, doubleConversation)
{
    auto connection = std::make_shared<ConnectionStub>(*conversation_manager_);
    ASSERT_EQ(conversation_manager_->GetConversations().size(), 0u);

    UdsMessageExt msg1{5, 5};
    const auto& c1 = conversation_manager_->FindOrCreateConversation(msg1, connection);
    EXPECT_NE(nullptr, c1);

    EXPECT_EQ(conversation_manager_->GetConversations().size(), 1u);

    UdsMessageExt msg2{4, 6};

    const auto& c2 = conversation_manager_->FindOrCreateConversation(msg2, connection);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);

    EXPECT_EQ(conversation_manager_->GetConversations().size(), 2u);
}

TEST_F(ConversationManagerFixture, redoDoubleConversation)
{
    auto connection = std::make_shared<ConnectionStub>(*conversation_manager_);
    ASSERT_EQ(conversation_manager_->GetConversations().size(), 0u);

    UdsMessageExt msg1{5, 5};
    const auto& c1 = conversation_manager_->FindOrCreateConversation(msg1, connection);
    EXPECT_NE(nullptr, c1);

    EXPECT_EQ(conversation_manager_->GetConversations().size(), 1u);

    UdsMessageExt msg2{4, 6};

    const auto& c2 = conversation_manager_->FindOrCreateConversation(msg2, connection);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);

    EXPECT_EQ(conversation_manager_->GetConversations().size(), 2u);

    const auto& c3 = conversation_manager_->FindOrCreateConversation(msg1, connection);
    EXPECT_NE(nullptr, c3);
    EXPECT_EQ(c1, c3);
    EXPECT_NE(c2, c3);

    EXPECT_EQ(conversation_manager_->GetConversations().size(), 2u);
}

TEST_F(ConversationManagerFixture, GetThreadPool)
{
    EXPECT_TRUE(conversation_manager_->GetThreadPool().IsEmpty());
}

TEST_F(ConversationManagerFixture, GetSessionP2TimeoutMap)
{
    EXPECT_EQ(conversation_manager_->GetSessionP2TimeoutMap().size(), 1u);
}

} /* namespace conversation */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
