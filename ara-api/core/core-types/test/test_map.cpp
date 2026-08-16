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

#include "ara/core/map.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <string>

using ::testing::Pair;
using ::testing::Eq;
using ::testing::Ne;
using ::testing::IsEmpty;
using ::testing::UnorderedElementsAre;

TEST(MapTest, TypeIsAvailableAndCompilable)
{
    ara::core::Map<int, int> v1;
    ara::core::Map<int, std::string> v2;

    SUCCEED();
}

TEST(MapTest, GlobalComparisonOperatorsWork)
{
    ara::core::Map<int, std::string> v1;
    ara::core::Map<int, std::string> v2;

    ASSERT_THAT(v1, Eq(v2));

    ara::core::Map<int, std::string> v3{{1, "test"}};

    ASSERT_THAT(v1, Ne(v3));
}

TEST(MapTest, SwapOverloadWorks)
{
    ara::core::Map<int, std::string> v1{{1, "one"}, {2, "two"}};
    ara::core::Map<int, std::string> v2;

    using std::swap;
    swap(v1, v2);

    ASSERT_THAT(v1, IsEmpty());
    ASSERT_THAT(v2, UnorderedElementsAre(Pair(1, "one"), Pair(2, "two")));
}
