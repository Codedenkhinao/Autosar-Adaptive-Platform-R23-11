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

#include <algorithm>
#include <fstream>
#include <iostream>
#include <list>
#include <stdio.h>
#include <type_traits>

#include "ara/per/test/per_base_test.h"

#include "ara/per/key_value_storage.h"
#include "ara/per/byte.h"
#include "ara/per/manifestaccess/serializer.h"
#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/manifestaccess/test_manifests.h"

#include "ara/per/test/file/file_helper.h"

using ara::core::String;
using ara::core::Vector;

using ara::per::OpenKeyValueStorage;
using ara::per::DefaultTestManifest;
using ara::per::FileHelper;
using ara::per::ScopedFile;

constexpr std::uint32_t arrayElementsCnt = 5;

template <typename T>
class Serializer
{ };

struct SimpleFieldsStruct
{
    explicit SimpleFieldsStruct(std::int8_t i8, std::int32_t i32, float f, String str)
        : int8Field(i8)
        , int32Field(i32)
        , floatField(f)
        , strField(str)
    { }
    SimpleFieldsStruct()
        : int8Field(0)
        , int32Field(0)
        , floatField(0.0f)
        , strField("")
    { }
    std::int8_t int8Field;
    std::int32_t int32Field;
    float floatField;
    String strField;
};

struct NestedFieldsStruct
{
    explicit NestedFieldsStruct(SimpleFieldsStruct nested, std::int32_t i32, String str)
        : nestedField(nested)
        , int32Field(i32)
        , stringField(str)
    { }
    NestedFieldsStruct()
        : nestedField(SimpleFieldsStruct())
        , int32Field(0)
        , stringField(""){};
    SimpleFieldsStruct nestedField;
    std::int32_t int32Field;
    String stringField;
};

BEGIN_SERIALIZE_INFO(SimpleFieldsStruct)
FIELD("int8Field", int8Field);
FIELD("int32Field", int32Field);
FIELD("floatField", floatField);
FIELD("stringField", strField);
END_SERIALIZE_INFO

BEGIN_SERIALIZE_INFO(NestedFieldsStruct)
FIELD("nestedField", nestedField);
FIELD("int32Field", int32Field);
FIELD("stringField", stringField);
END_SERIALIZE_INFO

#if 0
TEST(KVSTests, simple_struct)
{
    SimpleFieldsStruct test(5, 1234567890, 0.123456, "asdf");
    String key("test_key");

    const String tc_name = ::testing::UnitTest::GetInstance()->current_test_info()->name();
    DefaultTestManifest manifest;
    String db_name(tc_name + ".json");
    ScopedFile file(db_name);

    auto result = OpenKeyValueStorage(db_name);
    EXPECT_TRUE(result);
    auto db = std::move(result).Value();

    auto res = db->SetValue(key, test);
    EXPECT_TRUE(res);
    db->SyncToStorage();

    SimpleFieldsStruct dsTest;
    auto dsRes = db->GetValue(key, dsTest);
    EXPECT_TRUE(dsRes);

    EXPECT_EQ(test.int8Field, dsTest.int8Field);
    EXPECT_EQ(test.int32Field, dsTest.int32Field);
    EXPECT_EQ(test.floatField, dsTest.floatField);
    EXPECT_EQ(test.strField, dsTest.strField);
}

