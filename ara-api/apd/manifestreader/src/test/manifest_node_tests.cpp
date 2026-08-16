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

#include "apd/manifestreader/parse_manifest.h"
#include "apd/manifestreader/manifestreader_error_domain.h"

#include "ara/core/vector.h"
#include "ara/core/string.h"
#include "ara/core/optional.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <iostream>
#include <fstream>

using ::testing::Eq;

namespace
{

struct ComplexArrayStruct
{
    ara::core::String name;
    uint64_t value;
};

struct SampleStruct
{
    bool b;
    double d;
    ara::core::String s;
};

struct NestedStruct
{
    bool b;
    SampleStruct nested;
};

struct OptionalStruct
{
    uint64_t number;
    ara::core::Optional<bool> optBool;
};

struct StructWithArray
{
    ara::core::String name;
    ara::core::Vector<SampleStruct> vec;
};

}  // namespace

MR_HEADER(ComplexArrayStruct)
    MR_FIELD("name", name)
    MR_FIELD("value", value)
MR_FOOTER

MR_HEADER(SampleStruct)
    MR_FIELD("b", b)
    MR_FIELD("d", d)
    MR_FIELD("s", s)
MR_FOOTER

MR_HEADER(NestedStruct)
    MR_FIELD("boolField", b)
    MR_FIELD("nestedField", nested)
MR_FOOTER

MR_HEADER(OptionalStruct)
    MR_FIELD("number", number)
    MR_OPTIONAL_FIELD("flag", optBool)
MR_FOOTER

MR_HEADER(StructWithArray)
    MR_FIELD("name", name)
    MR_FIELD("nestedArray", vec)
MR_FOOTER

namespace apd
{
namespace manifestreader
{
namespace test
{

class ManifestNodeTest : public ::testing::Test
{
public:
    static void SetUpTestCase()
    {
        manifest_
            = "{                          \
            \"hello\": \"world\",               \
            \"t\": true ,                       \
            \"f\": false,                       \
            \"n\": -1,                          \
            \"i\": 123,                         \
            \"pi\": 3.1416,                     \
            \"inside\": {                       \
                \"inside_again\": {             \
                    \"end\": \"bugs\",          \
                    \"tt\": true,               \
                    \"ff\": false,              \
                    \"nn\": null,               \
                    \"ii\": 123,                \
                    \"float\": 3.1416           \
                },                              \
                \"simple_arr\":[1, 2, 3],       \
                \"string_arr\":[                \
                    \"LineOne\",                \
                    \"LineTwo\"                 \
                ],                              \
                \"arr\":[                       \
                    {                           \
                        \"name\": \"value1\",   \
                        \"value\": 58           \
                    },                          \
                    {                           \
                        \"name\": \"value2\",   \
                        \"value\": 554          \
                    }                           \
                ],                              \
                \"empty_arr\":[ ]               \
            }                                   \
        }";
    }

