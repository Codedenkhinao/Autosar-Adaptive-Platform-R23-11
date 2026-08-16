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

#include "ara/core/string_view.h"

#include "apd/test/gmock_matchers.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <sstream>
#include <iomanip>
#include <cstring>

using ::testing::Not;
using ::testing::Eq;
using ::testing::Lt;
using ::testing::Le;
using ::testing::Gt;
using ::testing::Ge;
using ::testing::IsNull;
using ::testing::IsEmpty;
using ::testing::StartsWith;
using ::testing::SizeIs;

using ara::core::StringView;

// Explicitly instantiate the StringView template, so that gcov instruments
// all member functions, even those that are never executed.
template class ara::core::internal::basic_string_view<char>;

// ------------------------------------------------------------------------
// Constructors and assignment

TEST(StringViewTest, DefaultConstructor)
{
    StringView const sv;
    EXPECT_THAT(sv, SizeIs(0));
    EXPECT_THAT(sv, IsEmpty());
    EXPECT_THAT(sv.data(), IsNull());
}

TEST(StringViewTest, ConstructFromArrayWithSize)
{
    char const text[] = "The Quick Brown Fox";
    size_t const totalLen = strlen(text);

    StringView const sv1(text, totalLen);
    EXPECT_THAT(sv1, SizeIs(totalLen));
    EXPECT_THAT(sv1.data(), text);

    StringView const sv2(text, 3);
    EXPECT_THAT(sv2, SizeIs(3));
    EXPECT_THAT(sv2.data(), text);

    char const textWithNuls[] = "The\0Quick\0Brown\0Fox";
    size_t const realLen = sizeof(textWithNuls) - 1;  // discard trailing NUL
    StringView const sv3(text, realLen);
    EXPECT_THAT(sv3, SizeIs(realLen));

    StringView const sv4(text, 0);
    EXPECT_THAT(sv4, SizeIs(0));
    EXPECT_THAT(sv4, IsEmpty());
    EXPECT_THAT(sv4.data(), text);
}

TEST(StringViewTest, ConstructFromArrayWithoutSize)
{
    char const text[] = "The Quick Brown Fox";
    size_t const totalLen = strlen(text);

    StringView const sv1(text);
    EXPECT_THAT(sv1, SizeIs(totalLen));
    EXPECT_THAT(sv1.data(), text);

    StringView const sv2(nullptr);
    EXPECT_THAT(sv2, SizeIs(0));
    EXPECT_THAT(sv2, IsEmpty());
    EXPECT_THAT(sv2.data(), IsNull());
}

TEST(StringViewTest, CopyConstructor)
{
    char const text[] = "The Quick Brown Fox";

    StringView const sv1(text);
    StringView const sv2(sv1);
    EXPECT_THAT(sv2, SizeIs(sv1.size()));
    EXPECT_THAT(sv2.data(), sv1.data());
}

TEST(StringViewTest, AssignmentOperator)
{
    char const text[] = "The Quick Brown Fox";

    StringView const sv1(text);
    StringView sv2;

    sv2 = sv1;
    EXPECT_THAT(sv2, SizeIs(sv1.size()));
    EXPECT_THAT(sv2.data(), sv1.data());
}

// ------------------------------------------------------------------------
// Element access

TEST(StringViewTest, IndexOperator)
{
    char const text[] = "The Quick Brown Fox";

    StringView const sv(text);
    EXPECT_THAT(sv[0], 'T');
    EXPECT_THAT(sv[1], 'h');
    EXPECT_THAT(sv[18], 'x');
}

TEST(StringViewTest, At)
{
    char const text[] = "The Quick Brown Fox";

    StringView const sv(text);
    EXPECT_THAT(sv.at(0), 'T');
    EXPECT_THAT(sv.at(1), 'h');
    EXPECT_THAT(sv.at(18), 'x');

    EXPECT_THROW(sv.at(19), std::out_of_range);
}

TEST(StringViewTest, Front)
{
    char const text[] = "The Quick Brown Fox";

    StringView const sv(text + 4, 5);
    EXPECT_THAT(sv.front(), 'Q');
}

TEST(StringViewTest, Back)
{
    char const text[] = "The Quick Brown Fox";

    StringView const sv(text + 4, 5);
    EXPECT_THAT(sv.back(), 'k');
}

TEST(StringViewTest, Data)
{
    char const text[] = "The Quick Brown Fox";
    size_t const textSize = strlen(text);

    StringView const sv(text + 4);
    EXPECT_THAT(sv.data(), StartsWith("Quick Brown Fox"));
    EXPECT_THAT(sv, SizeIs(textSize - 4));
}

// ------------------------------------------------------------------------
// Capacity

TEST(StringViewTest, SizeAndLengthAreIdentical)
{
    char const text[] = "The Quick Brown Fox";

    StringView const sv1(text + 4);
    EXPECT_THAT(sv1, SizeIs(sv1.length()));

    StringView const sv2;
    EXPECT_THAT(sv2, SizeIs(0));
}

TEST(StringViewTest, Empty)
{
    char const text[] = "The Quick Brown Fox";

    StringView const sv1(text);
    EXPECT_THAT(sv1, Not(IsEmpty()));

    StringView const sv2;
    EXPECT_THAT(sv2, IsEmpty());
}

// ------------------------------------------------------------------------
// Modifiers

TEST(StringViewTest, RemovePrefix)
{
    char const text[] = "The Quick Brown Fox\xAA";
    size_t const textSize = strlen(text) - 1;

    StringView sv(text, textSize);
    sv.remove_prefix(4);
    EXPECT_THAT(sv.data(), StartsWith("Quick Brown Fox"));
    EXPECT_THAT(sv, SizeIs(textSize - 4));
}