TEST(KVSTests, nested_struct)
{
    SimpleFieldsStruct nested(5, 1234567890, 0.123456, "asdf");
    NestedFieldsStruct testNested(nested, 6, "abcd");
    String key("test_key");

    const String tc_name = ::testing::UnitTest::GetInstance()->current_test_info()->name();
    DefaultTestManifest manifest;
    String db_name(tc_name + ".json");
    ScopedFile file(db_name);

    auto result = OpenKeyValueStorage(db_name);
    EXPECT_TRUE(result);
    auto db = std::move(result).Value();

    auto res = db->SetValue(key, testNested);
    EXPECT_TRUE(res);
    db->SyncToStorage();

    NestedFieldsStruct dsTest;
    auto dsRes = db->GetValue(key, dsTest);
    EXPECT_TRUE(dsRes);

    EXPECT_EQ(testNested.nestedField.int8Field, dsTest.nestedField.int8Field);
    EXPECT_EQ(testNested.nestedField.int32Field, dsTest.nestedField.int32Field);
    EXPECT_EQ(testNested.nestedField.floatField, dsTest.nestedField.floatField);
    EXPECT_EQ(testNested.nestedField.strField, dsTest.nestedField.strField);
    EXPECT_EQ(testNested.stringField, dsTest.stringField);
    EXPECT_EQ(testNested.int32Field, dsTest.int32Field);
}

TEST(KVSTests, array_simple_struct)
{
    Vector<SimpleFieldsStruct> testVect;
    Vector<SimpleFieldsStruct> resVect;
    for (std::uint32_t i = 0; i < arrayElementsCnt; i++) {
        String str = "test_" + std::to_string(i);
        testVect.emplace_back(SimpleFieldsStruct(i, i << 16, 0.01, str));
    }
    String key("test_key");

    const String tc_name = ::testing::UnitTest::GetInstance()->current_test_info()->name();
    DefaultTestManifest manifest;
    String db_name(tc_name + ".json");
    ScopedFile file(db_name);

    auto result = OpenKeyValueStorage(db_name);
    EXPECT_TRUE(result);
    auto db = std::move(result).Value();

    auto res = db->SetValue(key, testVect);
    EXPECT_TRUE(res);
    db->SyncToStorage();

    SimpleFieldsStruct dsTest;
    auto dsRes = db->GetValue(key, resVect);
    EXPECT_TRUE(dsRes);

    for (std::uint32_t i = 0; i < arrayElementsCnt; i++) {
        EXPECT_EQ(testVect[i].int8Field, resVect[i].int8Field);
        EXPECT_EQ(testVect[i].int32Field, resVect[i].int32Field);
        EXPECT_EQ(testVect[i].floatField, resVect[i].floatField);
        EXPECT_EQ(testVect[i].strField, resVect[i].strField);
    }
}

TEST(KVSTests, array_nested_struct)
{
    Vector<NestedFieldsStruct> testVect;
    Vector<NestedFieldsStruct> resVect;
    for (std::uint32_t i = 0; i < arrayElementsCnt; i++) {
        String str = "test_" + std::to_string(i);
        SimpleFieldsStruct simpleStruct(i * 10, i, 1.234, str);
        testVect.emplace_back(NestedFieldsStruct(simpleStruct, i << 16, str + "_nested"));
    }
    String key("test_key");

    const String tc_name = ::testing::UnitTest::GetInstance()->current_test_info()->name();
    DefaultTestManifest manifest;
    String db_name(tc_name + ".json");
    ScopedFile file(db_name);

    auto result = OpenKeyValueStorage(db_name);
    EXPECT_TRUE(result);
    auto db = std::move(result).Value();

    auto res = db->SetValue(key, testVect);
    EXPECT_TRUE(res);
    db->SyncToStorage();

    SimpleFieldsStruct dsTest;
    auto dsRes = db->GetValue(key, resVect);
    EXPECT_TRUE(dsRes);

    for (std::uint32_t i = 0; i < arrayElementsCnt; i++) {
        EXPECT_EQ(testVect[i].nestedField.int8Field, resVect[i].nestedField.int8Field);
        EXPECT_EQ(testVect[i].nestedField.int32Field, resVect[i].nestedField.int32Field);
        EXPECT_EQ(testVect[i].nestedField.floatField, resVect[i].nestedField.floatField);
        EXPECT_EQ(testVect[i].nestedField.strField, resVect[i].nestedField.strField);
        EXPECT_EQ(testVect[i].stringField, resVect[i].stringField);
        EXPECT_EQ(testVect[i].int32Field, resVect[i].int32Field);
    }
}
#endif
