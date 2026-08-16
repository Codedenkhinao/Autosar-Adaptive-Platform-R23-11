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

#include <cstdarg>
#include <memory>
using std::make_unique;
#include <string>
using namespace std::string_literals;

#include "ara/core/optional.h"
#include "diag_base_test.h"

#include "gtest/gtest.h"

#include "service/processors/0x27_security_access_config.h"
using ara::diag::dcm::service::SecurityAccessConfig;
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

static const auto& g_startConfig = "{\n";
static const auto& g_endConfig = "}\n";
static const auto& g_sidConfig = R"..(  "SID": 39,
  "class": "builtin_SecurityAccess",
  "allowedSessions": [ 2, 3 ])..";
static const auto& g_commonConfig = R"..(  "keySize": 6,
  "numFailedSecurityAccess": 3,
  "securityDelayTime": 60,
  "seedSize": 4)..";
static const auto& g_startInstances = R"..(  "instances": [
)..";
static const auto& g_endInstances = "  ]";
static const auto& g_errorInstance1_noKeySize = R"..(    {
      "instanceId": 11,
      "requestSeedId": 1,
      "securityLevel": {
        "numFailedSecurityAccess": 3,
        "securityDelayTime": 60,
        "seedSize": 4,
        "staticSeed": false
      }
    }
)..";
static const auto& g_errorInstance1_noAttCntlimit = R"..(    {
      "instanceId": 11,
      "requestSeedId": 1,
      "securityLevel": {
        "keySize": 6,
        "securityDelayTime": 60,
        "seedSize": 4,
        "staticSeed": false
      }
    }
)..";
static const auto& g_errorInstance1_noDelayTime = R"..(    {
      "instanceId": 11,
      "requestSeedId": 1,
      "securityLevel": {
        "keySize": 6,
        "numFailedSecurityAccess": 3,
        "seedSize": 4,
        "staticSeed": false
      }
    }
)..";
static const auto& g_errorInstance1_noSeedSize = R"..(    {
      "instanceId": 11,
      "requestSeedId": 1,
      "securityLevel": {
        "keySize": 6,
        "numFailedSecurityAccess": 3,
        "securityDelayTime": 60,
        "staticSeed": false
      }
    }
)..";
static const auto& g_fullInstance1 = R"..(    {
      "instanceId": 11,
      "requestSeedId": 1,
      "securityLevel": {
        "keySize": 6,
        "numFailedSecurityAccess": 3,
        "securityDelayTime": 60,
        "seedSize": 4,
        "staticSeed": false
      }
    }
)..";
static const auto& g_minInstance1 = R"..(    {
      "instanceId": 11,
      "requestSeedId": 1
    }
)..";
static const auto& g_minInstance2 = R"..(    {
      "instanceId": 12,
      "requestSeedId": 3,
      "securityLevel": {
        "staticSeed": true
      }
    }
)..";
static const auto& g_minInstance3 = R"..(    {
      "instanceId": 13,
      "requestSeedId": 5,
      "securityLevel": {
        "accessDataRecordSize": 16
      }
    }
)..";

static auto ToPropertyTree(ara::core::Optional<const char*> commonAttributes = {}, unsigned count = 0, ...)
{
    auto fullConfig = make_unique<std::string>(g_startConfig);
    fullConfig->append(g_sidConfig);
    if (commonAttributes)
        fullConfig->append(",\n"s).append(*commonAttributes);
    if (count != 0)
        fullConfig->append(",\n"s).append(g_startInstances);
    va_list args;
    va_start(args, count);
    for (unsigned i = 0; i < count; i++) {
        if (i != 0)
            fullConfig->append(",\n"s);
        fullConfig->append(va_arg(args, char*));
    }
    va_end(args);
    if (count != 0)
        fullConfig->append(g_endInstances);
    fullConfig->append("\n").append(g_endConfig);

    return StringToPropertyTree(*fullConfig);
}

struct SecurityAccessConfigTest : ara::diag::internal::test::DiagBaseTest
{ };

TEST_F(SecurityAccessConfigTest, NoSubFunctions)
{
    SecurityAccessConfig config{};
    const auto ptree = ToPropertyTree();
    EXPECT_NO_THROW({
        SecurityAccessConfig cfg(ptree);
        config = cfg;
    });

    for (unsigned i = 0; i != 0x7F; i++) {
        EXPECT_FALSE(config.IsSubFunctionSupported(i));
    }
}

TEST_F(SecurityAccessConfigTest, NoKeySize)
{
    const auto ptree = ToPropertyTree({}, 1, g_errorInstance1_noKeySize);
    EXPECT_ANY_THROW({ SecurityAccessConfig cfg(ptree); });
}

TEST_F(SecurityAccessConfigTest, NoAttCntLimit)
{
    const auto ptree = ToPropertyTree({}, 1, g_errorInstance1_noAttCntlimit);
    EXPECT_ANY_THROW({ SecurityAccessConfig cfg(ptree); });
}

TEST_F(SecurityAccessConfigTest, NoDelayTime)
{
    const auto ptree = ToPropertyTree({}, 1, g_errorInstance1_noDelayTime);
    EXPECT_ANY_THROW({ SecurityAccessConfig cfg(ptree); });
}

TEST_F(SecurityAccessConfigTest, NoSeedSize)
{
    const auto ptree = ToPropertyTree({}, 1, g_errorInstance1_noSeedSize);
    EXPECT_ANY_THROW({ SecurityAccessConfig cfg(ptree); });
}

