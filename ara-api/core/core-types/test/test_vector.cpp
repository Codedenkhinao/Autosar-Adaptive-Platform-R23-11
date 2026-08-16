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

#include "ara/core/vector.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <string>

using ::testing::Eq;
using ::testing::Ne;
using ::testing::ElementsAre;

TEST(VectorTest, TypeIsAvailableAndCompilable)
{
    ara::core::Vector<int> v1;
    ara::core::Vector<std::string> v2;

    SUCCEED();
}

TEST(VectorTest, GlobalComparisonOperatorsWork)
{
    ara::core::Vector<int> v1;
    ara::core::Vector<int> v2;

    ASSERT_THAT(v1, Eq(v2));

    ara::core::Vector<int> v3{1, 2, 3};

    ASSERT_THAT(v1, Ne(v3));
}

TEST(VectorTest, SwapOverloadWorks)
{
    ara::core::Vector<int> v1{1, 2, 3};
    ara::core::Vector<int> v2{4, 5, 6};

    using std::swap;
    swap(v1, v2);

    ASSERT_THAT(v1, ElementsAre(4, 5, 6));
    ASSERT_THAT(v2, ElementsAre(1, 2, 3));
}
