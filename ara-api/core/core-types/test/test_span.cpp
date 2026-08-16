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

#include "ara/core/span.h"
#include "ara/core/array.h"
#include "ara/core/vector.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <arpa/inet.h>  // for htonl()

using ::testing::Not;
using ::testing::Eq;
using ::testing::Lt;
using ::testing::Le;
using ::testing::Gt;
using ::testing::Ge;
using ::testing::IsNull;
using ::testing::IsEmpty;
using ::testing::NotNull;
using ::testing::SizeIs;
using ::testing::StartsWith;
using ::testing::ElementsAre;
using ::testing::ElementsAreArray;

using ara::core::Span;
using ara::core::dynamic_extent;

// ------------------------------------------------------------------------
// Constructors and assignment

TEST(SpanTest, StaticTypeProperties)
{
    std::size_t ex1 = Span<int>::extent;
    EXPECT_THAT(ex1, Eq(dynamic_extent));

    std::size_t ex2 = Span<int, dynamic_extent>::extent;
    EXPECT_THAT(ex2, Eq(dynamic_extent));

    std::size_t ex3 = Span<int, 0>::extent;
    EXPECT_THAT(ex3, Eq(0));

    std::size_t ex4 = Span<int, 42>::extent;
    EXPECT_THAT(ex4, Eq(42));
}

TEST(SpanTest, IsSpanTrait)
{
    using T1 = Span<int>;

    constexpr bool b1 = ara::core::internal::is_ara_core_span<T1>::value;
    EXPECT_TRUE(b1);

    constexpr bool b2 = ara::core::internal::is_ara_core_span<T1&>::value;
    EXPECT_TRUE(b2);

    constexpr bool b3 = ara::core::internal::is_ara_core_span<T1&&>::value;
    EXPECT_TRUE(b3);

    constexpr bool b4 = ara::core::internal::is_ara_core_span<T1 const&&>::value;
    EXPECT_TRUE(b4);

    constexpr bool b5 = ara::core::internal::is_ara_core_span<int>::value;
    EXPECT_FALSE(b5);

    using T2 = Span<int, 42>;

    constexpr bool b11 = ara::core::internal::is_ara_core_span<T2>::value;
    EXPECT_TRUE(b11);
}

TEST(SpanTest, IsArrayTrait)
{
    using T1 = ara::core::Array<int, 4>;

    constexpr bool b1 = ara::core::internal::is_ara_core_array<T1>::value;
    EXPECT_TRUE(b1);

    constexpr bool b2 = ara::core::internal::is_ara_core_array<T1&>::value;
    EXPECT_TRUE(b2);

    constexpr bool b3 = ara::core::internal::is_ara_core_array<T1&&>::value;
    EXPECT_TRUE(b3);

    constexpr bool b4 = ara::core::internal::is_ara_core_array<T1 const&&>::value;
    EXPECT_TRUE(b4);

    constexpr bool b5 = ara::core::internal::is_ara_core_array<int>::value;
    EXPECT_FALSE(b5);
}

TEST(SpanTest, IsStdArrayTrait)
{
    using T1 = std::array<int, 4>;

    constexpr bool b1 = ara::core::internal::is_std_array<T1>::value;
    EXPECT_TRUE(b1);

    constexpr bool b2 = ara::core::internal::is_std_array<T1&>::value;
    EXPECT_TRUE(b2);

    constexpr bool b3 = ara::core::internal::is_std_array<T1&&>::value;
    EXPECT_TRUE(b3);

    constexpr bool b4 = ara::core::internal::is_std_array<T1 const&&>::value;
    EXPECT_TRUE(b4);

    constexpr bool b5 = ara::core::internal::is_std_array<int>::value;
    EXPECT_FALSE(b5);
}