TEST(StringViewTest, RemoveSuffix)
{
    char const text[] = "The Quick Brown Fox\xAA";
    size_t const textSize = strlen(text) - 1;

    StringView sv(text, textSize);
    sv.remove_suffix(4);
    EXPECT_THAT(sv.data(), StartsWith("The Quick Brown Fox"));
    EXPECT_THAT(sv, SizeIs(textSize - 4));
}

TEST(StringViewTest, Swap)
{
    char const text[] = "The Quick Brown Fox";
    size_t const textSize = strlen(text);

    StringView sv1(text);
    StringView sv2;

    sv2.swap(sv1);
    EXPECT_THAT(sv2, SizeIs(textSize));
    EXPECT_THAT(sv2, Not(IsEmpty()));
    EXPECT_THAT(sv2.data(), text);
    EXPECT_THAT(sv1, SizeIs(0));
    EXPECT_THAT(sv1, IsEmpty());
    EXPECT_THAT(sv1.data(), nullptr);
}

// ------------------------------------------------------------------------
// Operations

TEST(StringViewTest, Copy)
{
    char const text[] = "The Quick Brown Fox";

    StringView const sv1(text);

    constexpr size_t BUFSIZE = 64;
    char buf[BUFSIZE];
    std::fill(buf, buf + BUFSIZE, '\0');

    sv1.copy(buf, 5, 4);
    EXPECT_THAT(buf, StartsWith("Quick"));
    EXPECT_THAT(buf[5], '\0');
    std::fill(buf, buf + BUFSIZE, '\0');

    sv1.copy(buf, 1000, 4);
    EXPECT_THAT(buf, StartsWith("Quick Brown Fox"));
    EXPECT_THAT(buf[15], '\0');
    std::fill(buf, buf + BUFSIZE, '\0');

    sv1.copy(buf, 0, 4);
    EXPECT_THAT(buf[0], '\0');

    EXPECT_THROW(sv1.copy(buf, 0, sv1.size() + 1), std::out_of_range);
}

TEST(StringViewTest, Substr)
{
    char const text[] = "The Quick Brown Fox";
    StringView const sv(text);

    // count is huge, thus copying size()-pos==size()
    StringView sv1 = sv.substr(0);
    EXPECT_THAT(sv1.data(), text);
    EXPECT_THAT(sv1, SizeIs(sv.size()));

    // count==1000, thus copying size()-size()==0
    StringView sv2 = sv.substr(sv.size(), 1000);
    EXPECT_THAT(sv2, IsEmpty());

    // count==14 < size()-4[=19-4=15], thus copying 14
    StringView sv3 = sv.substr(4, 14);
    EXPECT_THAT(sv3, SizeIs(14));
    EXPECT_THAT(sv3.data(), StartsWith("Quick Brown Fo"));

    // count==15 <= size()-4[=19-4=15], thus copying 15
    StringView sv4 = sv.substr(4, 15);
    EXPECT_THAT(sv4, SizeIs(15));
    EXPECT_THAT(sv4.data(), StartsWith("Quick Brown Fox"));

    // count==16 > size()-4[=19-4=15], thus copying 15
    StringView sv5 = sv.substr(4, 16);
    EXPECT_THAT(sv5, SizeIs(15));
    EXPECT_THAT(sv5.data(), StartsWith("Quick Brown Fox"));

    EXPECT_THROW(sv.substr(sv.size() + 1), std::out_of_range);
}

TEST(StringViewTest, CompareWithStringView)
{
    // testing:
    // int compare(basic_string_view v) const noexcept;

    StringView const sv1("aaa");
    StringView const sv2("aba");
    StringView const sv3("aab");
    StringView const sv4("axa");
    StringView const sv5("aaab");
    StringView const sv6("aaabbb");
    StringView const sv7("aaabbb", 3);
    StringView const sv8("aaabbb", 4);
    StringView const sv9("aa");

    int const res1 = sv1.compare(sv2);
    EXPECT_THAT(res1, Lt(0));
    int const res2 = sv1.compare(sv3);
    EXPECT_THAT(res2, Lt(0));
    int const res3 = sv1.compare(sv4);
    EXPECT_THAT(res3, Lt(0));
    int const res4 = sv1.compare(sv5);
    EXPECT_THAT(res4, Lt(0));
    int const res5 = sv1.compare(sv6);
    EXPECT_THAT(res5, Lt(0));
    int const res6 = sv1.compare(sv7);
    EXPECT_THAT(res6, Eq(0));
    int const res7 = sv1.compare(sv8);
    EXPECT_THAT(res7, Lt(0));
    int const res8 = sv1.compare(sv9);
    EXPECT_THAT(res8, Gt(0));
    int const res9 = sv5.compare(sv8);
    EXPECT_THAT(res9, Eq(0));

    int const resA = sv2.compare(sv1);
    EXPECT_THAT(resA, Gt(0));
    int const resB = sv3.compare(sv1);
    EXPECT_THAT(resB, Gt(0));
    int const resC = sv4.compare(sv1);
    EXPECT_THAT(resC, Gt(0));
    int const resD = sv5.compare(sv1);
    EXPECT_THAT(resD, Gt(0));
    int const resE = sv6.compare(sv1);
    EXPECT_THAT(resE, Gt(0));
    int const resF = sv7.compare(sv1);
    EXPECT_THAT(resF, Eq(0));
    int const resG = sv8.compare(sv1);
    EXPECT_THAT(resG, Gt(0));
    int const resH = sv9.compare(sv1);
    EXPECT_THAT(resH, Lt(0));
}

