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

#include "dem/types/dtc_status.h"

#include "gtest/gtest.h"

using ara::diag::dem::types::DTCStatus;
using ara::diag::dem::types::DTCStatusBit;

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

TEST(DTCStatusTest, Construct)
{
    // arrange
    DTCStatus empty;
    DTCStatus lowerEnd{0u};
    DTCStatus middle{63u};
    DTCStatus upperEnd{127u};

    // assert
    SUCCEED();
}

TEST(DTCStatusTest, CorrectlyDefaultInitialized)
{
    // arrange
    DTCStatus empty;
    uint8_t expected = 80u;

    // act
    uint8_t actual = empty.Get();

    // assert
    ASSERT_EQ(actual, expected);
}

TEST(DTCStatusTest, CorrectlyCustomInitialized)
{
    // arrange
    uint8_t expected = 63u;
    DTCStatus middle{expected};

    // act
    uint8_t actual = middle.Get();

    // assert
    ASSERT_EQ(actual, expected);
}

TEST(DTCStatusTest, GetTNCLSLCFromDefaultInitialized)
{
    // arrange
    DTCStatus empty;
    bool expected = true;

    // act
    uint8_t actual = empty.Get(DTCStatusBit::kTestNotCompletedSinceLastClear);

    // assert
    ASSERT_EQ(actual, expected);
}

TEST(DTCStatusTest, GetTFFromDefaultInitialized)
{
    // arrange
    DTCStatus empty;
    bool expected = false;

    // act
    uint8_t actual = empty.Get(DTCStatusBit::kTestFailed);

    // assert
    ASSERT_EQ(actual, expected);
}

TEST(DTCStatusTest, SetTFForDefaultInitialized)
{
    // arrange
    DTCStatus empty;
    uint8_t expected = 81u;

    // act
    empty.Set(DTCStatusBit::kTestFailed);

    // assert
    uint8_t actual = empty.Get();
    ASSERT_EQ(actual, expected);
}

TEST(DTCStatusTest, ResetTNCLSLCForDefaultInitialized)
{
    // arrange
    DTCStatus empty;
    uint8_t expected = 64u;

    // act
    empty.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);

    // assert
    uint8_t actual = empty.Get();
    ASSERT_EQ(actual, expected);
}

TEST(DTCStatusTest, Clear)
{
    // arrange
    DTCStatus middle{63u};
    uint8_t expected = 80u;

    // act
    middle.Clear();

    // assert
    uint8_t actual = middle.Get();
    ASSERT_EQ(actual, expected);
}

TEST(DTCStatusTest, DTCStatusEqualsOther)
{
    // arrange
    DTCStatus lhs;
    DTCStatus rhs{80};
    bool expected = true;

    // act
    bool actual = (lhs == rhs);

    // assert
    ASSERT_EQ(actual, expected);
}

TEST(DTCStatusTest, DTCStatusDoesNotEqualOther)
{
    // arrange
    DTCStatus lhs;
    DTCStatus rhs{111};
    bool expected = false;

    // act
    bool actual = (lhs == rhs);

    // assert
    ASSERT_EQ(actual, expected);
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
