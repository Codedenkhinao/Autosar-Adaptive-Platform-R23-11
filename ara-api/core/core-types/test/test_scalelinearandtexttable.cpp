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

#include "ara/core/scale_linear_and_texttable.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <type_traits>
#include <utility>
#include <new>
#include <map>
#include <unordered_map>
#include <cstdint>

using ::testing::Eq;
using ::testing::Ne;

enum class MyEnum : std::uint32_t
{
    kValue1 = 1,
    kValue2 = 2,
};

//*/
using Type = ara::core::ScaleLinearAndTexttable<MyEnum>;
/*/
// With C++17, we'd like to just use the enum directly:
using Type = MyEnum;
//*/

TEST(ScaleLinearAndTexttableTest, StaticTypeProperties)
{
    EXPECT_TRUE(std::is_trivial<Type>::value);
    EXPECT_TRUE(std::is_trivially_default_constructible<Type>::value);
    EXPECT_TRUE(std::is_trivially_copy_constructible<Type>::value);
    EXPECT_TRUE(std::is_trivially_move_constructible<Type>::value);
    EXPECT_TRUE(std::is_trivially_copy_assignable<Type>::value);
    EXPECT_TRUE(std::is_trivially_move_assignable<Type>::value);
    EXPECT_TRUE(std::is_trivially_destructible<Type>::value);
    EXPECT_TRUE(std::is_trivially_copyable<Type>::value);
    EXPECT_TRUE(std::is_standard_layout<Type>::value);

    EXPECT_TRUE(std::is_nothrow_default_constructible<Type>::value);
    EXPECT_TRUE(std::is_nothrow_copy_constructible<Type>::value);
    EXPECT_TRUE(std::is_nothrow_move_constructible<Type>::value);
    EXPECT_TRUE(std::is_nothrow_copy_assignable<Type>::value);
    EXPECT_TRUE(std::is_nothrow_move_assignable<Type>::value);
    EXPECT_TRUE(std::is_nothrow_destructible<Type>::value);
#if __cplusplus >= 201703L
    EXPECT_TRUE(std::is_nothrow_swappable<Type>::value);
#endif
}

TEST(ScaleLinearAndTexttableTest, ConversionToUnderlyingType)
{
    constexpr Type t{MyEnum::kValue2};

    constexpr std::uint32_t val = static_cast<std::uint32_t>(t);
    EXPECT_THAT(val, Eq(2));
}

TEST(ScaleLinearAndTexttableTest, BraceInitialize_HasValue)
{
    constexpr Type t1{};
    EXPECT_THAT(static_cast<std::uint32_t>(t1), Eq(0));

    constexpr Type t2 = {};
    EXPECT_THAT(static_cast<std::uint32_t>(t2), Eq(0));

    constexpr Type t3{MyEnum::kValue1};
    EXPECT_THAT(static_cast<std::uint32_t>(t3), Eq(1));

    constexpr Type t4(MyEnum::kValue1);
    EXPECT_THAT(static_cast<std::uint32_t>(t4), Eq(1));

    constexpr Type t5 = MyEnum::kValue1;
    EXPECT_THAT(static_cast<std::uint32_t>(t5), Eq(1));

    // Initialization with value outside of the enum range only with brace initialization
    constexpr Type t6{100};
    EXPECT_THAT(static_cast<std::uint32_t>(t6), Eq(100));

    // constexpr Type t7(100);  // does not compile for C++17 enums, but does for class ScaleLinearAndTexttable
    // constexpr Type t8 = 100;  // OK: does not compile
}

TEST(ScaleLinearAndTexttableTest, DefaultConstruction_HasIndeterminateValue)
{
    std::uint32_t buf = 0xDEADBEEF;
    Type* t = new (&buf) Type;
    static_cast<void>(t);
    EXPECT_THAT(buf, Eq(0xDEADBEEF));
}

TEST(ScaleLinearAndTexttableTest, ValueInitialization_IsZero)
{
    std::uint32_t buf = 0xDEADBEEF;
    Type* t = new (&buf) Type();
    static_cast<void>(t);
    EXPECT_THAT(buf, Eq(0));
}