TEST(StringViewTest, Compare)
{
    // testing:
    // int compare(size_type pos1, size_type count1, basic_string_view v) const;
    // int compare(size_type pos1, size_type count1, basic_string_view v, size_type pos2, size_type count2) const;
    // int compare(CharT const* s) const;
    // int compare(size_type pos1, size_type count1, CharT const* s) const;
    // int compare(size_type pos1, size_type count1, CharT const* s, size_type count2) const;

    StringView const sv6("aaabbb");

    StringView const xxx("bbxx");

    int const res1 = sv6.compare(4, 2, xxx);
    EXPECT_THAT(res1, Lt(0));
    int const res2 = sv6.compare(4, 2, xxx, 0, 2);
    EXPECT_THAT(res2, Eq(0));
    int const res3 = sv6.compare("aaabbb");
    EXPECT_THAT(res3, Eq(0));
    int const res4 = sv6.compare(4, 2, "bb");
    EXPECT_THAT(res4, Eq(0));
    int const res5 = sv6.compare(4, 2, "bbxx", 2);
    EXPECT_THAT(res5, Eq(0));
}

TEST(StringViewTest, FindStringView)
{
    // testing:
    // size_type find(basic_string_view v, size_type pos = 0) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    StringView const needle = sv.substr(4, 5);

    size_t const offset1 = sv.find(needle);
    EXPECT_THAT(offset1, 4);

    size_t const offset2 = sv.find(needle, 0);
    EXPECT_THAT(offset2, 4);

    size_t const offset3 = sv.find(needle, 4);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find(needle, 5);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.find(needle, 17);
    EXPECT_THAT(offset5, StringView::npos);

    size_t const offset6 = sv.find(needle, 1000);
    EXPECT_THAT(offset6, StringView::npos);

    StringView const needle2;

    // An empty string is found everywhere within the string...
    size_t const offset7 = sv.find(needle2, 0);
    EXPECT_THAT(offset7, 0);
    // ...except when the initial offset is outside of the string bounds.
    size_t const offset8 = sv.find(needle2, 1000);
    EXPECT_THAT(offset8, StringView::npos);
}

TEST(StringViewTest, FindChar)
{
    // testing:
    // size_type find(CharT ch, size_type pos = 0) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    size_t const offset1 = sv.find('Q');
    EXPECT_THAT(offset1, 4);

    size_t const offset2 = sv.find('Q', 0);
    EXPECT_THAT(offset2, 4);

    size_t const offset3 = sv.find('Q', 4);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find('Q', 5);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.find('Q', 17);
    EXPECT_THAT(offset5, StringView::npos);

    size_t const offset6 = sv.find('Q', 1000);
    EXPECT_THAT(offset6, StringView::npos);
}

TEST(StringViewTest, FindSizedCharSegment)
{
    // testing:
    // size_type find(CharT const* s, size_type pos, size_type count) const;

    StringView const sv = "The Quick Brown Quick";

    size_t const offset1 = sv.find("Quick Yellow Beard", 0, 5);
    EXPECT_THAT(offset1, 4);

    size_t const offset2 = sv.find("Quick Yellow Beard", 0, 7);
    EXPECT_THAT(offset2, StringView::npos);

    size_t const offset3 = sv.find("Quick Yellow Beard", 4, 5);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find("Quick Yellow Beard", 5, 5);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.find("Quick Yellow Beard", 17, 5);
    EXPECT_THAT(offset5, StringView::npos);

    size_t const offset6 = sv.find("Quick Yellow Beard", 1000, 5);
    EXPECT_THAT(offset6, StringView::npos);

    char const needle[] = "The Quick Brown Quick Blah";
    size_t const needleSize = std::char_traits<char>::length(needle);

    size_t const offset7 = sv.find(needle, 0, needleSize);
    EXPECT_THAT(offset7, StringView::npos);

    char const needle2[] = "";

    // An empty string is found everywhere within the string...
    size_t const offset8 = sv.find(needle2, 0, 0);
    EXPECT_THAT(offset8, 0);
}

TEST(StringViewTest, FindCharSegment)
{
    // testing:
    // size_type find(CharT const* s, size_type pos = 0) const;

    StringView const sv = "The Quick Brown Quick";

    size_t const offset1 = sv.find("Quick");
    EXPECT_THAT(offset1, 4);

    size_t const offset2 = sv.find("Quick", 0);
    EXPECT_THAT(offset2, 4);

    size_t const offset3 = sv.find("Quick", 4);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find("Quick", 5);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.find("Quick", 17);
    EXPECT_THAT(offset5, StringView::npos);

    size_t const offset6 = sv.find("Quick", 1000);
    EXPECT_THAT(offset6, StringView::npos);
}

TEST(StringViewTest, RFindStringView)
{
    // testing:
    // size_type rfind(basic_string_view v, size_type pos = npos) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    StringView const needle = "Quick";

    size_t const offset1 = sv.rfind(needle);
    EXPECT_THAT(offset1, 16);

    size_t const offset2 = sv.rfind(needle, StringView::npos);
    EXPECT_THAT(offset2, 16);

    size_t const offset3 = sv.rfind(needle, 21);
    EXPECT_THAT(offset3, 16);

    size_t const offset4 = sv.rfind(needle, 17);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.rfind(needle, 16);
    EXPECT_THAT(offset5, 16);

    size_t const offset6 = sv.rfind(needle, 15);
    EXPECT_THAT(offset6, 4);

    size_t const offset7 = sv.rfind(needle, 0);
    EXPECT_THAT(offset7, StringView::npos);

    StringView const needle2 = "The Quick Brown QuickX";

    size_t const offset8 = sv.rfind(needle2, StringView::npos);
    EXPECT_THAT(offset8, StringView::npos);
}

