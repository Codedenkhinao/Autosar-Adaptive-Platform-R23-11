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

#include "ara/core/utility.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <type_traits>
#include <new>

using ara::core::Byte;

using ::testing::Eq;
using ::testing::Ne;

TEST(ByteTest, StaticTypeProperties)
{
    // "is not an integral type"
    EXPECT_FALSE(std::is_integral<Byte>::value);

    // "is not a character type"
    constexpr bool isChar = std::is_same<Byte, char>::value;
    EXPECT_FALSE(isChar);
    constexpr bool isSignedChar = std::is_same<Byte, signed char>::value;
    EXPECT_FALSE(isSignedChar);
    constexpr bool isUnsignedChar = std::is_same<Byte, unsigned char>::value;
    EXPECT_FALSE(isUnsignedChar);
    constexpr bool isWchar = std::is_same<Byte, wchar_t>::value;
    EXPECT_FALSE(isWchar);
#ifdef __cpp_unicode_characters
    constexpr bool isChar32 = std::is_same<Byte, char32_t>::value;
    EXPECT_FALSE(isChar32);
    constexpr bool isChar16 = std::is_same<Byte, char16_t>::value;
    EXPECT_FALSE(isChar16);
#endif
#ifdef __cpp_char8_t
    constexpr bool isChar8 = std::is_same<Byte, char8_t>::value;
    EXPECT_FALSE(isChar8);
#endif

    // "not implicitly convertible from any other type, including unsigned char"
    constexpr bool isConvertibleFromChar = std::is_convertible<char, Byte>::value;
    EXPECT_FALSE(isConvertibleFromChar);
    constexpr bool isConvertibleFromUnsignedChar = std::is_convertible<unsigned char, Byte>::value;
    EXPECT_FALSE(isConvertibleFromUnsignedChar);
    constexpr bool isConvertibleFromSignedChar = std::is_convertible<signed char, Byte>::value;
    EXPECT_FALSE(isConvertibleFromSignedChar);
    constexpr bool isConvertibleFromInt = std::is_convertible<int, Byte>::value;
    EXPECT_FALSE(isConvertibleFromInt);
    constexpr bool isConvertibleFromUnsignedInt = std::is_convertible<unsigned, Byte>::value;
    EXPECT_FALSE(isConvertibleFromUnsignedInt);

    // TODO: not yet in the spec: triviality:
    //       (triviality is not really a requirement, though - only a strong recommendation)
    EXPECT_TRUE(std::is_trivial<Byte>::value);
    EXPECT_TRUE(std::is_trivially_default_constructible<Byte>::value);
    EXPECT_TRUE(std::is_trivially_copy_constructible<Byte>::value);
    EXPECT_TRUE(std::is_trivially_move_constructible<Byte>::value);
    EXPECT_TRUE(std::is_trivially_copy_assignable<Byte>::value);
    EXPECT_TRUE(std::is_trivially_move_assignable<Byte>::value);

    EXPECT_TRUE(std::is_trivially_copyable<Byte>::value);  // with memcpy() etc.
    EXPECT_TRUE(std::is_standard_layout<Byte>::value);  // fully compatible with C

    // TODO: not yet in the spec: nothrow:
    EXPECT_TRUE(std::is_nothrow_default_constructible<Byte>::value);
    EXPECT_TRUE(std::is_nothrow_copy_constructible<Byte>::value);
    EXPECT_TRUE(std::is_nothrow_move_constructible<Byte>::value);
    EXPECT_TRUE(std::is_nothrow_copy_assignable<Byte>::value);
    EXPECT_TRUE(std::is_nothrow_move_assignable<Byte>::value);
    EXPECT_TRUE(std::is_nothrow_destructible<Byte>::value);
#if __cplusplus >= 201703L
    EXPECT_TRUE(std::is_nothrow_swappable<Byte>::value);
#endif

    // "destructor is trivial"
    EXPECT_TRUE(std::is_trivially_destructible<Byte>::value);

    // "is not implicitly convertible to any other type, including bool"
    // Obviously, we cannot check this for "any" type, so we only check for some obvious candidates.
    constexpr bool isConvertibleToBool = std::is_convertible<Byte, bool>::value;
    EXPECT_FALSE(isConvertibleToBool);
    constexpr bool isConvertibleToChar = std::is_convertible<Byte, char>::value;
    EXPECT_FALSE(isConvertibleToChar);
    constexpr bool isConvertibleToUnsignedChar = std::is_convertible<Byte, unsigned char>::value;
    EXPECT_FALSE(isConvertibleToUnsignedChar);
    constexpr bool isConvertibleToSignedChar = std::is_convertible<Byte, signed char>::value;
    EXPECT_FALSE(isConvertibleToSignedChar);
    constexpr bool isConvertibleToInt = std::is_convertible<Byte, int>::value;
    EXPECT_FALSE(isConvertibleToInt);
    constexpr bool isConvertibleToUnsignedInt = std::is_convertible<Byte, unsigned>::value;
    EXPECT_FALSE(isConvertibleToUnsignedInt);

    // "size of an instance shall be 1"
    EXPECT_TRUE(sizeof(Byte) == 1);
}

