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

#include "ara/core/array.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <string>
#include <utility>
#include <algorithm>
#include <tuple>
#include <type_traits>
#include <cstdint>

using ::testing::Eq;
using ::testing::Ne;
using ::testing::IsNull;
using ::testing::NotNull;
using ::testing::Each;
using ::testing::ContainerEq;
using ::testing::ElementsAre;

TEST(ArrayTest, StaticTypeProperties)
{
#ifdef __cpp_lib_is_aggregate
    bool isAggregate1 = std::is_aggregate<ara::core::Array<int, 2>>::value;
    EXPECT_TRUE(isAggregate1);

    bool isAggregate2 = std::is_aggregate<ara::core::Array<int, 0>>::value;
    EXPECT_TRUE(isAggregate2);
#endif

    SUCCEED();
}

// Helper type that is implicitly convertible to int
struct StringSizer final
{
    std::string const mText;

    explicit StringSizer(std::string const& text)
        : mText(text)
    { }

    operator int() const noexcept
    {
        return static_cast<int>(mText.size());
    }
};

TEST(ArrayTest, Create)
{
    ara::core::Array<int, 4> a1;
    EXPECT_THAT(a1.size(), Eq(4));
    EXPECT_THAT(a1.max_size(), Eq(4));
    EXPECT_THAT(a1.empty(), false);

    constexpr ara::core::Array<int, 4> a2{1, 2, 3, 4};
    EXPECT_THAT(a2.size(), Eq(4));

    constexpr ara::core::Array<int, 4> a3{1, 2, 3};
    EXPECT_THAT(a3.size(), Eq(4));

    constexpr ara::core::Array<int, 4> a4 = {1, 2, 3, 4};
    EXPECT_THAT(a4.size(), Eq(4));

    // Can create from an initializer list "whose types are convertible to T".
    ara::core::Array<int, 5> a5 = {1u, 2L, 3ul, 4uLL, StringSizer("hello, world")};
    EXPECT_THAT(a5.size(), Eq(5));
}

TEST(ArrayTest, CreateZeroSize)
{
    constexpr ara::core::Array<int, 0> a1;

    EXPECT_THAT(a1.size(), Eq(0));
    EXPECT_THAT(a1.max_size(), Eq(0));
    EXPECT_THAT(a1.empty(), true);
}

TEST(ArrayTest, CreateWithConstValues)
{
    ara::core::Array<int const, 3> a1{1, 2, 3};
    EXPECT_THAT(a1.size(), Eq(3));

    int const& v0 = a1[0];
    EXPECT_THAT(v0, Eq(1));
}

TEST(ArrayTest, RandomElementAccess)
{
    ara::core::Array<int, 4> a1{5, 6, 7, 8};
    int& e1 = a1[0];
    int& e2 = a1[1];
    int& e3 = a1[2];
    int& e4 = a1[3];
    EXPECT_THAT(e1, Eq(5));
    EXPECT_THAT(e2, Eq(6));
    EXPECT_THAT(e3, Eq(7));
    EXPECT_THAT(e4, Eq(8));

    constexpr ara::core::Array<int, 4> const a2{11, 12, 13, 14};
    constexpr int ce1 = a2[0];
    constexpr int ce2 = a2[1];
    constexpr int ce3 = a2[2];
    constexpr int ce4 = a2[3];
    EXPECT_THAT(ce1, Eq(11));
    EXPECT_THAT(ce2, Eq(12));
    EXPECT_THAT(ce3, Eq(13));
    EXPECT_THAT(ce4, Eq(14));
}

TEST(ArrayTest, FrontBackAccess)
{
    ara::core::Array<int, 4> a1{5, 6, 7, 8};
    EXPECT_THAT(a1.front(), Eq(5));
    EXPECT_THAT(a1.back(), Eq(8));
    ara::core::Array<int, 4> const a1b{5, 6, 7, 8};
    EXPECT_THAT(a1b.front(), Eq(5));
    EXPECT_THAT(a1b.back(), Eq(8));

    ara::core::Array<int, 2> a2{11, 12};
    EXPECT_THAT(a2.front(), Eq(11));
    EXPECT_THAT(a2.back(), Eq(12));
    ara::core::Array<int, 2> const a2b{11, 12};
    EXPECT_THAT(a2b.front(), Eq(11));
    EXPECT_THAT(a2b.back(), Eq(12));

    ara::core::Array<int, 1> a3{21};
    EXPECT_THAT(a3.front(), Eq(21));
    EXPECT_THAT(a3.back(), Eq(21));
    ara::core::Array<int, 1> const a3b{21};
    EXPECT_THAT(a3b.front(), Eq(21));
    EXPECT_THAT(a3b.back(), Eq(21));
}

