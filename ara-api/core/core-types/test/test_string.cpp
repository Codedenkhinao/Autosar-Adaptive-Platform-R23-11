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

#include "ara/core/string.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <string>
#include <cstring>

using ::testing::Eq;
using ::testing::Ne;
using ::testing::Lt;
using ::testing::StrEq;
using ::testing::IsEmpty;

// A simple string class that implicitly converts to ara::core::StringView
namespace
{

class MyText
{
    char* mText;

public:
    explicit MyText(char const* text)
        : mText(strdup(text))
    { }

    ~MyText()
    {
        free(mText);
    }

    MyText(MyText const&) = delete;
    MyText(MyText&&) = delete;
    MyText& operator=(MyText const&) = delete;
    MyText& operator=(MyText&&) = delete;

    operator ara::core::StringView() const noexcept
    {
        return mText;
    }
};

}  // namespace

TEST(StringTest, TypeIsAvailableAndCompilable)
{
    ara::core::String s;

    SUCCEED();
}

TEST(StringTest, DefaultConstructor)
{
    ara::core::String s;

    ASSERT_THAT(s, IsEmpty());
    ASSERT_THAT(s, Eq(""));
}

TEST(StringTest, ConstructFromStringView)
{
    ara::core::StringView const sv = "my stringview";

    ara::core::String const s(sv);

    ASSERT_THAT(s, Eq("my stringview"));
}

TEST(StringTest, ConstructFromTypeConvertibleToStringView)
{
    char const text[] = "my array";

    ara::core::String const s(text);

    ASSERT_THAT(s, Eq("my array"));
}

TEST(StringTest, ConstructFromTypeConvertibleToStringViewPart)
{
    char const text[] = "my array";

    ara::core::String const s(text, 3, 5);

    ASSERT_THAT(s, Eq("array"));
}

TEST(StringTest, ConstructFromStdString)
{
    std::string const std = "my string";

    ara::core::String const s(std);

    ASSERT_THAT(s, Eq("my string"));
}

TEST(StringTest, AssignStandard)
{
    ara::core::String s;
    s.assign("my text", 7);

    ASSERT_THAT(s, Eq("my text"));
}

TEST(StringTest, AssignFromStringView)
{
    ara::core::StringView const sv = "my stringview";

    ara::core::String s;
    s.assign(sv);

    ASSERT_THAT(s, Eq("my stringview"));
}

TEST(StringTest, AssignFromStringViewPart)
{
    ara::core::StringView const sv = "my stringview";

    ara::core::String s;
    s.assign(sv, 3, 6);

    ASSERT_THAT(s, Eq("string"));
}

TEST(StringTest, AppendStandard)
{
    ara::core::String s = "test ";
    s.append("my text");

    ASSERT_THAT(s, Eq("test my text"));
}

TEST(StringTest, AppendStringView)
{
    ara::core::StringView const sv = "my stringview";

    ara::core::String s = "test ";
    s.append(sv);

    ASSERT_THAT(s, Eq("test my stringview"));
}

TEST(StringTest, AppendStringViewPart)
{
    char const text[] = "my char array";

    ara::core::String s = "test ";
    s.append(text, 3, 4);

    ASSERT_THAT(s, Eq("test char"));
}

TEST(StringTest, CopyAssignStdString)
{
    std::string const std = "my string";

    ara::core::String s;
    s = std;

    ASSERT_THAT(s, Eq("my string"));
}

// TEST(StringTest, MoveAssignStdString)

TEST(StringTest, CopyAssignStringView)
{
    ara::core::StringView const sv = "my stringview";

    ara::core::String s;
    s = sv;

    ASSERT_THAT(s, Eq("my stringview"));
}

TEST(StringTest, AppendOperatorChar)
{
    ara::core::String s = "test ";
    s += 'x';

    ASSERT_THAT(s, Eq("test x"));
}

TEST(StringTest, AppendOperatorStringView)
{
    ara::core::StringView const sv = "my stringview";

    ara::core::String s = "test ";
    s += sv;

    ASSERT_THAT(s, Eq("test my stringview"));
}

TEST(StringTest, ImplicitConversionToStringView)
{
    ara::core::String s = "my string";

    ara::core::StringView sv = s;

    ASSERT_THAT(sv, Eq("my string"));
}

TEST(StringTest, InsertStandard)
{
    ara::core::String s = "test !";
    s.insert(5, "text");

    ASSERT_THAT(s, Eq("test text!"));
}

TEST(StringTest, InsertStringView)
{
    ara::core::StringView const sv = "stringview";

    ara::core::String s = "test !";
    s.insert(5, sv);

    ASSERT_THAT(s, Eq("test stringview!"));
}

TEST(StringTest, InsertStringViewPart)
{
    char const text[] = "a char array";

    ara::core::String s = "test !";
    s.insert(5, text, 2, 4);

    ASSERT_THAT(s, Eq("test char!"));
}

TEST(StringTest, ReplaceStandard)
{
    ara::core::String s = "test stuff!";
    s.replace(5, 5, "code");

    ASSERT_THAT(s, Eq("test code!"));
}

