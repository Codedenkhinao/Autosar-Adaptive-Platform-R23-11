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

#include "ara/per/test/per_base_test.h"

#include "ara/per/kvstype/kvs_type.h"

#include "ara/per/kvsparser/json_parser.h"

using ara::per::kvstype::KvsType;
using ara::per::kvsparser::checksum_type_t;
using ara::per::kvsparser::CalculateChecksum;

namespace ara
{
namespace per
{
namespace kvsparser
{

/// @brief Test cases for the checksum calculation implementation
struct CalculateChecksumSimpleTest : test::PerBaseTest
{ };

TEST_F(CalculateChecksumSimpleTest, UInts)
{
    KvsType value(1337u);
    value.SetKey("leet");
    const checksum_type_t expected = 3259746850;

    auto actual = CalculateChecksum(value);
    ASSERT_TRUE(actual);
    EXPECT_EQ(actual.Value(), expected);
}

TEST_F(CalculateChecksumSimpleTest, Ints)
{
    KvsType value(1337);
    value.SetKey("leet");
    const checksum_type_t expected = 880201700;

    auto actual = CalculateChecksum(value);
    ASSERT_TRUE(actual);
    EXPECT_EQ(actual.Value(), expected);
}

TEST_F(CalculateChecksumSimpleTest, Floats)
{
    KvsType value(1337.0f);
    value.SetKey("leet");
    const checksum_type_t expected = 2905695929;

    auto actual = CalculateChecksum(value);
    ASSERT_TRUE(actual);
    EXPECT_EQ(actual.Value(), expected);
}

TEST_F(CalculateChecksumSimpleTest, Doubles)
{
    KvsType value(1337.0);
    value.SetKey("leet");
    const checksum_type_t expected = 897940789;

    auto actual = CalculateChecksum(value);
    ASSERT_TRUE(actual);
    EXPECT_EQ(actual.Value(), expected);
}

TEST_F(CalculateChecksumSimpleTest, Strings)
{
    KvsType value("1337");
    value.SetKey("leet");
    const checksum_type_t expected = 3534540079;

    auto actual = CalculateChecksum(value);
    ASSERT_TRUE(actual);
    EXPECT_EQ(actual.Value(), expected);
}

}  // namespace kvsparser
}  // namespace per
}  // namespace ara