TEST(SpanTest, IsSuitableContainerTrait)
{
    using C1 = ara::core::Vector<int>;

    constexpr bool b1 = ara::core::internal::is_suitable_container<C1, C1&, int>::value;
    EXPECT_TRUE(b1);

    constexpr bool b2 = ara::core::internal::is_suitable_container<C1, C1 const&, int const>::value;
    EXPECT_TRUE(b2);

    constexpr bool b3 = ara::core::internal::is_suitable_container<C1, C1&&, int const>::value;
    EXPECT_TRUE(b3);

    // "is not a specialization of Array"
    using CX = ara::core::Array<int, 4>;
    constexpr bool bX1 = ara::core::internal::is_suitable_container<CX, CX, int>::value;
    EXPECT_FALSE(bX1);
    constexpr bool bX2 = ara::core::internal::is_suitable_container<CX, CX&, int>::value;
    EXPECT_FALSE(bX2);
    constexpr bool bX3 = ara::core::internal::is_suitable_container<CX, CX const&, int const>::value;
    EXPECT_FALSE(bX3);

    // "is not a specialization of std::array"
    using CY = std::array<int, 4>;
    constexpr bool bY1 = ara::core::internal::is_suitable_container<CY, CY, int>::value;
    EXPECT_FALSE(bY1);
    constexpr bool bY2 = ara::core::internal::is_suitable_container<CY, CY&, int>::value;
    EXPECT_FALSE(bY2);
    constexpr bool bY3 = ara::core::internal::is_suitable_container<CY, CY const&, int const>::value;
    EXPECT_FALSE(bY3);
}

TEST(SpanTest, DefaultConstructor)
{
    Span<int> sp1;
    bool b1 = sp1.extent == ara::core::dynamic_extent;
    EXPECT_TRUE(b1);
    EXPECT_THAT(sp1, IsEmpty());
    EXPECT_THAT(sp1.size(), Eq(0));
    EXPECT_THAT(sp1.data(), IsNull());

    Span<int, 0> sp2;
    bool b2 = sp2.extent == 0;
    EXPECT_TRUE(b2);
    EXPECT_THAT(sp2, IsEmpty());
    EXPECT_THAT(sp2.size(), Eq(0));
    EXPECT_THAT(sp2.data(), IsNull());

    Span<int, dynamic_extent> sp3;
    bool b3 = sp3.extent == ara::core::dynamic_extent;
    EXPECT_TRUE(b3);
    EXPECT_THAT(sp3, IsEmpty());
    EXPECT_THAT(sp3.size(), Eq(0));
    EXPECT_THAT(sp3.data(), IsNull());

    // Span<int, 1> sp4;  // shall not compile! (disabled via SFINAE)
    // Span<int, -2> sp5;  // shall not compile! (disabled via SFINAE)
}

TEST(SpanTest, ConstructFromPointerWithSize)
{
    int buffer[4] = {1, 2, 3, 4};
    int const cbuffer[4] = {10, 11, 12, 13};

    Span<int> sp1(&buffer[0], 4);
    EXPECT_THAT(sp1, Not(IsEmpty()));
    EXPECT_THAT(sp1.data(), NotNull());
    EXPECT_THAT(sp1.size(), Eq(4));
    EXPECT_THAT(sp1, ElementsAre(1, 2, 3, 4));

    Span<int> sp2(&buffer[0], 3);
    EXPECT_THAT(sp2, Not(IsEmpty()));
    EXPECT_THAT(sp2.data(), NotNull());
    EXPECT_THAT(sp2.size(), Eq(3));
    EXPECT_THAT(sp2, ElementsAre(1, 2, 3));

    Span<int, 3> sp3(&buffer[1], 3);
    EXPECT_THAT(sp3, Not(IsEmpty()));
    EXPECT_THAT(sp3.data(), NotNull());
    EXPECT_THAT(sp3.size(), Eq(3));
    EXPECT_THAT(sp3, ElementsAre(2, 3, 4));

#ifndef NDEBUG
    // Helper function for calling a multi-argument constructor that assert()s.
    // The EXPECT_DEATH() macro cannot cope with the ctor call we need here
    // because of the commas contained therein.
    auto f = [&buffer] { Span<int, 4> sp(&buffer[0], 3); };
    EXPECT_DEATH(f(), "inconsistent extent");
#endif

    Span<int const, 3> sp4(&cbuffer[1], 3);
    EXPECT_THAT(sp4, ElementsAre(11, 12, 13));

    // Span<int, 3> sp5(&cbuffer[1], 3);  // shall not compile!
}