TEST(StringViewTest, RFindChar)
{
    // testing:
    // size_type rfind(CharT c, size_type pos = npos) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    size_t const offset1 = sv.rfind('Q');
    EXPECT_THAT(offset1, 16);

    size_t const offset2 = sv.rfind('Q', StringView::npos);
    EXPECT_THAT(offset2, 16);

    size_t const offset3 = sv.rfind('Q', 21);
    EXPECT_THAT(offset3, 16);

    size_t const offset4 = sv.rfind('Q', 16);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.rfind('Q', 15);
    EXPECT_THAT(offset5, 4);

    size_t const offset6 = sv.rfind('Q', 3);
    EXPECT_THAT(offset6, StringView::npos);

    StringView const sv2;

    size_t const offset7 = sv2.rfind('Q', StringView::npos);
    EXPECT_THAT(offset7, StringView::npos);
}

TEST(StringViewTest, RFindSizedCharSegment)
{
    // testing:
    // size_type rfind(CharT const* s, size_type pos, size_type count) const;

    StringView const sv = "The Quick Brown Quick";

    char const needle[] = "Quick Yellow Beard";

    size_t const offset1 = sv.rfind(needle, StringView::npos, 5);
    EXPECT_THAT(offset1, 16);

    size_t const offset2 = sv.rfind(needle, StringView::npos, 7);
    EXPECT_THAT(offset2, StringView::npos);

    size_t const offset3 = sv.rfind(needle, 21, 5);
    EXPECT_THAT(offset3, 16);

    size_t const offset4 = sv.rfind(needle, 17, 5);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.rfind(needle, 16, 5);
    EXPECT_THAT(offset5, 16);

    size_t const offset6 = sv.rfind(needle, 15, 5);
    EXPECT_THAT(offset6, 4);

    size_t const offset7 = sv.rfind(needle, 0, 5);
    EXPECT_THAT(offset7, StringView::npos);

    char const needle2[] = "The Quick Brown QuickX";

    size_t const offset8 = sv.rfind(needle2, StringView::npos, 21);
    EXPECT_THAT(offset8, 0);

    size_t const offset9 = sv.rfind(needle2, StringView::npos, 22);
    EXPECT_THAT(offset9, StringView::npos);
}

TEST(StringViewTest, RFindCharSegment)
{
    // testing:
    // size_type rfind(CharT const* s, size_type pos = npos) const;

    StringView const sv = "The Quick Brown Quick";

    char const needle[] = "Quick";

    size_t const offset1 = sv.rfind(needle);
    EXPECT_THAT(offset1, 16);

    size_t const offset2 = sv.rfind(needle, StringView::npos);
    EXPECT_THAT(offset2, 16);

    size_t const offset3 = sv.rfind(needle, 21);
    EXPECT_THAT(offset3, 16);

    size_t const offset4 = sv.rfind(needle, 17);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.rfind(needle, 16);
    EXPECT_THAT(offset5, 16);

    size_t const offset6 = sv.rfind(needle, 15);
    EXPECT_THAT(offset6, 4);

    size_t const offset7 = sv.rfind(needle, 0);
    EXPECT_THAT(offset7, StringView::npos);

    char const needle2[] = "The Quick Brown QuickX";

    size_t const offset8 = sv.rfind(needle2, StringView::npos);
    EXPECT_THAT(offset8, StringView::npos);
}

TEST(StringViewTest, FindFirstOfStringView)
{
    // testing:
    // size_type find_first_of(basic_string_view v, size_type pos = 0) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    StringView const needles = "nwQB";

    size_t const offset1 = sv.find_first_of(needles);
    EXPECT_THAT(offset1, 4);

    size_t const offset2 = sv.find_first_of(needles, 0);
    EXPECT_THAT(offset2, 4);

    size_t const offset3 = sv.find_first_of(needles, 4);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find_first_of(needles, 5);
    EXPECT_THAT(offset4, 10);

    size_t const offset5 = sv.find_first_of(needles, 11);
    EXPECT_THAT(offset5, 13);

    size_t const offset6 = sv.find_first_of(needles, 1000);
    EXPECT_THAT(offset6, StringView::npos);

    StringView const needles2;

    size_t const offset7 = sv.find_first_of(needles2, 0);
    EXPECT_THAT(offset7, StringView::npos);

    size_t const offset8 = sv.find_first_of(needles2, 1000);
    EXPECT_THAT(offset8, StringView::npos);
}

TEST(StringViewTest, FindFirstOfChar)
{
    // testing:
    // size_type find_first_of(CharT c, size_type pos = 0) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    size_t const offset1 = sv.find_first_of('Q');
    EXPECT_THAT(offset1, 4);

    size_t const offset2 = sv.find_first_of('Q', 0);
    EXPECT_THAT(offset2, 4);

    size_t const offset3 = sv.find_first_of('Q', 4);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find_first_of('Q', 5);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.find_first_of('Q', 17);
    EXPECT_THAT(offset5, StringView::npos);

    size_t const offset6 = sv.find_first_of('Q', 1000);
    EXPECT_THAT(offset6, StringView::npos);
}

