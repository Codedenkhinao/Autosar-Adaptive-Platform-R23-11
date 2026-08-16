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

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include <chrono>
#include <iostream>
#include <thread>

#include "find_service.h"

namespace ara
{
namespace ucm
{
namespace vpkgmgr
{

using ::testing::Eq;
using ::testing::Ne;
using ::testing::StrEq;

class VpmTest : public ::testing::Test
{
public:
    VpmTest()
    { }

    void SetUp()
    { }

    void TearDown()
    { }
};
/// TODO: re-write the tests when connection with more than 1 subordinate will be established
TEST_F(VpmTest, InitiallyNoSubordinateIsAvailable)
{
    // To be elaborated when connection with more than one subordinate is implemented
}

TEST_F(VpmTest, CannotFindInvalidSubordinate)
{
    // To be elaborated when connection with more than one subordinate is implemented
}

TEST_F(VpmTest, NameOfSubordinateIsCorrect)
{
    // To be elaborated when connection with more than one subordinate is implemented
}

}  // namespace vpkgmgr
}  //  namespace ucm
}  //  namespace ara