TEST(SpanTest, ConstructFromStartEndPointer)
{
    int buffer[4] = {1, 2, 3, 4};
    int const cbuffer[4] = {10, 11, 12, 13};

    Span<int> sp1(&buffer[0], &buffer[4]);
    EXPECT_THAT(sp1, ElementsAre(1, 2, 3, 4));

    Span<int> sp2(&buffer[0], &buffer[3]);
    EXPECT_THAT(sp2, ElementsAre(1, 2, 3));

    Span<int, 3> sp3(&buffer[1], &buffer[4]);
    EXPECT_THAT(sp3, ElementsAre(2, 3, 4));

#ifndef NDEBUG
    auto f = [&buffer] { Span<int, 4> sp(&buffer[0], &buffer[3]); };
    EXPECT_DEATH(f(), "inconsistent extent");
#endif

    Span<int const, 3> sp4(&cbuffer[1], &cbuffer[4]);
    EXPECT_THAT(sp4, ElementsAre(11, 12, 13));

    // Span<int, 3> sp5(&cbuffer[1], &cbuffer[4]);  // shall not compile!
}

TEST(SpanTest, ConstructFromRawArray)
{
    int buffer[4] = {1, 2, 3, 4};
    int const cbuffer[4] = {10, 11, 12, 13};

    Span<int> sp1(buffer);
    EXPECT_THAT(sp1, ElementsAre(1, 2, 3, 4));

    Span<int const> sp2(buffer);
    EXPECT_THAT(sp2, ElementsAre(1, 2, 3, 4));

    Span<int const> sp3(cbuffer);
    EXPECT_THAT(sp3, ElementsAre(10, 11, 12, 13));

    // Span<int> sp4(cbuffer);  // shall not compile!

    Span<int, 4> sp5(buffer);
    EXPECT_THAT(sp5, ElementsAre(1, 2, 3, 4));

    Span<int const, 4> sp6(cbuffer);
    EXPECT_THAT(sp6, ElementsAre(10, 11, 12, 13));

    // Span<int, 5> sp7(buffer);  // shall not compile (mismatching size)

    // Span<int const, 5> sp8(cbuffer);  // shall not compile (mismatching size)
}

TEST(SpanTest, ConstructFromArrayClass)
{
    ara::core::Array<int, 4> array{1, 2, 3, 4};
    ara::core::Array<int, 4> const carray{10, 11, 12, 13};

    Span<int> sp1(array);
    EXPECT_THAT(sp1, ElementsAre(1, 2, 3, 4));

    Span<int const> sp2(array);
    EXPECT_THAT(sp2, ElementsAre(1, 2, 3, 4));

    Span<int const> sp3(carray);
    EXPECT_THAT(sp3, ElementsAre(10, 11, 12, 13));

    // Span<int> sp4(carray);  // shall not compile!

    Span<int, 4> sp5(array);
    EXPECT_THAT(sp5, ElementsAre(1, 2, 3, 4));

    Span<int const, 4> sp6(carray);
    EXPECT_THAT(sp6, ElementsAre(10, 11, 12, 13));

    // Span<int, 5> sp7(array); // shall not compile!

    // Span<int const, 5> sp8(carray); // shall not compile!
}

TEST(SpanTest, ConstructFromArrayOfConstClass)
{
    ara::core::Array<int const, 4> array{10, 11, 12, 13};
    ara::core::Array<int const, 4> const carray{10, 11, 12, 13};

    Span<int const, 4> sp1(array);
    EXPECT_THAT(sp1, ElementsAre(10, 11, 12, 13));

    Span<int const, 4> sp2(carray);
    EXPECT_THAT(sp2, ElementsAre(10, 11, 12, 13));

    Span<int const> sp3(array);
    EXPECT_THAT(sp3, ElementsAre(10, 11, 12, 13));

    Span<int const> sp4(carray);
    EXPECT_THAT(sp4, ElementsAre(10, 11, 12, 13));
}