TEST(StringViewTest, FindFirstOfSizedCharSegment)
{
    // testing:
    // size_type find_first_of(CharT const* s, size_type pos, size_type count) const;

    StringView const sv = "The Quick Brown Quick";

    char const needles[] = "nwQB The";

    size_t const offset1 = sv.find_first_of(needles, 0, 4);
    EXPECT_THAT(offset1, 4);

    size_t const offset2 = sv.find_first_of(needles, 0, 6);
    EXPECT_THAT(offset2, 0);

    size_t const offset3 = sv.find_first_of(needles, 4, 4);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find_first_of(needles, 5, 4);
    EXPECT_THAT(offset4, 10);

    size_t const offset5 = sv.find_first_of(needles, 11, 4);
    EXPECT_THAT(offset5, 13);

    size_t const offset6 = sv.find_first_of(needles, 1000, 4);
    EXPECT_THAT(offset6, StringView::npos);

    char const needles2[] = "";

    size_t const offset7 = sv.find_first_of(needles2, 0, 0);
    EXPECT_THAT(offset7, StringView::npos);

    size_t const offset8 = sv.find_first_of(needles2, 1000, 0);
    EXPECT_THAT(offset8, StringView::npos);
}

TEST(StringViewTest, FindFirstOfCharSegment)
{
    // testing:
    // size_type find_first_of(CharT const* s, size_type pos = 0) const;

    StringView const sv = "The Quick Brown Quick";

    char const needles[] = "nwQB";

    size_t const offset1 = sv.find_first_of(needles);
    EXPECT_THAT(offset1, 4);

    size_t const offset2 = sv.find_first_of(needles, 0);
    EXPECT_THAT(offset2, 4);

    size_t const offset3 = sv.find_first_of(needles, 4);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find_first_of(needles, 5);
    EXPECT_THAT(offset4, 10);

    size_t const offset5 = sv.find_first_of(needles, 11);
    EXPECT_THAT(offset5, 13);

    size_t const offset6 = sv.find_first_of(needles, 1000);
    EXPECT_THAT(offset6, StringView::npos);

    StringView const needles2;

    size_t const offset7 = sv.find_first_of(needles2, 0);
    EXPECT_THAT(offset7, StringView::npos);

    size_t const offset8 = sv.find_first_of(needles2, 1000);
    EXPECT_THAT(offset8, StringView::npos);
}

TEST(StringViewTest, FindLastOfStringView)
{
    // testing:
    // size_type find_first_of(basic_string_view v, size_type pos = 0) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    StringView const needles = "nwQB";

    size_t const offset1 = sv.find_last_of(needles);
    EXPECT_THAT(offset1, 16);

    size_t const offset2 = sv.find_last_of(needles, StringView::npos);
    EXPECT_THAT(offset2, 16);

    size_t const offset3 = sv.find_last_of(needles, 21);
    EXPECT_THAT(offset3, 16);

    size_t const offset4 = sv.find_last_of(needles, 16);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.find_last_of(needles, 15);
    EXPECT_THAT(offset5, 14);

    size_t const offset6 = sv.find_last_of(needles, 12);
    EXPECT_THAT(offset6, 10);

    size_t const offset7 = sv.find_last_of(needles, 9);
    EXPECT_THAT(offset7, 4);

    size_t const offset8 = sv.find_last_of(needles, 3);
    EXPECT_THAT(offset8, StringView::npos);

    StringView const sv2;

    size_t const offset9 = sv2.find_last_of(needles, StringView::npos);
    EXPECT_THAT(offset9, StringView::npos);

    StringView const needles2;

    size_t const offsetA = sv.find_last_of(needles2, StringView::npos);
    EXPECT_THAT(offsetA, StringView::npos);

    size_t const offsetB = sv.find_last_of(needles2, 0);
    EXPECT_THAT(offsetB, StringView::npos);

    size_t const offsetC = sv.find_last_of(needles2, 4);
    EXPECT_THAT(offsetC, StringView::npos);
}

TEST(StringViewTest, FindLastOfChar)
{
    // testing:
    // size_type find_first_of(CharT c, size_type pos = 0) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    size_t const offset1 = sv.find_last_of('Q');
    EXPECT_THAT(offset1, 16);

    size_t const offset2 = sv.find_last_of('Q', StringView::npos);
    EXPECT_THAT(offset2, 16);

    size_t const offset3 = sv.find_last_of('Q', 15);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find_last_of('Q', 3);
    EXPECT_THAT(offset4, StringView::npos);

    StringView const sv2;

    size_t const offset5 = sv2.find_last_of('Q', 3);
    EXPECT_THAT(offset5, StringView::npos);

    StringView const sv3 = "Q";

    size_t const offset6 = sv3.find_last_not_of('Q', 0);
    EXPECT_THAT(offset6, StringView::npos);
}

TEST(StringViewTest, FindLastOfSizedCharSegment)
{
    // testing:
    // size_type find_first_of(CharT const* s, size_type pos, size_type count) const;

    StringView const sv = "The Quick Brown Quick";

    char const needles[] = "nwQB ick";

    size_t const offset1 = sv.find_last_of(needles, StringView::npos, 4);
    EXPECT_THAT(offset1, 16);

    size_t const offset2 = sv.find_last_of(needles, StringView::npos, 6);
    EXPECT_THAT(offset2, 18);

    size_t const offset3 = sv.find_last_of(needles, 21, 4);
    EXPECT_THAT(offset3, 16);

    size_t const offset4 = sv.find_last_of(needles, 16, 4);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.find_last_of(needles, 15, 4);
    EXPECT_THAT(offset5, 14);

    size_t const offset6 = sv.find_last_of(needles, 12, 4);
    EXPECT_THAT(offset6, 10);

    size_t const offset7 = sv.find_last_of(needles, 9, 4);
    EXPECT_THAT(offset7, 4);

    size_t const offset8 = sv.find_last_of(needles, 3, 4);
    EXPECT_THAT(offset8, StringView::npos);

    char const needles2[] = "";

    size_t const offset9 = sv.find_last_of(needles2, StringView::npos, 0);
    EXPECT_THAT(offset9, StringView::npos);

    size_t const offsetA = sv.find_last_of(needles2, 0, 0);
    EXPECT_THAT(offsetA, StringView::npos);
}

