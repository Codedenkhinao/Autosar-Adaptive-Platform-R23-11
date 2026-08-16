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

#include "ara/core/instance_specifier.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

using ::testing::Eq;
using ::testing::Ne;
using ::testing::Lt;
using ::testing::Not;

TEST(InstanceSpecifierTest, Constructor_StringView_Success)
{
    ara::core::InstanceSpecifier is("executable/swc/port");

    SUCCEED();
}

TEST(InstanceSpecifierTest, Factory_Validation)
{
    // OK
    ara::core::Result<ara::core::InstanceSpecifier> res1 = ara::core::InstanceSpecifier::Create("executable/swc/port");
    EXPECT_THAT(res1.HasValue(), true);
    ara::core::InstanceSpecifier const& is1 = res1.Value();
    EXPECT_THAT(is1.ToString(), Eq("executable/swc/port"));

    // OK
    auto res2 = ara::core::InstanceSpecifier::Create("executable/cluster1/cluster2/swc/port");
    EXPECT_THAT(res2.HasValue(), true);

    // Invalid character
    auto res3 = ara::core::InstanceSpecifier::Create("executable/s%%c/port");
    EXPECT_TRUE(res3.CheckError(ara::core::CoreErrc::kInvalidMetaModelShortname));

    // Invalid start character for an identifier fragment
    auto res4 = ara::core::InstanceSpecifier::Create("_executable/swc/port");
    EXPECT_TRUE(res4.CheckError(ara::core::CoreErrc::kInvalidMetaModelShortname));

    // Invalid leading '/' (i.e. empty fragment at the start)
    auto res5 = ara::core::InstanceSpecifier::Create("/executable/swc/port");
    EXPECT_TRUE(res5.CheckError(ara::core::CoreErrc::kInvalidMetaModelPath));

    // Superfluous trailing '/' (i.e. empty fragment at the end)
    auto res6 = ara::core::InstanceSpecifier::Create("executable/swc/port/");
    EXPECT_TRUE(res6.CheckError(ara::core::CoreErrc::kInvalidMetaModelPath));

    // Empty fragment in the middle
    auto res7 = ara::core::InstanceSpecifier::Create("executable/swc//port");
    EXPECT_TRUE(res7.CheckError(ara::core::CoreErrc::kInvalidMetaModelPath));

    // element with whitespace
    auto res8 = ara::core::InstanceSpecifier::Create("executable/s c/port");
    EXPECT_TRUE(res8.CheckError(ara::core::CoreErrc::kInvalidMetaModelShortname));

    // Path with a whitespace-only element
    auto res9 = ara::core::InstanceSpecifier::Create("executable/  /port");
    EXPECT_TRUE(res9.CheckError(ara::core::CoreErrc::kInvalidMetaModelShortname));

    // Path with only whitespace
    auto res10 = ara::core::InstanceSpecifier::Create("  ");
    EXPECT_TRUE(res10.CheckError(ara::core::CoreErrc::kInvalidMetaModelShortname));

    // Empty path
    auto res11 = ara::core::InstanceSpecifier::Create("");
    EXPECT_TRUE(res11.CheckError(ara::core::CoreErrc::kInvalidMetaModelPath));
}

TEST(InstanceSpecifierTest, ToString)
{
    ara::core::InstanceSpecifier const is("executable/swc/port");

    ASSERT_THAT(is.ToString(), Eq("executable/swc/port"));
}

TEST(InstanceSpecifierTest, EqualityComparisonOperator_OtherInstanceSpecifier)
{
    ara::core::InstanceSpecifier const is1("executable/swc/port");
    ara::core::InstanceSpecifier const is2("executable/swc/port");
    ara::core::InstanceSpecifier const is3("another_executable/swc/path");

    ASSERT_THAT(is1, Eq(is2));
    ASSERT_THAT(is1, Ne(is3));
}

TEST(InstanceSpecifierTest, EqualityComparisonOperator_StringView)
{
    ara::core::InstanceSpecifier const is("executable/swc/port");

    ASSERT_THAT(is, Eq("executable/swc/port"));
    ASSERT_THAT(is, Ne("another_executable/swc/port"));
}

TEST(InstanceSpecifierTest, GlobalEqualityComparisonOperator_StringView)
{
    ara::core::InstanceSpecifier const is("executable/swc/port");

    ASSERT_THAT("executable/swc/port", Eq(is));
    ASSERT_THAT("another_executable/swc/port", Ne(is));
}

TEST(InstanceSpecifierTest, OrderingComparisonOperator_OtherInstanceSpecifier)
{
    ara::core::InstanceSpecifier const is1("abc/swc/port");
    ara::core::InstanceSpecifier const is2("aca/swc/port");
    ara::core::InstanceSpecifier const is3("adc/swc/port");

    ASSERT_THAT(is1, Lt(is2));
    ASSERT_THAT(is1, Lt(is3));
    ASSERT_THAT(is2, Lt(is3));
    ASSERT_THAT(is2, Not(Lt(is1)));
}