TEST(SpanTest, ConstructFromContainer)
{
    ara::core::Vector<int> vec{1, 2, 3, 4};
    ara::core::Vector<int> const cvec{10, 11, 12, 13};

    Span<int> sp1(vec);
    EXPECT_THAT(sp1, ElementsAre(1, 2, 3, 4));

    Span<int const> sp2(vec);
    EXPECT_THAT(sp2, ElementsAre(1, 2, 3, 4));

    Span<int const> sp3(cvec);
    EXPECT_THAT(sp3, ElementsAre(10, 11, 12, 13));

    // Span<int> sp4(cvec);  // shall not compile!

    // Span<int, 4> sp5(vec);  // shall not compile!

    ara::core::Span<int> sp6(vec.data(), vec.size());
    EXPECT_THAT(sp6, ElementsAre(1, 2, 3, 4));

    ara::core::Span<int, 4> sp7(vec.data(), 4);
    EXPECT_THAT(sp7, ElementsAre(1, 2, 3, 4));

    ara::core::Span<int, 2> sp8(vec.data(), 2);
    EXPECT_THAT(sp8, ElementsAre(1, 2));
}

template <typename T>
struct MyMinimalContainer
{
    using pointer = T*;

    T buf[4] = {1, 2, 3, 4};

    T const* data() const
    {
        return buf;
    }
    T* data()
    {
        return buf;
    }

    size_t size() const
    {
        return 4;
    }
};

TEST(SpanTest, ConstructFromCustomContainer)
{
    MyMinimalContainer<int> cont;

    Span<int> sp1(cont);
    EXPECT_THAT(sp1, ElementsAre(1, 2, 3, 4));

    Span<const int> sp2(cont);
    EXPECT_THAT(sp2, ElementsAre(1, 2, 3, 4));

    ara::core::StringView sv = "Quick";
    Span<char const> sp3(sv);

    ara::core::String str = "Quick";
    Span<char const> sp4(str);

    // only compilable with C++17 extensions for String (ie. with non-const data())
    // Span<char> sp5(str);
}

TEST(SpanTest, ConstructFromCustomContainerOfConstValues)
{
    MyMinimalContainer<int const> cont;

    Span<int const> sp1(cont);
    EXPECT_THAT(sp1, ElementsAre(1, 2, 3, 4));

    // Span<int> sp2(cont);  // OK, does not compile!
}

TEST(SpanTest, ConstructFromConstCustomContainer)
{
    MyMinimalContainer<int> const cont;

    Span<int const> sp1(cont);
    EXPECT_THAT(sp1, ElementsAre(1, 2, 3, 4));

    // Span<int> sp2(cont);  // shall not compile!
}

TEST(SpanTest, CopyConstructAndAssign)
{
    // non-const items, dynamic extent

    int buffer[4] = {1, 2, 3, 4};
    int tmp[4] = {5, 6, 7, 8};

    Span<int> sp1;
    Span<int> sp2(buffer);

    Span<int> sp4(sp2);
    EXPECT_THAT(sp4, ElementsAre(1, 2, 3, 4));

    sp4 = sp1;
    EXPECT_THAT(sp4, IsEmpty());

    // non-const items, static extent

    Span<int, 4> sp6(buffer);
    Span<int, 4> sp7(tmp);

    Span<int, 4> sp8(sp6);
    EXPECT_THAT(sp8, ElementsAre(1, 2, 3, 4));

    sp8 = sp7;
    EXPECT_THAT(sp8, ElementsAre(5, 6, 7, 8));

    // const items, dynamic extent

    int const cbuffer[4] = {10, 11, 12, 13};
    int const ctmp[4] = {5, 6, 7, 8};

    Span<int const> sp10;
    Span<int const> sp11(cbuffer);

    Span<int const> sp12(sp11);
    EXPECT_THAT(sp12, ElementsAre(10, 11, 12, 13));

    sp12 = sp10;
    EXPECT_THAT(sp12, IsEmpty());

    // const items, static extent

    Span<int const, 4> sp13(cbuffer);
    Span<int const, 4> sp14(ctmp);

    Span<int const, 4> sp15(sp13);
    EXPECT_THAT(sp15, ElementsAre(10, 11, 12, 13));

    sp15 = sp14;
    EXPECT_THAT(sp15, ElementsAre(5, 6, 7, 8));
}