TEST(StringTest, ReplaceStringView)
{
    ara::core::StringView const sv = "stringview";

    ara::core::String s = "test stuff!";
    s.replace(5, 5, sv);

    ASSERT_THAT(s, Eq("test stringview!"));
}

TEST(StringTest, ReplaceStringViewPart)
{
    char const text[] = "a char array";

    ara::core::String s = "test stuff!";
    s.replace(5, 5, text, 2, 4);

    ASSERT_THAT(s, Eq("test char!"));
}

TEST(StringTest, ReplaceViaIterators)
{
    ara::core::StringView const sv = "stringview";

    ara::core::String s = "test stuff!";
    ara::core::String::const_iterator i1 = s.begin() + 5;
    ara::core::String::const_iterator i2 = s.begin() + 10;
    s.replace(i1, i2, sv);

    ASSERT_THAT(s, Eq("test stringview!"));
}

TEST(StringTest, CompareStandard)
{
    ara::core::String s1 = "string";
    ASSERT_THAT(s1.compare("string"), Eq(0));

    ASSERT_THAT(s1.compare(1, 3, "trip", 0, 3), Eq(0));
}

TEST(StringTest, CompareWithStringView)
{
    ara::core::StringView const sv = "stringview";

    ara::core::String s1 = "string";
    ASSERT_THAT(s1.compare(sv), Lt(0));
}

TEST(StringTest, ComparePartWithStringView)
{
    ara::core::StringView const sv = "string";

    ara::core::String s1 = "a string var";
    ASSERT_THAT(s1.compare(2, 6, sv), Eq(0));
}

TEST(StringTest, ComparePartWithStringViewPart)
{
    MyText text("text with string seq");

    ara::core::String s1 = "a string var";
    ASSERT_THAT(s1.compare(2, 6, text, 10, 6), Eq(0));
}

TEST(StringTest, FindStandard)
{
    ara::core::String const s = "some string value";

    ASSERT_THAT(s.find('t'), Eq(6));
    ASSERT_THAT(s.rfind('t'), Eq(6));
    ASSERT_THAT(s.find_first_of('t'), Eq(6));
    ASSERT_THAT(s.find_first_not_of('t'), Eq(0));
    ASSERT_THAT(s.find_last_of('t'), Eq(6));
    ASSERT_THAT(s.find_last_not_of('t'), Eq(16));
}

TEST(StringTest, FindStringView)
{
    ara::core::StringView const sv = "string";

    ara::core::String const s = "some string value";

    ASSERT_THAT(s.find(sv), Eq(5));
}

TEST(StringTest, RFindStringView)
{
    ara::core::StringView const sv = "string";

    ara::core::String const s = "some string value";

    ASSERT_THAT(s.rfind(sv), Eq(5));
}

TEST(StringTest, FindFirstOfStringView)
{
    ara::core::StringView const sv = "tv";

    ara::core::String const s = "some string value";

    ASSERT_THAT(s.find_first_of(sv), Eq(6));
    ASSERT_THAT(s.find_first_of(sv, 6), Eq(6));
    ASSERT_THAT(s.find_first_of(sv, 7), Eq(12));
    ASSERT_THAT(s.find_first_of(sv, 13), Eq(ara::core::String::npos));
}

TEST(StringTest, FindLastOfStringView)
{
    ara::core::StringView const sv = "tv";

    ara::core::String const s = "some string value";

    ASSERT_THAT(s.find_last_of(sv), Eq(12));
    ASSERT_THAT(s.find_last_of(sv, 11), Eq(6));
    ASSERT_THAT(s.find_last_of(sv, 5), Eq(ara::core::String::npos));
}

TEST(StringTest, FindFirstNotOfStringView)
{
    ara::core::StringView const sv = "some ring alu";

    ara::core::String const s = "some string value";

    ASSERT_THAT(s.find_first_not_of(sv), Eq(6));
}

TEST(StringTest, FindLastNotOfStringView)
{
    ara::core::StringView const sv = "some ring alu";

    ara::core::String const s = "some string value";

    ASSERT_THAT(s.find_last_not_of(sv), Eq(12));
}

TEST(StringTest, GlobalComparisonOperatorsWork)
{
    ara::core::String s1;
    ara::core::String s2;
    ASSERT_THAT(s1, Eq(s2));

    ara::core::String s3 = "hello";
    ASSERT_THAT(s1, Ne(s3));
}

TEST(StringTest, ToStringWorks)
{
    ara::core::String s = std::to_string(42);
    ASSERT_THAT(s, Eq("42"));
}

TEST(StringTest, ToStreamWorks)
{
    ara::core::String s = "The Quick Brown Fox";

    std::ostringstream out;
    out << s;
    std::string result = out.str();

    ASSERT_THAT(result, Eq("The Quick Brown Fox"));
}

TEST(StringTest, SwapOverloadWorks)
{
    ara::core::String s1 = "The Quick Brown Fox";
    ara::core::String s2 = "Jumps Over the Lazy Dog";

    using std::swap;
    swap(s1, s2);

    ASSERT_THAT(s1, Eq("Jumps Over the Lazy Dog"));
    ASSERT_THAT(s2, Eq("The Quick Brown Fox"));
}
