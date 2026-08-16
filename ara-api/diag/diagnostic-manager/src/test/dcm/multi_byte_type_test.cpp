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

#include "common/multi_byte_type.h"

namespace ara
{
namespace diag
{

// TODO(x): Rework this into a type-parameterized test

template <typename testType>
struct MultiByteTypeTest : ara::diag::internal::test::DiagBaseTest
{
public:
    virtual ~MultiByteTypeTest() = default;
};

TYPED_TEST_CASE_P(MultiByteTypeTest);

TYPED_TEST_P(MultiByteTypeTest, GetBytes)
{
    const uint32_t test_value_full{0xDEADBEEF};
    TypeParam test_value{static_cast<TypeParam>(test_value_full)};

    TypeParam type{test_value};
    EXPECT_NE(type, static_cast<TypeParam>(0));

    uint8_t result{0xFF};
    size_t i;
    for (i = 0; i < sizeof(TypeParam); ++i) {
        EXPECT_NO_THROW(result = GetByte(type, i));
        uint8_t expectedValue(test_value >> (i * 8));
        EXPECT_EQ(result, expectedValue);
    }
    EXPECT_THROW(GetByte(type, i), std::out_of_range);
}

TYPED_TEST_P(MultiByteTypeTest, SetBytes_Individual)
{
    const uint32_t test_value_full{0xDEADBEEF};
    TypeParam test_value{static_cast<TypeParam>(test_value_full)};

    size_t i;
    for (i = 0; i < sizeof(TypeParam); ++i) {
        TypeParam type{0};
        EXPECT_EQ(type, static_cast<TypeParam>(0));

        uint8_t byte_value{static_cast<uint8_t>(test_value >> (i * 8))};
        uint64_t expected_value{0xFFu};
        expected_value <<= i * 8;
        expected_value &= test_value;

        EXPECT_NO_THROW(SetByte(type, byte_value, i));
        EXPECT_EQ(type, static_cast<TypeParam>(expected_value)) << "byte_offset: " << i;
    }
    TypeParam type;
    EXPECT_THROW(SetByte(type, 0, i), std::out_of_range);
}

REGISTER_TYPED_TEST_CASE_P(MultiByteTypeTest, GetBytes, SetBytes_Individual);

typedef ::testing::Types<uint8_t, uint16_t, uint32_t, uint64_t, int8_t, int16_t, int32_t, int64_t> TestTypes;
INSTANTIATE_TYPED_TEST_CASE_P(My, MultiByteTypeTest, TestTypes);

} /* namespace diag */
} /* namespace ara */