TEST(SpanTest, ConvertingConstruct)
{
    int buffer[4] = {1, 2, 3, 4};
    Span<int, 4> sp1(buffer);
    Span<int> sp2(buffer);
    Span<int> sp5;
    Span<int, 0> sp6;

    Span<int> sp10(sp1);
    EXPECT_THAT(sp10, ElementsAre(1, 2, 3, 4));

    Span<int const> sp11(sp2);
    EXPECT_THAT(sp11, ElementsAre(1, 2, 3, 4));

    Span<int const> sp12(sp1);
    EXPECT_THAT(sp12, ElementsAre(1, 2, 3, 4));

    Span<int const, 4> sp13(sp1);
    EXPECT_THAT(sp13, ElementsAre(1, 2, 3, 4));

    Span<int> sp14(sp6);
    EXPECT_THAT(sp14, IsEmpty());

    Span<int const> sp15(sp5);
    EXPECT_THAT(sp15, IsEmpty());

    // Span<int, 4> sp14(sp2);  // shall not compile!
    // Span<int const, 4> sp15(sp2);  // shall not compile!
}

TEST(SpanTest, First)
{
    int buffer[4] = {1, 2, 3, 4};
    Span<int, 4> sp1(buffer);
    Span<int> sp2(buffer);

    Span<int, 2> sp10 = sp1.first<2>();
    EXPECT_THAT(sp10, ElementsAre(1, 2));

    Span<int, 0> sp11 = sp1.first<0>();
    EXPECT_THAT(sp11, IsEmpty());

    Span<int> sp12 = sp1.first(3);
    EXPECT_THAT(sp12, ElementsAre(1, 2, 3));

    Span<int> sp13 = sp1.first(0);
    EXPECT_THAT(sp13, IsEmpty());

    Span<int> sp14 = sp2.first(3);
    EXPECT_THAT(sp14, ElementsAre(1, 2, 3));

    Span<int, 3> sp15 = sp2.first<3>();
    EXPECT_THAT(sp15, ElementsAre(1, 2, 3));

    Span<int, 0> sp16 = sp2.first<0>();
    EXPECT_THAT(sp16, IsEmpty());

#ifndef NDEBUG
    EXPECT_DEATH(sp2.first<5>(), "Count <= size()");
#endif
}

TEST(SpanTest, Last)
{
    int buffer[4] = {1, 2, 3, 4};
    Span<int, 4> sp1(buffer);
    Span<int> sp2(buffer);

    Span<int, 2> sp10 = sp1.last<2>();
    EXPECT_THAT(sp10, ElementsAre(3, 4));

    Span<int, 0> sp11 = sp1.last<0>();
    EXPECT_THAT(sp11, IsEmpty());

    Span<int> sp12 = sp1.last(3);
    EXPECT_THAT(sp12, ElementsAre(2, 3, 4));

    Span<int> sp13 = sp1.last(0);
    EXPECT_THAT(sp13, IsEmpty());

    Span<int> sp14 = sp2.last(3);
    EXPECT_THAT(sp14, ElementsAre(2, 3, 4));

    Span<int, 3> sp15 = sp2.last<3>();
    EXPECT_THAT(sp15, ElementsAre(2, 3, 4));

    Span<int, 0> sp16 = sp2.last<0>();
    EXPECT_THAT(sp16, IsEmpty());

#ifndef NDEBUG
    EXPECT_DEATH(sp2.last<5>(), "Count <= size()");
#endif
}

TEST(SpanTest, Subspan)
{
    int buffer[5] = {1, 2, 3, 4, 5};
    Span<int, 5> sp1(buffer);
    Span<int> sp2(buffer);

    Span<int> sp3 = sp1.subspan(1, 2);
    EXPECT_THAT(sp3, ElementsAre(2, 3));

    Span<int> sp4 = sp1.subspan(1);
    EXPECT_THAT(sp4, ElementsAre(2, 3, 4, 5));

#ifndef NDEBUG
    EXPECT_DEATH(sp1.subspan(6, 2), "offset <= size()");
    EXPECT_DEATH(sp1.subspan(4, 2), "count == dynamic_extent || (offset + count <= size())");
#endif

    Span<int, 2> sp10 = sp1.subspan<1, 2>();
    EXPECT_THAT(sp10, ElementsAre(2, 3));

    Span<int, 4> sp11 = sp1.subspan<1>();
    EXPECT_THAT(sp11, ElementsAre(2, 3, 4, 5));

#ifndef NDEBUG
    auto f = [&sp2] { sp2.subspan<1, 5>(); };
    EXPECT_DEATH(f(), "Count == dynamic_extent || (Offset + Count <= size())");
    EXPECT_DEATH(sp2.subspan<1000>(), "Offset <= size()");
#endif

    Span<int, 2> sp20 = sp2.subspan<1, 2>();
    EXPECT_THAT(sp20, ElementsAre(2, 3));

    Span<int, 4> sp21 = sp2.subspan<1, 4>();
    EXPECT_THAT(sp21, ElementsAre(2, 3, 4, 5));

    Span<int> sp22 = sp2.subspan<1>();
    EXPECT_THAT(sp22, ElementsAre(2, 3, 4, 5));
}