    static void TearDownTestCase()
    { }

protected:
    static ara::core::String manifest_;
};
ara::core::String ManifestNodeTest::manifest_;

TEST_F(ManifestNodeTest, SimpleGetString_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto stringRes = manifest->GetValue<ara::core::String>("hello");
    ASSERT_TRUE(stringRes.HasValue());
    ASSERT_THAT(stringRes.Value(), "world");
}

TEST_F(ManifestNodeTest, SimpleGetString_WrongKey_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto stringRes = manifest->GetValue<ara::core::String>("hello2");
    ASSERT_FALSE(stringRes.HasValue());
    ASSERT_THAT(stringRes.Error(), ManifestReaderErrc::kKeyNotFound);
}

TEST_F(ManifestNodeTest, SimpleGetString_WrongType_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto stringRes = manifest->GetValue<ara::core::String>("t");
    ASSERT_FALSE(stringRes.HasValue());
    ASSERT_THAT(stringRes.Error(), ManifestReaderErrc::kInvalidTypeRequested);
}

TEST_F(ManifestNodeTest, GetInsideString_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto stringRes = manifest->GetValue<ara::core::String>("inside.inside_again.end");
    ASSERT_TRUE(stringRes.HasValue());
    ASSERT_THAT(stringRes.Value(), "bugs");
}

TEST_F(ManifestNodeTest, GetInsideString_WrongKey_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    ara::core::Vector<ara::core::String> testPaths = {
        "inside.again.end",
        "inside.inside_again.more",
        "inside.inside_again.",
        "inside/inside_again/more",
        "/inside/inside_again/more",
        ".inside.inside_again.more",
    };

    for (size_t i = 0; i < testPaths.size(); i++) {
        auto stringRes = manifest->GetValue<ara::core::String>(testPaths[i]);
        ASSERT_FALSE(stringRes.HasValue());
        ASSERT_THAT(stringRes.Error(), ManifestReaderErrc::kKeyNotFound);
    }
}

TEST_F(ManifestNodeTest, GetInsideString_WrongType_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto stringRes = manifest->GetValue<ara::core::String>("inside.inside_again.ff");
    ASSERT_FALSE(stringRes.HasValue());
    ASSERT_THAT(stringRes.Error(), ManifestReaderErrc::kInvalidTypeRequested);
}

TEST_F(ManifestNodeTest, SimpleGetUint_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<uint64_t>("i");
    ASSERT_TRUE(res.HasValue());
    ASSERT_THAT(res.Value(), 123);
}

TEST_F(ManifestNodeTest, SimpleGetUint_WrongKey_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<uint64_t>("ii");
    ASSERT_FALSE(res.HasValue());
    ASSERT_THAT(res.Error(), ManifestReaderErrc::kKeyNotFound);
}

TEST_F(ManifestNodeTest, SimpleGetUint_WrongType_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<uint64_t>("n");
    ASSERT_FALSE(res.HasValue());
    ASSERT_THAT(res.Error(), ManifestReaderErrc::kInvalidTypeRequested);
}

TEST_F(ManifestNodeTest, SimpleGetInt_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<int64_t>("n");
    ASSERT_TRUE(res.HasValue());
    ASSERT_THAT(res.Value(), -1);
}

TEST_F(ManifestNodeTest, SimpleGetInt_WrongKey_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<int64_t>("nn");
    ASSERT_FALSE(res.HasValue());
    ASSERT_THAT(res.Error(), ManifestReaderErrc::kKeyNotFound);
}

TEST_F(ManifestNodeTest, SimpleGetInt_WrongType_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<int64_t>("pi");
    ASSERT_FALSE(res.HasValue());
    ASSERT_THAT(res.Error(), ManifestReaderErrc::kInvalidTypeRequested);
}

TEST_F(ManifestNodeTest, SimpleGetDouble_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<double>("pi");
    ASSERT_TRUE(res.HasValue());
    ASSERT_THAT(res.Value(), 3.1416);
}

TEST_F(ManifestNodeTest, SimpleGetDouble_WrongKey_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<double>("nn");
    ASSERT_FALSE(res.HasValue());
    ASSERT_THAT(res.Error(), ManifestReaderErrc::kKeyNotFound);
}

TEST_F(ManifestNodeTest, SimpleGetDouble_WrongType_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<double>("t");
    ASSERT_FALSE(res.HasValue());
    ASSERT_THAT(res.Error(), ManifestReaderErrc::kInvalidTypeRequested);
}

TEST_F(ManifestNodeTest, SimpleGetBool_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    {
        auto res = manifest->GetValue<bool>("t");
        ASSERT_TRUE(res.HasValue());
        ASSERT_THAT(res.Value(), true);
    }

    {
        auto res = manifest->GetValue<bool>("f");
        ASSERT_TRUE(res.HasValue());
        ASSERT_THAT(res.Value(), false);
    }
}

TEST_F(ManifestNodeTest, SimpleGetBool_WrongKey_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<bool>("nn");
    ASSERT_FALSE(res.HasValue());
    ASSERT_THAT(res.Error(), ManifestReaderErrc::kKeyNotFound);
}

TEST_F(ManifestNodeTest, SimpleGetBool_WrongType_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<bool>("pi");
    ASSERT_FALSE(res.HasValue());
    ASSERT_THAT(res.Error(), ManifestReaderErrc::kInvalidTypeRequested);
}

TEST_F(ManifestNodeTest, IterateSimpleArr_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->Iterate("inside.arr", [](ManifestNode const& node) {
        auto strRes = node.GetValue<ara::core::String>("name");
        ASSERT_TRUE(strRes.HasValue());
        auto numRes = node.GetValue<int64_t>("value");
        ASSERT_TRUE(numRes.HasValue());

        bool isValue1 = strRes.Value() == "value1";

        if (isValue1) {
            ASSERT_TRUE(strRes.Value() == "value1");
            ASSERT_TRUE(numRes.Value() == 58);
        } else {
            ASSERT_TRUE(strRes.Value() == "value2");
            ASSERT_TRUE(numRes.Value() == 554);
        }
    });

    ASSERT_TRUE(res.HasValue());
}

TEST_F(ManifestNodeTest, IntArrayIterate_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    ara::core::Vector<int64_t> expectedResult = {1, 2, 3};
    std::size_t expectedResultIndex = 0;

    auto res = manifest->ArrayIterate("inside.simple_arr");
    ASSERT_TRUE(res.HasValue());
    for (auto& v : res.Value()) {
        ASSERT_TRUE(v.GetInt() == expectedResult[expectedResultIndex]);
        expectedResultIndex++;
    }
}

TEST_F(ManifestNodeTest, StringArrayIterate_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    ara::core::Vector<ara::core::String> expectedResult = {"LineOne", "LineTwo"};
    std::size_t expectedResultIndex = 0;

    auto res = manifest->ArrayIterate("inside.string_arr");
    ASSERT_TRUE(res.HasValue());
    for (auto& v : res.Value()) {
        ASSERT_TRUE(v.GetString() == expectedResult[expectedResultIndex]);
        expectedResultIndex++;
    }
}

TEST_F(ManifestNodeTest, ComplexArrayIterate_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    ara::core::Vector<ComplexArrayStruct> expectedResult = {
        {"value1", 58},
        {"value2", 554},
    };
    std::size_t expectedResultIndex = 0;

    auto res = manifest->ArrayIterate("inside.arr");
    ASSERT_TRUE(res.HasValue());
    for (auto& v : res.Value()) {
        for (auto& ob : v.GetObject()) {
            std::string key = ob.name.GetString();
            if (key == "name")
                ASSERT_THAT(ob.value.GetString(), expectedResult[expectedResultIndex].name);
            else
                ASSERT_THAT(ob.value.GetInt(), expectedResult[expectedResultIndex].value);
        }
        expectedResultIndex++;
    }
}

TEST_F(ManifestNodeTest, EmptyArrayIterate_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->ArrayIterate("inside.empty_arr");
    for (auto& v : res.Value()) {
        (void)v;
        // Empty array
    }
}

TEST_F(ManifestNodeTest, IterateSimpleArr_WrongKey_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->Iterate("inside.arrrrrr", [](ManifestNode const& node) {
        (void)node;
        FAIL();
    });

    ASSERT_FALSE(res.HasValue());
    ASSERT_THAT(res.Error(), ManifestReaderErrc::kKeyNotFound);
}

TEST_F(ManifestNodeTest, IterateSimpleArr_WrongType_FAIL)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->Iterate("inside.inside_again", [](ManifestNode const& node) {
        (void)node;
        FAIL();
    });

