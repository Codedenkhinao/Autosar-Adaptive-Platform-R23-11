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

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "common/service_processor_session_support.h"
using ara::diag::ServiceProcessorSessionSupport;
#include "dcm/conversation/conversation.h"
#include "uds/session_type.h"
using ara::diag::uds::SessionType;

struct ServiceProcessorSessionSupportFixture : ara::diag::internal::test::DiagBaseTest
{
    ServiceProcessorSessionSupport session_support_;

    ServiceProcessorSessionSupportFixture() = default;
};

static boost::property_tree::ptree g_noConfig{};
static boost::property_tree::ptree g_emptyConfig{StringToPropertyTree(R"..({ "allowedSessions": [] })..")};
static boost::property_tree::ptree g_fullConfig{StringToPropertyTree(R"..({ "allowedSessions": [1, 2, 3] })..")};
static boost::property_tree::ptree g_fullConfigSubF{StringToPropertyTree(R"..({
    "allowedSessions": [1, 2, 3],
    "subFunctions": [
      {"id": 1},
      {"id": 2, "allowedSessions": [] },
      {"id": 42, "allowedSessions": [3] }
    ]
})..")};

TEST_F(ServiceProcessorSessionSupportFixture, ParseConfig_NoConfig)
{
    EXPECT_NO_THROW(session_support_.ParseConfig(g_noConfig, "ServiceProcessorSessionSupportFixture"));
}

TEST_F(ServiceProcessorSessionSupportFixture, ParseConfig_EmptyConfig)
{
    EXPECT_NO_THROW(session_support_.ParseConfig(g_emptyConfig, "ServiceProcessorSessionSupportFixture"));
}

TEST_F(ServiceProcessorSessionSupportFixture, ParseConfig_FullConfig)
{
    EXPECT_NO_THROW(session_support_.ParseConfig(g_fullConfig, "ServiceProcessorSessionSupportFixture"));
}

TEST_F(ServiceProcessorSessionSupportFixture, ParseConfig_FullConfigWithSubFunctions)
{
    EXPECT_NO_THROW(session_support_.ParseConfig(g_fullConfigSubF, "ServiceProcessorSessionSupportFixture"));
}

TEST_F(ServiceProcessorSessionSupportFixture, IsServiceSupported_NoConfig)
{
    EXPECT_NO_THROW(session_support_.ParseConfig(g_noConfig, "ServiceProcessorSessionSupportFixture"));

    EXPECT_TRUE(session_support_.IsServiceSupportedInActiveSession(SessionType::kDefault));
    EXPECT_TRUE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kDefault, 42));

    EXPECT_TRUE(session_support_.IsServiceSupportedInActiveSession(SessionType::kExtendedDiagnostic));
    EXPECT_TRUE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kExtendedDiagnostic, 42));
}

TEST_F(ServiceProcessorSessionSupportFixture, IsServiceSupported_EmptyConfig)
{
    EXPECT_NO_THROW(session_support_.ParseConfig(g_emptyConfig, "ServiceProcessorSessionSupportFixture"));

    EXPECT_FALSE(session_support_.IsServiceSupportedInActiveSession(SessionType::kDefault));
    EXPECT_FALSE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kDefault, 42));

    EXPECT_FALSE(session_support_.IsServiceSupportedInActiveSession(SessionType::kExtendedDiagnostic));
    EXPECT_FALSE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kExtendedDiagnostic, 42));
}

TEST_F(ServiceProcessorSessionSupportFixture, IsServiceSupported_FullConfig)
{
    EXPECT_NO_THROW(session_support_.ParseConfig(g_fullConfig, "ServiceProcessorSessionSupportFixture"));

    EXPECT_TRUE(session_support_.IsServiceSupportedInActiveSession(SessionType::kDefault));
    EXPECT_TRUE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kDefault, 42));

    EXPECT_TRUE(session_support_.IsServiceSupportedInActiveSession(SessionType::kExtendedDiagnostic));
    EXPECT_TRUE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kExtendedDiagnostic, 42));
}

TEST_F(ServiceProcessorSessionSupportFixture, IsServiceSupported_FullConfigWithSubFunctions)
{
    EXPECT_NO_THROW(session_support_.ParseConfig(g_fullConfigSubF, "ServiceProcessorSessionSupportFixture"));

    EXPECT_TRUE(session_support_.IsServiceSupportedInActiveSession(SessionType::kDefault));
    EXPECT_TRUE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kDefault, 1));
    EXPECT_FALSE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kDefault, 2));
    EXPECT_FALSE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kDefault, 42));

    EXPECT_TRUE(session_support_.IsServiceSupportedInActiveSession(SessionType::kExtendedDiagnostic));
    EXPECT_TRUE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kExtendedDiagnostic, 1));
    EXPECT_FALSE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kExtendedDiagnostic, 2));
    EXPECT_TRUE(session_support_.IsServiceSubfunctionSupportedInActiveSession(SessionType::kExtendedDiagnostic, 42));
}
