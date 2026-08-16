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

#include "arpa/inet.h"
#include "gtest/gtest.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "connection/do_ip_connection_manager.h"
using ara::diag::dcm::connection::DoIpConnectionManager;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;

namespace
{
const auto g_config = StringToPropertyTree(R"..({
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
  },
  "EcuInstance": {
    "diagnosticAddress": 48059
  }
})..");

class DoIPConnectionManagerTestAccess : public DoIpConnectionManager
{
public:
    using DoIpConnectionManager::DoIpConnectionManager;
    virtual ~DoIPConnectionManagerTestAccess() = default;

    const auto& GetConnections() const
    {
        return connections_;
    }
};

struct in_addr MakeAddr(const char* addr_string)
{
    struct in_addr retval
    { };
    inet_aton(addr_string, &retval);
    return retval;
}

struct ConnectionManagerFixture : ara::diag::internal::test::DiagBaseTest
{
    std::unique_ptr<ConversationManager> conversation_mgr_{new ConversationManager(g_config.get_child("Conversation"))};
};
}  // namespace

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_DoIp_single)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr
    {
        MakeAddr("1.2.3.4")
    };
    struct in_addr local_addr
    {
        MakeAddr("5.6.7.8")
    };

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection(remote_addr, local_addr);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
    EXPECT_NE(nullptr, c1);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_DoIp_double_duplicate)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr
    {
        MakeAddr("1.2.3.4")
    };
    struct in_addr local_addr
    {
        MakeAddr("5.6.7.8")
    };

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection(remote_addr, local_addr);
    EXPECT_NE(nullptr, c1);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);

    const auto& c2 = cm_.FindOrCreateConnection(remote_addr, local_addr);
    EXPECT_NE(nullptr, c2);
    EXPECT_EQ(c2, c1);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_DoIp_double_remote)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addrs[2]{MakeAddr("1.1.1.1"), MakeAddr("2.2.2.2")};
    struct in_addr local_addr
    {
        MakeAddr("5.6.7.8")
    };

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection(remote_addrs[0], local_addr);
    EXPECT_NE(nullptr, c1);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);

    const auto& c2 = cm_.FindOrCreateConnection(remote_addrs[1], local_addr);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_DoIp_double_local)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr
    {
        MakeAddr("1.1.1.1")
    };
    struct in_addr local_addrs[2]{MakeAddr("2.2.2.2"), MakeAddr("3.3.3.3")};

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection(remote_addr, local_addrs[0]);
    EXPECT_NE(nullptr, c1);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);

    const auto& c2 = cm_.FindOrCreateConnection(remote_addr, local_addrs[1]);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_DoIp_triple_repeatFirst)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addrs[2]{MakeAddr("1.1.1.1"), MakeAddr("2.2.2.2")};
    struct in_addr local_addr
    {
        MakeAddr("5.6.7.8")
    };

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection(remote_addrs[0], local_addr);
    EXPECT_NE(nullptr, c1);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);

    const auto& c2 = cm_.FindOrCreateConnection(remote_addrs[0], local_addr);
    EXPECT_NE(nullptr, c2);
    EXPECT_EQ(c1, c2);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);

    const auto& c3 = cm_.FindOrCreateConnection(remote_addrs[1], local_addr);
    EXPECT_NE(nullptr, c3);
    EXPECT_NE(c2, c3);
    EXPECT_NE(c1, c3);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_DoIp_triple_repeatOuter)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addrs[2]{MakeAddr("1.1.1.1"), MakeAddr("2.2.2.2")};
    struct in_addr local_addr
    {
        MakeAddr("5.6.7.8")
    };

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection(remote_addrs[0], local_addr);
    EXPECT_NE(nullptr, c1);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);

    const auto& c2 = cm_.FindOrCreateConnection(remote_addrs[1], local_addr);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);

    const auto& c3 = cm_.FindOrCreateConnection(remote_addrs[0], local_addr);
    EXPECT_NE(nullptr, c3);
    EXPECT_NE(c2, c3);
    EXPECT_EQ(c1, c3);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_DoIp_triple_repeatSecond)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addrs[2]{MakeAddr("1.1.1.1"), MakeAddr("2.2.2.2")};
    struct in_addr local_addr
    {
        MakeAddr("5.6.7.8")
    };

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection(remote_addrs[0], local_addr);
    EXPECT_NE(nullptr, c1);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);

    const auto& c2 = cm_.FindOrCreateConnection(remote_addrs[1], local_addr);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);

    const auto& c3 = cm_.FindOrCreateConnection(remote_addrs[1], local_addr);
    EXPECT_NE(nullptr, c3);
    EXPECT_EQ(c2, c3);
    EXPECT_NE(c1, c3);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
}