TEST(SpanTest, FrontAndBack)
{
    int buffer[5] = {1, 2, 3, 4, 5};
    Span<int, 5> sp1(buffer);
    Span<int> sp2(buffer);

    int& v10 = sp1.front();
    EXPECT_THAT(v10, Eq(1));
    int& v1N = sp1.back();
    EXPECT_THAT(v1N, Eq(5));

    int& v20 = sp2.front();
    EXPECT_THAT(v20, Eq(1));
    int& v2N = sp2.back();
    EXPECT_THAT(v2N, Eq(5));
}

// Simple POD struct for testing as_bytes()
struct SomeData
{
    std::uint32_t x;
    std::uint32_t y;
    std::uint32_t z;
};

TEST(SpanTest, AsBytes)
{
    // Testing:
    //   template <typename ElementType, std::size_t Extent>
    //   Span<const Byte, Extent == dynamic_extent ? dynamic_extent : sizeof(ElementType) * Extent>
    //   as_bytes(Span<ElementType, Extent> s) noexcept;
    // with Extent == dynamic_extent

    SomeData const data1{htonl(0x0155aa10), htonl(0x0266bb20), htonl(0x0377cc30)};
    ara::core::Span<SomeData const> input1(&data1, 1);
    ara::core::Span<ara::core::Byte const> bytes1 = ara::core::as_bytes(input1);
    EXPECT_THAT(bytes1.size(), sizeof(data1));

    using BytesType1 = ara::core::Span<ara::core::Byte const, ara::core::dynamic_extent>;
    bool const bytesHasCorrectExtent1 = std::is_same<decltype(bytes1), BytesType1>::value;
    EXPECT_THAT(bytesHasCorrectExtent1, true);

    constexpr std::size_t extent1 = decltype(bytes1)::extent;
    EXPECT_THAT(extent1, ara::core::dynamic_extent);

    std::uint8_t const ex1[] = {1, 0x55, 0xaa, 0x10, 2, 0x66, 0xbb, 0x20, 3, 0x77, 0xcc, 0x30};
    ara::core::Byte expected1[sizeof(ex1)];
    std::transform(
        &ex1[0], &ex1[sizeof(ex1)], &expected1[0], [](std::uint8_t v) { return static_cast<ara::core::Byte>(v); });
    EXPECT_THAT(bytes1, ElementsAreArray(expected1));

    // The same for size 0:
    ara::core::Span<SomeData const> input1a(nullptr, std::size_t(0));
    auto bytes1a = ara::core::as_bytes(input1a);
    EXPECT_THAT(bytes1a.size(), 0);
    using BytesType1a = ara::core::Span<ara::core::Byte const, ara::core::dynamic_extent>;
    bool const bytesHasCorrectExtent1a = std::is_same<decltype(bytes1a), BytesType1a>::value;
    EXPECT_THAT(bytesHasCorrectExtent1a, true);
    constexpr std::size_t extent1a = decltype(bytes1a)::extent;
    EXPECT_THAT(extent1a, ara::core::dynamic_extent);

    // Testing:
    //   template <typename ElementType, std::size_t Extent>
    //   Span<const Byte, Extent == dynamic_extent ? dynamic_extent : sizeof(ElementType) * Extent>
    //   as_bytes(Span<ElementType, Extent> s) noexcept;
    // with Extent != dynamic_extent

    SomeData const data2[] = {{htonl(1), htonl(2), htonl(3)}, {htonl(4), htonl(5), htonl(6)}};
    ara::core::Span<SomeData const, 2> input2(data2);
    auto bytes2 = ara::core::as_bytes(input2);
    EXPECT_THAT(bytes2.size(), sizeof(data2));

    using BytesType2 = ara::core::Span<ara::core::Byte const, sizeof(data2)>;
    bool const bytesHasCorrectExtent2 = std::is_same<decltype(bytes2), BytesType2>::value;
    EXPECT_THAT(bytesHasCorrectExtent2, true);

    std::size_t const extent2 = decltype(bytes2)::extent;
    EXPECT_THAT(extent2, sizeof(data2));

    std::uint8_t const ex2[] = {0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0, 5, 0, 0, 0, 6};
    ara::core::Byte expected2[sizeof(ex2)];
    std::transform(
        &ex2[0], &ex2[sizeof(ex2)], &expected2[0], [](std::uint8_t v) { return static_cast<ara::core::Byte>(v); });
    EXPECT_THAT(bytes2, ElementsAreArray(expected2));

    // The same for extent 0:
    ara::core::Array<SomeData, 0> const data2a;
    ara::core::Span<SomeData const, 0> input2a(data2a);
    auto bytes2a = ara::core::as_bytes(input2a);
    EXPECT_THAT(bytes2a.size(), 0);
    using BytesType2a = ara::core::Span<ara::core::Byte const, 0>;
    bool const bytesHasCorrectExtent2a = std::is_same<decltype(bytes2a), BytesType2a>::value;
    EXPECT_THAT(bytesHasCorrectExtent2a, true);
    constexpr std::size_t extent2a = decltype(bytes2a)::extent;
    EXPECT_THAT(extent2a, 0);
}