TEST(ArrayTest, DataAccess)
{
    ara::core::Array<int, 4> a1{5, 6, 7, 8};
    EXPECT_THAT(a1.data(), NotNull());
    ara::core::Array<int, 4> const a1b{5, 6, 7, 8};
    EXPECT_THAT(a1b.data(), NotNull());

    // This is not mandated by the standard, but the Demonstrator shall do this.
    ara::core::Array<int, 0> a0;
    EXPECT_THAT(a0.data(), IsNull());
    ara::core::Array<int, 0> const a0b(a0);
    EXPECT_THAT(a0b.data(), IsNull());
}

TEST(ArrayTest, IteratorBeginEnd)
{
    ara::core::Array<int, 4> a1{5, 6, 7, 8};
    EXPECT_THAT(a1.begin(), Eq(a1.data()));
    EXPECT_THAT(a1.end(), Eq(a1.data() + 4));

    EXPECT_THAT(a1.cbegin(), Eq(a1.data()));
    EXPECT_THAT(a1.cend(), Eq(a1.data() + 4));

    ara::core::Array<int, 4> const a1b{5, 6, 7, 8};
    EXPECT_THAT(a1b.begin(), Eq(a1b.data()));
    EXPECT_THAT(a1b.end(), Eq(a1b.data() + 4));

    EXPECT_THAT(a1b.cbegin(), Eq(a1b.data()));
    EXPECT_THAT(a1b.cend(), Eq(a1b.data() + 4));

    ara::core::Array<int, 5> a5 = {1u, 2L, 3ul, 4uLL, StringSizer("hello, world")};
    EXPECT_THAT(a5, ElementsAre(1, 2, 3, 4, 12));
}

TEST(ArrayTest, IteratorRbeginRend)
{
    ara::core::Array<int, 4> a1{5, 6, 7, 8};
    EXPECT_THAT(*a1.rbegin(), Eq(8));
    auto it1 = a1.rend();
    --it1;
    EXPECT_THAT(*it1, Eq(5));

    EXPECT_THAT(*a1.crbegin(), Eq(8));
    auto it1a = a1.crend();
    --it1a;
    EXPECT_THAT(*it1a, Eq(5));

    ara::core::Array<int, 4> const a2{5, 6, 7, 8};
    EXPECT_THAT(*a2.rbegin(), Eq(8));
    auto it2 = a2.rend();
    --it2;
    EXPECT_THAT(*it2, Eq(5));

    EXPECT_THAT(*a2.crbegin(), Eq(8));
    auto it2a = a2.crend();
    --it2a;
    EXPECT_THAT(*it2a, Eq(5));
}

TEST(ArrayTest, ComparisonOperatorsWorkForSingleItem)
{
    ara::core::Array<std::uint8_t, 1> const a1{13u};
    ara::core::Array<std::uint8_t, 1> const a2{13u};
    ara::core::Array<std::uint8_t, 1> const a3{37u};

    EXPECT_THAT(ara::core::operator==(a1, a2), true);
    EXPECT_THAT(ara::core::operator==(a1, a3), false);

    EXPECT_THAT(ara::core::operator!=(a1, a2), false);
    EXPECT_THAT(ara::core::operator!=(a1, a3), true);

    EXPECT_THAT(ara::core::operator<(a1, a2), false);
    EXPECT_THAT(ara::core::operator<(a1, a3), true);
    EXPECT_THAT(ara::core::operator<(a3, a1), false);

    EXPECT_THAT(ara::core::operator>(a1, a2), false);
    EXPECT_THAT(ara::core::operator>(a1, a3), false);
    EXPECT_THAT(ara::core::operator>(a3, a1), true);

    EXPECT_THAT(ara::core::operator<=(a1, a2), true);
    EXPECT_THAT(ara::core::operator<=(a1, a3), true);
    EXPECT_THAT(ara::core::operator<=(a2, a1), true);
    EXPECT_THAT(ara::core::operator<=(a3, a1), false);

    EXPECT_THAT(ara::core::operator>=(a1, a2), true);
    EXPECT_THAT(ara::core::operator>=(a1, a3), false);
    EXPECT_THAT(ara::core::operator>=(a2, a1), true);
    EXPECT_THAT(ara::core::operator>=(a3, a1), true);
}