// c1
// c1, c2
// c1, c1 again
// c1, c1 again, c2
// c1, c2, c1 again
// c1, c2, c2 again

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_TCP_singleclientandserver)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr
    {
        MakeAddr("1.2.3.4")
    };
    struct in_addr local_addr
    {
        MakeAddr("5.6.7.8")
    };

    unsigned short remote_port = 1234;
    unsigned short local_port = 4567;

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection_TCP(remote_addr, local_addr, remote_port, local_port);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
    EXPECT_NE(nullptr, c1);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_TCP_sameclientandserver)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr[2]{MakeAddr("1.1.1.1"), MakeAddr("1.1.1.1")};
    struct in_addr local_addr[2]{MakeAddr("5.6.7.8"), MakeAddr("5.6.7.8")};

    unsigned short remote_port[2] = {1234, 1234};
    unsigned short local_port[2] = {4567, 4567};

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection_TCP(remote_addr[0], local_addr[0], remote_port[0], local_port[0]);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
    EXPECT_NE(nullptr, c1);

    const auto& c2 = cm_.FindOrCreateConnection_TCP(remote_addr[1], local_addr[1], remote_port[1], local_port[1]);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
    EXPECT_NE(nullptr, c2);
    EXPECT_EQ(c1, c2);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_TCP_Newclientandserver)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr[2]{MakeAddr("1.1.1.1"), MakeAddr("2.2.2.2")};
    struct in_addr local_addr[2]{MakeAddr("3.3.3.3"), MakeAddr("4.4.4.4")};

    unsigned short remote_port[2] = {1111, 2222};
    unsigned short local_port[2] = {3333, 4444};

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection_TCP(remote_addr[0], local_addr[0], remote_port[0], local_port[0]);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
    EXPECT_NE(nullptr, c1);

    const auto& c2 = cm_.FindOrCreateConnection_TCP(remote_addr[1], local_addr[1], remote_port[1], local_port[1]);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_TCP_NewserverwithdifferentIp_sameclient)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr[2]{MakeAddr("1.1.1.1"), MakeAddr("1.1.1.1")};
    struct in_addr local_addr[2]{MakeAddr("3.3.3.3"), MakeAddr("4.4.4.4")};

    unsigned short remote_port[2] = {1111, 1111};
    unsigned short local_port[2] = {2222, 2222};

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection_TCP(remote_addr[0], local_addr[0], remote_port[0], local_port[0]);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
    EXPECT_NE(nullptr, c1);

    const auto& c2 = cm_.FindOrCreateConnection_TCP(remote_addr[1], local_addr[1], remote_port[1], local_port[1]);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_TCP_NewclientwithdifferentIp_sameserver)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr[2]{MakeAddr("1.1.1.1"), MakeAddr("2.2.2.2")};
    struct in_addr local_addr[2]{MakeAddr("3.3.3.3"), MakeAddr("3.3.3.3")};

    unsigned short remote_port[2] = {1111, 1111};
    unsigned short local_port[2] = {2222, 2222};

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection_TCP(remote_addr[0], local_addr[0], remote_port[0], local_port[0]);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
    EXPECT_NE(nullptr, c1);

    const auto& c2 = cm_.FindOrCreateConnection_TCP(remote_addr[1], local_addr[1], remote_port[1], local_port[1]);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_TCP_Newclientandserver_withdifferentIp)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr[2]{MakeAddr("1.1.1.1"), MakeAddr("2.2.2.2")};
    struct in_addr local_addr[2]{MakeAddr("3.3.3.3"), MakeAddr("4.4.4.4}")};

    unsigned short remote_port[2] = {1111, 1111};
    unsigned short local_port[2] = {2222, 2222};

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection_TCP(remote_addr[0], local_addr[0], remote_port[0], local_port[0]);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
    EXPECT_NE(nullptr, c1);

    const auto& c2 = cm_.FindOrCreateConnection_TCP(remote_addr[1], local_addr[1], remote_port[1], local_port[1]);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_TCP_NewserverwithdifferentPort_sameclient)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr[2]{MakeAddr("1.1.1.1"), MakeAddr("1.1.1.1")};
    struct in_addr local_addr[2]{MakeAddr("3.3.3.3"), MakeAddr("3.3.3.3}")};

    unsigned short remote_port[2] = {1111, 1111};
    unsigned short local_port[2] = {2222, 3333};

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection_TCP(remote_addr[0], local_addr[0], remote_port[0], local_port[0]);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
    EXPECT_NE(nullptr, c1);

    const auto& c2 = cm_.FindOrCreateConnection_TCP(remote_addr[1], local_addr[1], remote_port[1], local_port[1]);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_TCP_Newclientwithdifferentport_sameserver)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr[2]{MakeAddr("1.1.1.1"), MakeAddr("1.1.1.1")};
    struct in_addr local_addr[2]{MakeAddr("3.3.3.3"), MakeAddr("3.3.3.3}")};

    unsigned short remote_port[2] = {1111, 2222};
    unsigned short local_port[2] = {3333, 3333};

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection_TCP(remote_addr[0], local_addr[0], remote_port[0], local_port[0]);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
    EXPECT_NE(nullptr, c1);

    const auto& c2 = cm_.FindOrCreateConnection_TCP(remote_addr[1], local_addr[1], remote_port[1], local_port[1]);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);
}

TEST_F(ConnectionManagerFixture, FindOrCreateConnection_TCP_Newclientandserver_withdifferentPort)
{
    DoIPConnectionManagerTestAccess cm_{*conversation_mgr_, g_config};
    struct in_addr remote_addr[2]{MakeAddr("1.1.1.1"), MakeAddr("1.1.1.1")};
    struct in_addr local_addr[2]{MakeAddr("3.3.3.3"), MakeAddr("3.3.3.3}")};

    unsigned short remote_port[2] = {1111, 2222};
    unsigned short local_port[2] = {3333, 4444};

    EXPECT_EQ(cm_.GetConnections().size(), 0u);
    const auto& c1 = cm_.FindOrCreateConnection_TCP(remote_addr[0], local_addr[0], remote_port[0], local_port[0]);
    EXPECT_EQ(cm_.GetConnections().size(), 1u);
    EXPECT_NE(nullptr, c1);

    const auto& c2 = cm_.FindOrCreateConnection_TCP(remote_addr[1], local_addr[1], remote_port[1], local_port[1]);
    EXPECT_EQ(cm_.GetConnections().size(), 2u);
    EXPECT_NE(nullptr, c2);
    EXPECT_NE(c1, c2);
}