// ----

constexpr Type assignFromType(Type t1, Type t2)
{
    t1 = t2;
    return t1;
}

constexpr Type assignFromEnum(Type t, MyEnum e)
{
    t = e;
    return t;
}

constexpr Type assignFromUnderlyingType(Type t, std::uint32_t v)
{
    // An explicit conversion is required:
    t = Type{v};

    // OK: does not compile:
    // t = v;

    return t;
}

// ----

TEST(ScaleLinearAndTexttableTest, Assignment_FromType)
{
    constexpr Type e1 = MyEnum::kValue1;
    constexpr Type e2 = MyEnum::kValue2;
    constexpr Type res = assignFromType(e1, e2);
    EXPECT_THAT(res, Eq(MyEnum::kValue2));
}

TEST(ScaleLinearAndTexttableTest, Assignment_FromEnum)
{
    constexpr Type e1 = MyEnum::kValue1;
    constexpr MyEnum e2 = MyEnum::kValue2;
    constexpr Type res = assignFromEnum(e1, e2);
    EXPECT_THAT(res, Eq(MyEnum::kValue2));
}

TEST(ScaleLinearAndTexttableTest, Assignment_FromUnderlyingType)
{
    constexpr Type e1 = MyEnum::kValue1;
    constexpr std::uint32_t e2 = 2;
    constexpr Type res = assignFromUnderlyingType(e1, e2);
    EXPECT_THAT(res, Eq(MyEnum::kValue2));
}

TEST(ScaleLinearAndTexttableTest, EqComparison)
{
    constexpr Type t1 = MyEnum::kValue1;
    constexpr Type t2 = MyEnum::kValue1;
    constexpr Type t3 = MyEnum::kValue2;
    constexpr MyEnum e1 = MyEnum::kValue1;
    constexpr MyEnum e2 = MyEnum::kValue2;

    constexpr bool b1 = (t1 == t2);
    EXPECT_TRUE(b1);
    constexpr bool b2 = (t1 == t3);
    EXPECT_FALSE(b2);

    constexpr bool b3 = (t1 == e1);
    EXPECT_TRUE(b3);
    constexpr bool b4 = (e1 == t1);
    EXPECT_TRUE(b4);
    constexpr bool b5 = (t1 == e2);
    EXPECT_FALSE(b5);
    constexpr bool b6 = (e2 == t1);
    EXPECT_FALSE(b6);
}

TEST(ScaleLinearAndTexttableTest, NeComparison)
{
    constexpr Type t1 = MyEnum::kValue1;
    constexpr Type t2 = MyEnum::kValue1;
    constexpr Type t3 = MyEnum::kValue2;
    constexpr MyEnum e1 = MyEnum::kValue1;
    constexpr MyEnum e2 = MyEnum::kValue2;

    constexpr bool b1 = (t1 != t2);
    EXPECT_FALSE(b1);
    constexpr bool b2 = (t1 != t3);
    EXPECT_TRUE(b2);

    constexpr bool b3 = (t1 != e1);
    EXPECT_FALSE(b3);
    constexpr bool b4 = (e1 != t1);
    EXPECT_FALSE(b4);
    constexpr bool b5 = (t1 != e2);
    EXPECT_TRUE(b5);
    constexpr bool b6 = (e2 != t1);
    EXPECT_TRUE(b6);
}

TEST(ScaleLinearAndTexttableTest, LtComparison)
{
    constexpr Type t1 = MyEnum::kValue1;
    constexpr Type t2 = MyEnum::kValue2;
    constexpr Type t3{3};
    constexpr MyEnum e1 = MyEnum::kValue1;
    constexpr MyEnum e2 = MyEnum::kValue2;
    constexpr MyEnum e3 = static_cast<MyEnum>(3);

    constexpr bool b1 = (t2 < t1);
    EXPECT_FALSE(b1);
    constexpr bool b2 = (t2 < t2);
    EXPECT_FALSE(b2);
    constexpr bool b3 = (t2 < t3);
    EXPECT_TRUE(b3);

    constexpr bool b4 = (t2 < e1);
    EXPECT_FALSE(b4);
    constexpr bool b5 = (t2 < e2);
    EXPECT_FALSE(b5);
    constexpr bool b6 = (t2 < e3);
    EXPECT_TRUE(b6);
}