TEST(ArrayTest, ComparisonOperatorsWorkForMultipleItems)
{
    ara::core::Array<int, 3> const a1{10, 15, 20};
    ara::core::Array<int, 3> const a2{10, 15, 20};
    ara::core::Array<int, 3> const a3{10, 15, 21};
    ara::core::Array<int, 3> const a4{11, 15, 20};

    EXPECT_THAT(ara::core::operator==(a1, a2), true);
    EXPECT_THAT(ara::core::operator==(a1, a3), false);
    EXPECT_THAT(ara::core::operator==(a1, a4), false);

    EXPECT_THAT(ara::core::operator!=(a1, a2), false);
    EXPECT_THAT(ara::core::operator!=(a1, a3), true);
    EXPECT_THAT(ara::core::operator!=(a1, a4), true);
}

TEST(ArrayTest, ComparisonOperatorsWorkForZeroSize)
{
    ara::core::Array<int, 0> const a1{};
    ara::core::Array<int, 0> const a2{};
    EXPECT_THAT(ara::core::operator==(a1, a2), true);
    EXPECT_THAT(ara::core::operator!=(a1, a2), false);
    EXPECT_THAT(ara::core::operator<(a1, a2), false);
    EXPECT_THAT(ara::core::operator>(a1, a2), false);
    EXPECT_THAT(ara::core::operator<=(a1, a2), true);
    EXPECT_THAT(ara::core::operator>=(a1, a2), true);
}

TEST(ArrayTest, Fill)
{
    ara::core::Array<std::uint8_t, 4> actual{1u, 2u, 3u, 4u};
    ara::core::Array<std::uint8_t, 4> expected{42u, 42u, 42u, 42u};

    EXPECT_THAT(actual, Ne(expected));

    actual.fill(42u);

    EXPECT_THAT(actual, Each(42u));
}

// A custom type with its own (throwing) swap() overload.
// We use this to verify that our noexcept specifier for Array correclty propagates
// the noexcept property of T to Array<T>.
// If the noexcept specifier for Array is equivalent to 'true', the throw statement
// in the swap() overload here will result in std::terminate being called.
namespace test
{

struct ThrowingType
{ };

[[noreturn]] void swap(ThrowingType&, ThrowingType&);

void swap(ThrowingType&, ThrowingType&)
{
    throw 42;
}

}  // namespace test

TEST(ArrayTest, SwapMember)
{
    ara::core::Array<std::uint8_t, 3> a1{13u, 20u, 103u};
    ara::core::Array<std::uint8_t, 3> a2{13u, 20u, 103u};
    ara::core::Array<std::uint8_t, 3> a3{37u, 55u, 255u};

    EXPECT_THAT(a1, ContainerEq(a2));
    EXPECT_THAT(a1, Ne(a3));

    a2.swap(a3);

    EXPECT_THAT(a1, Ne(a2));
    EXPECT_THAT(a1, ContainerEq(a3));

    // Test a case where ADL within the noexcept specifier for Array::swap() makes a difference.

    ara::core::Array<test::ThrowingType, 2> a4{test::ThrowingType{}, test::ThrowingType{}};
    ara::core::Array<test::ThrowingType, 2> a5{test::ThrowingType{}, test::ThrowingType{}};
    try {
        a4.swap(a5);
    } catch (int x) {
        SUCCEED();
        // if std::terminate() is called instead, the noexcept() specifier for Array got it wrong.
    }
}

TEST(ArrayTest, GlobalSwap)
{
    ara::core::Array<std::uint8_t, 3> a1{13u, 20u, 103u};
    ara::core::Array<std::uint8_t, 3> a2{13u, 20u, 103u};
    ara::core::Array<std::uint8_t, 3> a3{37u, 55u, 255u};

    EXPECT_THAT(a1, ContainerEq(a2));
    EXPECT_THAT(a1, Ne(a3));

    ara::core::swap(a2, a3);

    EXPECT_THAT(a1, Ne(a2));
    EXPECT_THAT(a1, ContainerEq(a3));
}

TEST(ArrayTest, Sort)
{
    ara::core::Array<std::uint8_t, 4> actual{42u, 11u, 37u, 13u};
    ara::core::Array<std::uint8_t, 4> expected{11u, 13u, 37u, 42u};

    EXPECT_THAT(actual, Ne(expected));

    std::sort(actual.begin(), actual.end());

    EXPECT_THAT(actual, ContainerEq(expected));
}