TEST(SpanTest, AsWritableBytes)
{
    // Testing:
    //   template <typename ElementType, std::size_t Extent>
    //   Span<Byte, Extent == dynamic_extent ? dynamic_extent : sizeof(ElementType) * Extent>
    //   as_writable_bytes(Span<ElementType, Extent> s) noexcept;
    // with Extent == dynamic_extent

    SomeData data1{htonl(0x0155aa10), htonl(0x0266bb20), htonl(0x0377cc30)};
    ara::core::Span<SomeData> input1(&data1, 1);
    ara::core::Span<ara::core::Byte> bytes1 = ara::core::as_writable_bytes(input1);
    EXPECT_THAT(bytes1.size(), sizeof(data1));

    using BytesType1 = ara::core::Span<ara::core::Byte, ara::core::dynamic_extent>;
    bool const bytesHasCorrectExtent1 = std::is_same<decltype(bytes1), BytesType1>::value;
    EXPECT_THAT(bytesHasCorrectExtent1, true);

    constexpr std::size_t extent1 = decltype(bytes1)::extent;
    EXPECT_THAT(extent1, ara::core::dynamic_extent);

    std::uint8_t const ex1[] = {1, 0x55, 0xaa, 0x10, 2, 0x66, 0xbb, 0x20, 3, 0x77, 0xcc, 0x30};
    ara::core::Byte expected1[sizeof(ex1)];
    std::transform(
        &ex1[0], &ex1[sizeof(ex1)], &expected1[0], [](std::uint8_t v) { return static_cast<ara::core::Byte>(v); });
    EXPECT_THAT(bytes1, ElementsAreArray(expected1));

    // Write-through
    // This is only safe to do when compiling with something like -fno-strict-aliasing, which we are.
    bytes1[0] = ara::core::Byte{0x22};
    bytes1[11] = ara::core::Byte{0x44};

    EXPECT_THAT(data1.x, htonl(0x2255aa10));
    EXPECT_THAT(data1.y, htonl(0x0266bb20));
    EXPECT_THAT(data1.z, htonl(0x0377cc44));

    std::uint8_t const ex1b[] = {0x22, 0x55, 0xaa, 0x10, 2, 0x66, 0xbb, 0x20, 3, 0x77, 0xcc, 0x44};
    ara::core::Byte expected1b[sizeof(ex1b)];
    std::transform(
        &ex1b[0], &ex1b[sizeof(ex1b)], &expected1b[0], [](std::uint8_t v) { return static_cast<ara::core::Byte>(v); });
    EXPECT_THAT(bytes1, ElementsAreArray(expected1b));

    // Testing:
    //   template <typename ElementType, std::size_t Extent>
    //   Span<Byte, Extent == dynamic_extent ? dynamic_extent : sizeof(ElementType) * Extent>
    //   as_bytes(Span<ElementType, Extent> s) noexcept;
    // with Extent != dynamic_extent

    SomeData data2[] = {{htonl(1), htonl(2), htonl(3)}, {htonl(4), htonl(5), htonl(6)}};
    ara::core::Span<SomeData, 2> input2(data2);
    auto bytes2 = ara::core::as_writable_bytes(input2);
    EXPECT_THAT(bytes2.size(), sizeof(data2));

    using BytesType2 = ara::core::Span<ara::core::Byte, sizeof(data2)>;
    bool const bytesHasCorrectExtent2 = std::is_same<decltype(bytes2), BytesType2>::value;
    EXPECT_THAT(bytesHasCorrectExtent2, true);

    std::size_t const extent2 = decltype(bytes2)::extent;
    EXPECT_THAT(extent2, sizeof(data2));

    std::uint8_t const ex2[] = {0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0, 5, 0, 0, 0, 6};
    ara::core::Byte expected2[sizeof(ex2)];
    std::transform(
        &ex2[0], &ex2[sizeof(ex2)], &expected2[0], [](std::uint8_t v) { return static_cast<ara::core::Byte>(v); });
    EXPECT_THAT(bytes2, ElementsAreArray(expected2));

    // Write-through
    // This is only safe to do when compiling with something like -fno-strict-aliasing, which we are.
    bytes2[0] = ara::core::Byte{0x22};
    bytes2[11] = ara::core::Byte{0x44};

    EXPECT_THAT(data2[0].x, htonl(0x22000001));
    EXPECT_THAT(data2[0].y, htonl(0x00000002));
    EXPECT_THAT(data2[0].z, htonl(0x00000044));

    std::uint8_t const ex2b[] = {0x22, 0, 0, 0x01, 0, 0, 0, 2, 0, 0, 0, 0x44, 0, 0, 0, 4, 0, 0, 0, 5, 0, 0, 0, 6};
    ara::core::Byte expected2b[sizeof(ex2b)];
    std::transform(
        &ex2b[0], &ex2b[sizeof(ex2b)], &expected2b[0], [](std::uint8_t v) { return static_cast<ara::core::Byte>(v); });
    EXPECT_THAT(bytes2, ElementsAreArray(expected2b));
}