    ASSERT_FALSE(res.HasValue());
    ASSERT_THAT(res.Error(), ManifestReaderErrc::kInvalidTypeRequested);
}

TEST_F(ManifestNodeTest, GetStringThroughArray_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<ara::core::String>("inside.arr[1].name");
    ASSERT_TRUE(res.HasValue());
    ASSERT_THAT(res.Value(), "value2");
}

TEST_F(ManifestNodeTest, GetSimpleIntArray_Iterate_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    int expectedResult = 1;

    auto res = manifest->Iterate("inside.simple_arr", [&expectedResult](ManifestNode const& node) {
        auto intRes = node.GetValue<int64_t>("");

        ASSERT_TRUE(intRes.HasValue());
        ASSERT_TRUE(intRes.Value() == expectedResult);
        expectedResult++;
    });

    ASSERT_TRUE(res.HasValue());
}

TEST_F(ManifestNodeTest, GetSimpleStringArray_Iterate_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    ara::core::Vector<ara::core::String> expectedResult = {"LineOne", "LineTwo"};
    int expectedResultIndex = 0;

    auto res = manifest->Iterate("inside.string_arr", [expectedResult, &expectedResultIndex](ManifestNode const& node) {
        auto dataRes = node.GetValue<ara::core::String>("");

        ASSERT_TRUE(dataRes.HasValue());
        ASSERT_TRUE(dataRes.Value() == expectedResult[expectedResultIndex]);
        expectedResultIndex++;
    });

    ASSERT_TRUE(res.HasValue());
}

TEST_F(ManifestNodeTest, GetSimpleStringArray_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    ara::core::Vector<ara::core::String> expectedResult = {"LineOne", "LineTwo"};

    auto res = manifest->GetArray<ara::core::String>("inside.string_arr");
    ASSERT_TRUE(res.HasValue());
    ASSERT_THAT(res.Value(), expectedResult);
}

TEST_F(ManifestNodeTest, GetSimpleIntArray_SUCCESS)
{
    auto manifestRes = ParseManifest(ManifestNodeTest::manifest_);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    ara::core::Vector<int64_t> expectedResult = {1, 2, 3};

    auto res = manifest->GetArray<int64_t>("inside.simple_arr");
    ASSERT_TRUE(res.HasValue());
    ASSERT_THAT(res.Value(), expectedResult);
}

TEST_F(ManifestNodeTest, GetSampleStruct_SUCCESS)
{
    ara::core::String man
        = "{                  \
        \"arr\": [                              \
            {                                   \
                \"b\": true,                    \
                \"d\": 1.0,                     \
                \"s\": \"mnmn\"                 \
            },                                  \
            {                                   \
                \"b\": false,                   \
                \"d\": 1.1,                     \
                \"s\": \"AAAA\"                 \
            }                                   \
        ]                                       \
    }";

    auto manifestRes = ParseManifest(man);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    ara::core::Vector<SampleStruct> expectedResult = {
        {true, 1.0, "mnmn"},
        {false, 1.1, "AAAA"},
    };

    auto res = manifest->GetValue<SampleStruct>("arr/0");
    ASSERT_TRUE(res.HasValue());
    ASSERT_THAT(res.Value().b, expectedResult[0].b);
    ASSERT_THAT(res.Value().d, expectedResult[0].d);
    ASSERT_THAT(res.Value().s, expectedResult[0].s);

    res = manifest->GetValue<SampleStruct>("arr/1");
    ASSERT_TRUE(res.HasValue());
    ASSERT_THAT(res.Value().b, expectedResult[1].b);
    ASSERT_THAT(res.Value().d, expectedResult[1].d);
    ASSERT_THAT(res.Value().s, expectedResult[1].s);
}

TEST_F(ManifestNodeTest, GetSampleStructArray_SUCCESS)
{
    ara::core::String man
        = "{                  \
        \"arr\": [                              \
            {                                   \
                \"b\": true,                    \
                \"d\": 1.0,                     \
                \"s\": \"mnmn\"                 \
            },                                  \
            {                                   \
                \"b\": false,                   \
                \"d\": 1.1,                     \
                \"s\": \"AAAA\"                 \
            }                                   \
        ]                                       \
    }";

    auto manifestRes = ParseManifest(man);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    ara::core::Vector<SampleStruct> expectedResult = {
        {true, 1.0, "mnmn"},
        {false, 1.1, "AAAA"},
    };

    auto res = manifest->GetArray<SampleStruct>("arr");
    ASSERT_TRUE(res.HasValue());
    ASSERT_THAT(res.Value()[0].b, expectedResult[0].b);
    ASSERT_THAT(res.Value()[0].d, expectedResult[0].d);
    ASSERT_THAT(res.Value()[0].s, expectedResult[0].s);

    ASSERT_THAT(res.Value()[1].b, expectedResult[1].b);
    ASSERT_THAT(res.Value()[1].d, expectedResult[1].d);
    ASSERT_THAT(res.Value()[1].s, expectedResult[1].s);
}

TEST_F(ManifestNodeTest, GetOptionalStruct_SUCCESS)
{
    ara::core::String man
        = "{       \
        \"struct\": {                \
            \"flag\": true,          \
            \"number\": 2            \
        },                           \
        \"struct2\": {               \
            \"number\": 4            \
        }                            \
    }";

    auto manifestRes = ParseManifest(man);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<OptionalStruct>("struct");

    ASSERT_TRUE(res.HasValue());
    auto value = std::move(res).Value();

    ASSERT_THAT(value.number, 2);
    ASSERT_TRUE(value.optBool.has_value());
    ASSERT_THAT(value.optBool, true);

    res = manifest->GetValue<OptionalStruct>("struct2");
    ASSERT_TRUE(res.HasValue());
    value = std::move(res).Value();

    ASSERT_THAT(value.number, 4);
    ASSERT_FALSE(value.optBool.has_value());
}

TEST_F(ManifestNodeTest, GetCustomComplexStruct_SUCCESS)
{
    ara::core::String man
        = "{                                    \
        \"struct\": {                           \
            \"boolField\": true,                \
            \"nestedField\": {                  \
                \"b\": false,                   \
                \"d\": 36.6,                    \
                \"s\": \"test_string_value\"    \
            }                                   \
        }                                       \
    }";

    auto manifestRes = ParseManifest(man);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<NestedStruct>("struct");

    ASSERT_TRUE(res.HasValue());
    auto value = std::move(res).Value();

    ASSERT_THAT(value.b, true);
    ASSERT_THAT(value.nested.b, false);
    ASSERT_THAT(value.nested.d, 36.6);
    ASSERT_THAT(value.nested.s, "test_string_value");
}

TEST_F(ManifestNodeTest, GetStructWithArray_SUCCESS)
{
    ara::core::String man
        = "{                                    \
        \"struct\": {                           \
            \"name\": \"struct\",               \
            \"nestedArray\": [                  \
                {                               \
                    \"b\": true,                \
                    \"d\": 1.0,                 \
                    \"s\": \"mnmn\"             \
                },                              \
                {                               \
                    \"b\": false,               \
                    \"d\": 1.1,                 \
                    \"s\": \"AAAA\"             \
                }                               \
            ]                                   \
        }                                       \
    }";

    ara::core::Vector<SampleStruct> expectedResult = {
        {true, 1.0, "mnmn"},
        {false, 1.1, "AAAA"},
    };

    auto manifestRes = ParseManifest(man);
    ASSERT_TRUE(manifestRes.HasValue());
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<StructWithArray>("struct");

    ASSERT_TRUE(res.HasValue());
    auto value = std::move(res).Value();

    ASSERT_THAT(value.name, "struct");
    ASSERT_THAT(value.vec.size(), 2);
    ASSERT_THAT(value.vec[0].b, expectedResult[0].b);
    ASSERT_THAT(value.vec[0].d, expectedResult[0].d);
    ASSERT_THAT(value.vec[0].s, expectedResult[0].s);
    ASSERT_THAT(value.vec[1].b, expectedResult[1].b);
    ASSERT_THAT(value.vec[1].d, expectedResult[1].d);
    ASSERT_THAT(value.vec[1].s, expectedResult[1].s);
}

}  // namespace test
}  // namespace manifestreader
}  // namespace apd