TEST(ArrayTest, TupleSize)
{
    ara::core::Array<int, 0> a0;
    constexpr std::size_t s0 = std::tuple_size<decltype(a0)>::value;
    EXPECT_THAT(s0, Eq(0));

    ara::core::Array<int, 4> a1{5, 6, 7, 8};
    constexpr std::size_t s1 = std::tuple_size<decltype(a1)>::value;
    EXPECT_THAT(s1, Eq(4));

    constexpr ara::core::Array<int, 0> const a0b;
    constexpr std::size_t s0b = std::tuple_size<decltype(a0b)>::value;
    EXPECT_THAT(s0b, Eq(0));

    constexpr ara::core::Array<int, 4> const a1b{5, 6, 7, 8};
    constexpr std::size_t s1b = std::tuple_size<decltype(a1b)>::value;
    EXPECT_THAT(s1b, Eq(4));
}

TEST(ArrayTest, TupleElement)
{
    ara::core::Array<int, 4> a1{5, 6, 7, 8};
    using T0 = std::tuple_element<0, decltype(a1)>::type;
    using T1 = std::tuple_element<1, decltype(a1)>::type;

    bool t0IsInt = std::is_same<T0, int>::value;
    EXPECT_TRUE(t0IsInt);
    bool t1IsInt = std::is_same<T1, int>::value;
    EXPECT_TRUE(t1IsInt);

    ara::core::Array<int, 4> const a2{5, 6, 7, 8};
    using T2 = std::tuple_element<0, decltype(a2)>::type;

    bool t2IsInt = std::is_same<T2, int const>::value;
    EXPECT_TRUE(t2IsInt);
}

TEST(ArrayTest, QualifiedGet)
{
    // template <size_t I, typename T, size_t N>
    // constexpr T& get(Array<T, N>& a) noexcept;

    ara::core::Array<int, 4> a1{5, 6, 7, 8};
    int& a1e1 = ara::core::get<0>(a1);
    int& a1e2 = ara::core::get<1>(a1);
    int& a1e3 = ara::core::get<2>(a1);
    int& a1e4 = ara::core::get<3>(a1);
    EXPECT_THAT(a1e1, Eq(5));
    EXPECT_THAT(a1e2, Eq(6));
    EXPECT_THAT(a1e3, Eq(7));
    EXPECT_THAT(a1e4, Eq(8));

    // template <size_t I, typename T, size_t N>
    // constexpr T const& get(Array<T, N> const& a) noexcept;

    static constexpr ara::core::Array<int, 4> const a2{5, 6, 7, 8};
    constexpr int const& a2e1 = ara::core::get<0>(a2);
    EXPECT_THAT(a2e1, Eq(5));

    // template <size_t I, typename T, size_t N>
    // constexpr T&& get(Array<T, N>&& a) noexcept;

    int a3e1 = ara::core::get<0>(ara::core::Array<int, 2>{1, 2});
    EXPECT_THAT(a3e1, Eq(1));
}

TEST(ArrayTest, UnqualifiedGet)
{
    // Need to make a template declaration of get() visible, so that I can call
    // unqualified get() below and have ADL working, even with C++ below C++20.
    using std::get;

    // template <size_t I, typename T, size_t N>
    // constexpr T& get(Array<T, N>& a) noexcept;

    ara::core::Array<int, 4> a1{5, 6, 7, 8};
    int& a1e1 = get<0>(a1);
    int& a1e2 = get<1>(a1);
    int& a1e3 = get<2>(a1);
    int& a1e4 = get<3>(a1);
    EXPECT_THAT(a1e1, Eq(5));
    EXPECT_THAT(a1e2, Eq(6));
    EXPECT_THAT(a1e3, Eq(7));
    EXPECT_THAT(a1e4, Eq(8));

    // template <size_t I, typename T, size_t N>
    // constexpr T const& get(Array<T, N> const& a) noexcept;

    static constexpr ara::core::Array<int, 4> const a2{5, 6, 7, 8};
    constexpr int const& a2e1 = get<0>(a2);
    EXPECT_THAT(a2e1, Eq(5));

    // template <size_t I, typename T, size_t N>
    // constexpr T&& get(Array<T, N>&& a) noexcept;

    int a3e1 = get<0>(ara::core::Array<int, 2>{1, 2});
    EXPECT_THAT(a3e1, Eq(1));
}