TEST(ScaleLinearAndTexttableTest, LeComparison)
{
    constexpr Type t1 = MyEnum::kValue1;
    constexpr Type t2 = MyEnum::kValue2;
    constexpr Type t3{3};
    constexpr MyEnum e1 = MyEnum::kValue1;
    constexpr MyEnum e2 = MyEnum::kValue2;
    constexpr MyEnum e3 = static_cast<MyEnum>(3);

    constexpr bool b1 = (t2 <= t1);
    EXPECT_FALSE(b1);
    constexpr bool b2 = (t2 <= t2);
    EXPECT_TRUE(b2);
    constexpr bool b3 = (t2 <= t3);
    EXPECT_TRUE(b3);

    constexpr bool b4 = (t2 <= e1);
    EXPECT_FALSE(b4);
    constexpr bool b5 = (t2 <= e2);
    EXPECT_TRUE(b5);
    constexpr bool b6 = (t2 <= e3);
    EXPECT_TRUE(b6);
}

TEST(ScaleLinearAndTexttableTest, GtComparison)
{
    constexpr Type t1 = MyEnum::kValue1;
    constexpr Type t2 = MyEnum::kValue2;
    constexpr Type t3{3};
    constexpr MyEnum e1 = MyEnum::kValue1;
    constexpr MyEnum e2 = MyEnum::kValue2;
    constexpr MyEnum e3 = static_cast<MyEnum>(3);

    constexpr bool b1 = (t2 > t1);
    EXPECT_TRUE(b1);
    constexpr bool b2 = (t2 > t2);
    EXPECT_FALSE(b2);
    constexpr bool b3 = (t2 > t3);
    EXPECT_FALSE(b3);

    constexpr bool b4 = (t2 > e1);
    EXPECT_TRUE(b4);
    constexpr bool b5 = (t2 > e2);
    EXPECT_FALSE(b5);
    constexpr bool b6 = (t2 > e3);
    EXPECT_FALSE(b6);
}

TEST(ScaleLinearAndTexttableTest, GeComparison)
{
    constexpr Type t1 = MyEnum::kValue1;
    constexpr Type t2 = MyEnum::kValue2;
    constexpr Type t3{3};
    constexpr MyEnum e1 = MyEnum::kValue1;
    constexpr MyEnum e2 = MyEnum::kValue2;
    constexpr MyEnum e3 = static_cast<MyEnum>(3);

    constexpr bool b1 = (t2 >= t1);
    EXPECT_TRUE(b1);
    constexpr bool b2 = (t2 >= t2);
    EXPECT_TRUE(b2);
    constexpr bool b3 = (t2 >= t3);
    EXPECT_FALSE(b3);

    constexpr bool b4 = (t2 >= e1);
    EXPECT_TRUE(b4);
    constexpr bool b5 = (t2 >= e2);
    EXPECT_TRUE(b5);
    constexpr bool b6 = (t2 >= e3);
    EXPECT_FALSE(b6);
}

TEST(ScaleLinearAndTexttableTest, Swap)
{
    Type t1 = MyEnum::kValue1;
    Type t2 = MyEnum::kValue2;
    using std::swap;
    swap(t1, t2);
    EXPECT_THAT(t1, Eq(MyEnum::kValue2));
    EXPECT_THAT(t2, Eq(MyEnum::kValue1));
}

TEST(ScaleLinearAndTexttableTest, UseInOrderedMap)
{
    using MapType = std::map<Type, int>;
    MapType map;

    constexpr Type t1 = MyEnum::kValue1;
    map[t1] = 42;
}

TEST(ScaleLinearAndTexttableTest, UseInUnorderedMap)
{
    using MapType = std::unordered_map<Type, int>;
    MapType map;

    constexpr Type t1 = MyEnum::kValue1;
    map[t1] = 42;
}