TEST_F(SecurityAccessConfigTest, SubFunction1)
{
    SecurityAccessConfig config{};
    const auto ptree = ToPropertyTree({}, 1, g_fullInstance1);
    EXPECT_NO_THROW({
        SecurityAccessConfig cfg(ptree);
        config = cfg;
    });

    EXPECT_FALSE(config.IsSubFunctionSupported(0));
    EXPECT_TRUE(config.IsSubFunctionSupported(1));
    EXPECT_TRUE(config.IsSubFunctionSupported(2));
    for (unsigned i = 3; i != 0x7F; i++) {
        EXPECT_FALSE(config.IsSubFunctionSupported(i));
    }
    auto subf1 = config.GetConfigFor(1);
    auto subf2 = config.GetConfigFor(2);
    EXPECT_EQ(subf1->get().accessDataRecordSize.value(), 0u);
    EXPECT_EQ(subf1->get().keySize.value(), 6u);
    EXPECT_EQ(subf1->get().numFailedSecurityAccess.value(), 3u);
    EXPECT_EQ(subf1->get().securityDelayTime.value(), 60u);
    EXPECT_EQ(subf1->get().seedSize.value(), 4u);
    EXPECT_EQ(subf1->get().useStaticSeed.value(), false);
    EXPECT_EQ(subf1->get(), subf2->get());
}

TEST_F(SecurityAccessConfigTest, MinSubFunction1)
{
    SecurityAccessConfig configFull{};
    SecurityAccessConfig configMin{};
    const auto ptreeFull = ToPropertyTree({}, 1, g_fullInstance1);
    EXPECT_NO_THROW({
        SecurityAccessConfig cfg(ptreeFull);
        configFull = cfg;
    });
    const auto ptreeMin = ToPropertyTree(g_commonConfig, 1, g_minInstance1);
    EXPECT_NO_THROW({
        SecurityAccessConfig cfg(ptreeMin);
        configMin = cfg;
    });

    EXPECT_FALSE(configMin.IsSubFunctionSupported(0));
    EXPECT_TRUE(configMin.IsSubFunctionSupported(1));
    EXPECT_TRUE(configMin.IsSubFunctionSupported(2));
    for (unsigned i = 3; i != 0x7F; i++) {
        EXPECT_FALSE(configMin.IsSubFunctionSupported(i));
    }
    EXPECT_EQ(configMin.GetConfigFor(1)->get(), configFull.GetConfigFor(1)->get());
    EXPECT_EQ(configMin.GetConfigFor(2)->get(), configFull.GetConfigFor(2)->get());
}

TEST_F(SecurityAccessConfigTest, MinSubFunction2)
{
    SecurityAccessConfig config{};
    const auto ptree = ToPropertyTree(g_commonConfig, 1, g_minInstance2);
    EXPECT_NO_THROW({
        SecurityAccessConfig cfg(ptree);
        config = cfg;
    });

    for (unsigned i = 0; i != 3; i++) {
        EXPECT_FALSE(config.IsSubFunctionSupported(i));
    }
    EXPECT_TRUE(config.IsSubFunctionSupported(3));
    EXPECT_TRUE(config.IsSubFunctionSupported(4));
    for (unsigned i = 5; i != 0x7F; i++) {
        EXPECT_FALSE(config.IsSubFunctionSupported(i));
    }
    auto subf3 = config.GetConfigFor(3);
    auto subf4 = config.GetConfigFor(4);
    EXPECT_EQ(subf3->get().accessDataRecordSize.value(), 0u);
    EXPECT_EQ(subf3->get().keySize.value(), 6u);
    EXPECT_EQ(subf3->get().numFailedSecurityAccess.value(), 3u);
    EXPECT_EQ(subf3->get().securityDelayTime.value(), 60u);
    EXPECT_EQ(subf3->get().seedSize.value(), 4u);
    EXPECT_EQ(subf3->get().useStaticSeed.value(), true);
    EXPECT_EQ(subf3->get(), subf4->get());
}

TEST_F(SecurityAccessConfigTest, MinSubFunction3)
{
    SecurityAccessConfig config{};
    const auto ptree = ToPropertyTree(g_commonConfig, 1, g_minInstance3);
    EXPECT_NO_THROW({
        SecurityAccessConfig cfg(ptree);
        config = cfg;
    });

    for (unsigned i = 0; i != 5; i++) {
        EXPECT_FALSE(config.IsSubFunctionSupported(i));
    }
    EXPECT_TRUE(config.IsSubFunctionSupported(5));
    EXPECT_TRUE(config.IsSubFunctionSupported(6));
    for (unsigned i = 7; i != 0x7F; i++) {
        EXPECT_FALSE(config.IsSubFunctionSupported(i));
    }
    auto subf5 = config.GetConfigFor(5);
    auto subf6 = config.GetConfigFor(6);
    EXPECT_EQ(subf5->get().accessDataRecordSize.value(), 16u);
    EXPECT_EQ(subf5->get().keySize.value(), 6u);
    EXPECT_EQ(subf5->get().numFailedSecurityAccess.value(), 3u);
    EXPECT_EQ(subf5->get().securityDelayTime.value(), 60u);
    EXPECT_EQ(subf5->get().seedSize.value(), 4u);
    EXPECT_EQ(subf5->get().useStaticSeed.value(), false);
    EXPECT_EQ(subf5->get(), subf6->get());
}