TEST(StringViewTest, FindLastOfCharSegment)
{
    // testing:
    // size_type find_first_of(CharT const* s, size_type pos = 0) const;

    StringView const sv = "The Quick Brown Quick";

    char const needles[] = "nwQB";

    size_t const offset1 = sv.find_last_of(needles);
    EXPECT_THAT(offset1, 16);

    size_t const offset2 = sv.find_last_of(needles, StringView::npos);
    EXPECT_THAT(offset2, 16);

    size_t const offset3 = sv.find_last_of(needles, 21);
    EXPECT_THAT(offset3, 16);

    size_t const offset4 = sv.find_last_of(needles, 16);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.find_last_of(needles, 15);
    EXPECT_THAT(offset5, 14);

    size_t const offset6 = sv.find_last_of(needles, 12);
    EXPECT_THAT(offset6, 10);

    size_t const offset7 = sv.find_last_of(needles, 9);
    EXPECT_THAT(offset7, 4);

    size_t const offset8 = sv.find_last_of(needles, 3);
    EXPECT_THAT(offset8, StringView::npos);

    StringView const needles2;

    size_t const offset9 = sv.find_last_of(needles2, StringView::npos);
    EXPECT_THAT(offset9, StringView::npos);

    size_t const offsetA = sv.find_last_of(needles2, 0);
    EXPECT_THAT(offsetA, StringView::npos);

    size_t const offsetB = sv.find_last_of(needles2, 4);
    EXPECT_THAT(offsetB, StringView::npos);
}

TEST(StringViewTest, FindFirstNotOfStringView)
{
    // testing:
    // size_type find_first_not_of(basic_string_view v, size_type pos = 0) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    StringView const needles = "The uick ro";

    size_t const offset1 = sv.find_first_not_of(needles);
    EXPECT_THAT(offset1, 4);

    size_t const offset2 = sv.find_first_not_of(needles, 0);
    EXPECT_THAT(offset2, 4);

    size_t const offset3 = sv.find_first_not_of(needles, 4);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find_first_not_of(needles, 5);
    EXPECT_THAT(offset4, 10);

    size_t const offset5 = sv.find_first_not_of(needles, 11);
    EXPECT_THAT(offset5, 13);

    size_t const offset6 = sv.find_first_not_of(needles, 1000);
    EXPECT_THAT(offset6, StringView::npos);

    StringView const needles2;

    size_t const offset7 = sv.find_first_not_of(needles2, 0);
    EXPECT_THAT(offset7, 0);

    size_t const offset8 = sv.find_first_not_of(needles2, 1000);
    EXPECT_THAT(offset8, StringView::npos);
}

TEST(StringViewTest, FindFirstNotOfChar)
{
    // testing:
    // size_type find_first_not_of(CharT c, size_type pos = 0) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    size_t const offset1 = sv.find_first_not_of('T');
    EXPECT_THAT(offset1, 1);

    size_t const offset2 = sv.find_first_not_of('T', 0);
    EXPECT_THAT(offset2, 1);

    size_t const offset3 = sv.find_first_not_of('Q', 0);
    EXPECT_THAT(offset3, 0);

    size_t const offset4 = sv.find_first_not_of('Q', 4);
    EXPECT_THAT(offset4, 5);

    size_t const offset5 = sv.find_first_not_of('Q', 21);
    EXPECT_THAT(offset5, StringView::npos);

    size_t const offset6 = sv.find_first_not_of('Q', 1000);
    EXPECT_THAT(offset6, StringView::npos);
}

TEST(StringViewTest, FindFirstNotOfSizedCharSegment)
{
    // testing:
    // size_type find_first_not_of(CharT const* s, size_type pos, size_type count) const;

    StringView const sv = "The Quick Brown Quick";

    char const needles[] = "The uick ro QnwB";

    size_t const offset1 = sv.find_first_not_of(needles, 0, 11);
    EXPECT_THAT(offset1, 4);

    size_t const offset2 = sv.find_first_not_of(needles, 0, 13);
    EXPECT_THAT(offset2, 10);

    size_t const offset3 = sv.find_first_not_of(needles, 4, 11);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find_first_not_of(needles, 5, 11);
    EXPECT_THAT(offset4, 10);

    size_t const offset5 = sv.find_first_not_of(needles, 11, 11);
    EXPECT_THAT(offset5, 13);

    size_t const offset6 = sv.find_first_not_of(needles, 1000, 11);
    EXPECT_THAT(offset6, StringView::npos);

    char const needles2[] = "";

    size_t const offset7 = sv.find_first_not_of(needles2, 0, 0);
    EXPECT_THAT(offset7, 0);

    size_t const offset8 = sv.find_first_not_of(needles2, 1000, 0);
    EXPECT_THAT(offset8, StringView::npos);
}