TEST(SpanTest, MakeSpan)
{
    int buffer[5] = {1, 2, 3, 4, 5};
    ara::core::Array<int, 5> array{10, 11, 12, 13, 14};
    ara::core::Array<int, 5> const carray{10, 11, 12, 13, 14};

    // template <typename T>
    // constexpr Span<T> MakeSpan(T* ptr, typename Span<T>::size_type count);
    Span<int> sp1 = ara::core::MakeSpan(&buffer[1], 3);
    EXPECT_THAT(sp1, ElementsAre(2, 3, 4));

    // template <typename T>
    // constexpr Span<T> MakeSpan(T* firstElem, T* lastElem);
    Span<int> sp2 = ara::core::MakeSpan(&buffer[1], &buffer[4]);
    EXPECT_THAT(sp2, ElementsAre(2, 3, 4));

    // template <typename T, std::size_t N>
    // constexpr Span<T, N> MakeSpan(T (&arr)[N]) noexcept;
    Span<int, 5> sp3 = ara::core::MakeSpan(buffer);
    EXPECT_THAT(sp3, ElementsAre(1, 2, 3, 4, 5));

    // template <typename Container>
    // constexpr Span<typename Container::value_type> MakeSpan(Container& cont);
    Span<int> sp4 = ara::core::MakeSpan(array);
    EXPECT_THAT(sp4, ElementsAre(10, 11, 12, 13, 14));

    // template <typename Container>
    // constexpr Span<typename Container::value_type const> MakeSpan(const Container& cont);
    Span<int const> sp5 = ara::core::MakeSpan(carray);
    EXPECT_THAT(sp5, ElementsAre(10, 11, 12, 13, 14));
}