TEST(ByteTest, ConversionToUnsignedChar)
{
    constexpr Byte b{42};

    // Assignment to unsigned char via static_cast<> shall be possible:
    constexpr unsigned char ch = static_cast<unsigned char>(b);
    EXPECT_THAT(ch, Eq(42));
}

TEST(ByteTest, BraceInitialize_HasValue)
{
    constexpr Byte b{};
    EXPECT_THAT(static_cast<unsigned char>(b), Eq(0));

    constexpr Byte b0{0};
    EXPECT_THAT(static_cast<unsigned char>(b0), Eq(0));

    constexpr Byte b1{1};
    EXPECT_THAT(static_cast<unsigned char>(b1), Eq(1));

    constexpr Byte b255{255};
    EXPECT_THAT(static_cast<unsigned char>(b255), Eq(255));
}

TEST(ByteTest, DefaultConstruction_HasIndeterminateValue)
{
    unsigned char buf = 0x55;
    Byte* b = new (&buf) Byte;
    static_cast<void>(b);
    // "default constructed instance shall have indeterminate value"
    EXPECT_THAT(buf, Eq(0x55));
}

// TODO: not yet in the spec
TEST(ByteTest, ValueInitialization_IsZero)
{
    unsigned char buf = 0x55;
    Byte* b = new (&buf) Byte();
    static_cast<void>(b);
    EXPECT_THAT(buf, Eq(0));
}

// Return a temporary Byte instance, i.e. an rvalue
constexpr static Byte getByte() noexcept
{
    return Byte{1};
}

// TODO: not yet in the spec
TEST(ByteTest, Assignment)
{
    Byte b1{0x7f};
    Byte b2{0x01};

    b1 = b2;
    EXPECT_THAT(b1, Eq(b2));
    EXPECT_THAT(b1, Eq(Byte{0x01}));
}

TEST(ByteTest, Comparison)
{
    constexpr Byte b1{0};
    constexpr Byte b2{1};
    constexpr Byte b3{1};
    constexpr Byte b4{255};
    constexpr Byte b5{255};

    EXPECT_THAT(b1, Ne(b2));
    EXPECT_THAT(b1, Ne(b4));

    EXPECT_THAT(b2, Ne(b1));
    EXPECT_THAT(b2, Eq(b2));
    EXPECT_THAT(b2, Eq(b3));
    EXPECT_THAT(b2, Ne(b4));

    EXPECT_THAT(b4, Eq(b5));
}

// This use case is taken from p0298r3
TEST(ByteTest, CompareWithZero)
{
    constexpr Byte b1{0};
    constexpr Byte b2{1};

    constexpr Byte zero_Byte{0};
    constexpr bool b1EqualToZero = (b1 == zero_Byte);
    constexpr bool b2EqualToZero = (b2 == zero_Byte);
    EXPECT_TRUE(b1EqualToZero);
    EXPECT_FALSE(b2EqualToZero);
}