TEST(StringViewTest, FindFirstNotOfCharSegment)
{
    // testing:
    // size_type find_first_not_of(CharT const* s, size_type pos = 0) const;

    StringView const sv = "The Quick Brown Quick";

    char const needles[] = "The uick ro";

    size_t const offset1 = sv.find_first_not_of(needles);
    EXPECT_THAT(offset1, 4);

    size_t const offset2 = sv.find_first_not_of(needles, 0);
    EXPECT_THAT(offset2, 4);

    size_t const offset3 = sv.find_first_not_of(needles, 4);
    EXPECT_THAT(offset3, 4);

    size_t const offset4 = sv.find_first_not_of(needles, 5);
    EXPECT_THAT(offset4, 10);

    size_t const offset5 = sv.find_first_not_of(needles, 11);
    EXPECT_THAT(offset5, 13);

    size_t const offset6 = sv.find_first_not_of(needles, 1000);
    EXPECT_THAT(offset6, StringView::npos);

    char const needles2[] = "";

    size_t const offset7 = sv.find_first_not_of(needles2, 0);
    EXPECT_THAT(offset7, 0);

    size_t const offset8 = sv.find_first_not_of(needles2, 1000);
    EXPECT_THAT(offset8, StringView::npos);
}

TEST(StringViewTest, FindLastNotOfStringView)
{
    // testing:
    // size_type find_last_not_of(basic_string_view v, size_type pos = npos) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    StringView const needles = "The uick ro";

    size_t const offset1 = sv.find_last_not_of(needles);
    EXPECT_THAT(offset1, 16);

    size_t const offset2 = sv.find_last_not_of(needles, StringView::npos);
    EXPECT_THAT(offset2, 16);

    size_t const offset3 = sv.find_last_not_of(needles, 21);
    EXPECT_THAT(offset3, 16);

    size_t const offset4 = sv.find_last_not_of(needles, 16);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.find_last_not_of(needles, 15);
    EXPECT_THAT(offset5, 14);

    size_t const offset6 = sv.find_last_not_of(needles, 12);
    EXPECT_THAT(offset6, 10);

    size_t const offset7 = sv.find_last_not_of(needles, 9);
    EXPECT_THAT(offset7, 4);

    size_t const offset8 = sv.find_last_not_of(needles, 3);
    EXPECT_THAT(offset8, StringView::npos);

    StringView const sv2;

    size_t const offset9 = sv2.find_last_not_of(needles, StringView::npos);
    EXPECT_THAT(offset9, StringView::npos);

    StringView const needles2;

    size_t const offsetA = sv.find_last_not_of(needles2, StringView::npos);
    EXPECT_THAT(offsetA, 20);

    size_t const offsetB = sv.find_last_not_of(needles2, 0);
    EXPECT_THAT(offsetB, 0);

    size_t const offsetC = sv.find_last_not_of(needles2, 4);
    EXPECT_THAT(offsetC, 4);
}

TEST(StringViewTest, FindLastNotOfChar)
{
    // testing:
    // size_type find_last_not_of(CharT c, size_type pos = npos) const noexcept;

    StringView const sv = "The Quick Brown Quick";

    size_t const offset1 = sv.find_last_not_of('k');
    EXPECT_THAT(offset1, 19);

    size_t const offset2 = sv.find_last_not_of('k', StringView::npos);
    EXPECT_THAT(offset2, 19);

    size_t const offset3 = sv.find_last_not_of('Q', StringView::npos);
    EXPECT_THAT(offset3, 20);

    size_t const offset4 = sv.find_last_not_of('Q', 16);
    EXPECT_THAT(offset4, 15);

    size_t const offset5 = sv.find_last_not_of('Q', 0);
    EXPECT_THAT(offset5, 0);

    StringView const sv2;

    size_t const offset6 = sv2.find_last_not_of('Q', 3);
    EXPECT_THAT(offset6, StringView::npos);

    StringView const sv3 = "Q";

    size_t const offset7 = sv3.find_last_not_of('Q', 0);
    EXPECT_THAT(offset7, StringView::npos);
}

TEST(StringViewTest, FindLastNotOfSizedCharSegment)
{
    // testing:
    // size_type find_last_not_of(CharT const* s, size_type pos, size_type count) const;

    StringView const sv = "The Quick Brown Quick";

    char const needles[] = "The uick ro QnwB";

    size_t const offset1 = sv.find_last_not_of(needles, StringView::npos, 11);
    EXPECT_THAT(offset1, 16);

    size_t const offset2 = sv.find_last_not_of(needles, StringView::npos, 13);
    EXPECT_THAT(offset2, 14);

    size_t const offset3 = sv.find_last_not_of(needles, 15, 11);
    EXPECT_THAT(offset3, 14);

    size_t const offset4 = sv.find_last_not_of(needles, 12, 11);
    EXPECT_THAT(offset4, 10);

    size_t const offset5 = sv.find_last_not_of(needles, 9, 11);
    EXPECT_THAT(offset5, 4);

    size_t const offset6 = sv.find_last_not_of(needles, 3, 11);
    EXPECT_THAT(offset6, StringView::npos);

    StringView const sv2;

    size_t const offset7 = sv2.find_last_not_of(needles, StringView::npos, 11);
    EXPECT_THAT(offset7, StringView::npos);

    char const needles2[] = "";

    size_t const offsetA = sv.find_last_not_of(needles2, StringView::npos, 0);
    EXPECT_THAT(offsetA, 20);

    size_t const offsetB = sv.find_last_not_of(needles2, 0, 0);
    EXPECT_THAT(offsetB, 0);
}

TEST(StringViewTest, FindLastNotOfCharSegment)
{
    // testing:
    // size_type find_last_not_of(CharT const* s, size_type pos = npos) const;

    StringView const sv = "The Quick Brown Quick";

    char const needles[] = "The uick ro";

    size_t const offset1 = sv.find_last_not_of(needles);
    EXPECT_THAT(offset1, 16);

    size_t const offset2 = sv.find_last_not_of(needles, StringView::npos);
    EXPECT_THAT(offset2, 16);

    size_t const offset3 = sv.find_last_not_of(needles, 21);
    EXPECT_THAT(offset3, 16);

    size_t const offset4 = sv.find_last_not_of(needles, 16);
    EXPECT_THAT(offset4, 16);

    size_t const offset5 = sv.find_last_not_of(needles, 15);
    EXPECT_THAT(offset5, 14);

    size_t const offset6 = sv.find_last_not_of(needles, 12);
    EXPECT_THAT(offset6, 10);

    size_t const offset7 = sv.find_last_not_of(needles, 9);
    EXPECT_THAT(offset7, 4);

    size_t const offset8 = sv.find_last_not_of(needles, 3);
    EXPECT_THAT(offset8, StringView::npos);

    StringView const sv2;

    size_t const offset9 = sv2.find_last_not_of(needles, StringView::npos);
    EXPECT_THAT(offset9, StringView::npos);

    char const needles2[] = "";

    size_t const offsetA = sv.find_last_not_of(needles2, StringView::npos);
    EXPECT_THAT(offsetA, 20);

    size_t const offsetB = sv.find_last_not_of(needles2, 0);
    EXPECT_THAT(offsetB, 0);

    size_t const offsetC = sv.find_last_not_of(needles2, 4);
    EXPECT_THAT(offsetC, 4);
}

TEST(StringViewTest, StreamOperator)
{
    // testing:
    // std::ostream& operator<<(std::ostream& os, StringView const& v);

    // Make sure to use a StringView that is not null-terminated.
    char const text[] = "The Fox Jumps";
    StringView const sv(text + 4, 3);

    std::ostringstream out;
    out << sv;
    EXPECT_THAT(out.str(), Eq("Fox"));
    out.str(std::string());

    // change padding

    out << std::setw(5);
    out << sv;
    EXPECT_THAT(out.str(), Eq("  Fox"));
    out.str(std::string());

    // std::setw() sets minimum size, so it may overflow
    out << std::setw(2);
    out << sv;
    EXPECT_THAT(out.str(), Eq("Fox"));
    out.str(std::string());

    // Setting to 0 ensures that no padding is being done
    out << std::setw(0);
    out << sv;
    EXPECT_THAT(out.str(), Eq("Fox"));
    out.str(std::string());

    // The behavior when width is <0 is implementation-defined
    out << std::setw(-1);
    out << sv;
    EXPECT_THAT(out.str(), Eq("Fox"));
    out.str(std::string());

    // ----

    // change alignment (std::left/right/internal)
    // these are sticky
    out << std::left;
    out << std::setw(6);
    out << sv;
    EXPECT_THAT(out.str(), Eq("Fox   "));
    out.str(std::string());

    out << std::setw(7);
    out << sv;
    EXPECT_THAT(out.str(), Eq("Fox    "));
    out.str(std::string());

    out << std::internal;
    out << std::setw(8);
    out << sv;
    EXPECT_THAT(out.str(), Eq("     Fox"));
    out.str(std::string());

    out << std::right;
    out << std::setw(9);
    out << sv;
    EXPECT_THAT(out.str(), Eq("      Fox"));
    out.str(std::string());

    // ----

    // change fill character
    // this is sticky
    out << std::setw(5);
    out << std::setfill('*');
    out << sv;
    EXPECT_THAT(out.str(), Eq("**Fox"));
    out.str(std::string());

    out << std::setw(6);
    out << sv;
    EXPECT_THAT(out.str(), Eq("***Fox"));
    out.str(std::string());
}

TEST(StringViewTest, ConstexprCreate)
{
    // Make sure that compilation in a constexpr context also works.
    constexpr StringView const sv1 = "The Quick Brown Fox";
    EXPECT_THAT(sv1, SizeIs(19));
    EXPECT_THAT(sv1.data(), "The Quick Brown Fox");

    constexpr char const* text3 = "The Fox";
    constexpr StringView const sv3(text3);
    EXPECT_THAT(sv3, SizeIs(7));
    EXPECT_THAT(sv3.data(), "The Fox");

    constexpr StringView sv4{"The"};
    EXPECT_THAT(sv4, SizeIs(3));
    EXPECT_THAT(sv4.data(), "The");
}

// GCC 5 has issues compiling "throw" statements within constant expressions.
// This makes these tests fail to compile, as they are both calling .substr().
#if defined(__GNUC__) && (__GNUC__ >= 6)
TEST(StringViewTest, ConstexprSubstr)
{
    constexpr StringView const sv1 = "The Quick Brown Fox";
    constexpr StringView const sv2 = sv1.substr(4, 5);
    EXPECT_THAT(sv2, SizeIs(5));
    EXPECT_THAT(sv2.data(), StartsWith("Quick"));
}

TEST(StringViewTest, ConstexprCompare)
{
    constexpr StringView const sv1 = "The Quick Brown Fox";
    constexpr StringView const sv2 = "Is The Quick Brown Fox Awake?";

    constexpr int res = sv2.compare(3, 19, sv1);
    EXPECT_EQ(res, 0);
}
#endif
