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

/// @file
/// @brief Test cases for the KVS type implementation

#include "ara/per/test/per_base_test.h"
#include "gmock/gmock.h"

#include "ara/per/key_value_storage.h"
#include "ara/per/kvstype/kvs_type.h"

#include "ara/per/test/file/file_helper.h"

using ara::core::Vector;
using ara::per::kvstype::KvsType;

namespace ara
{
namespace per
{

struct KvsTypeTest : test::PerBaseTest
{ };

TEST_F(KvsTypeTest, uint8)
{
    KvsType uint8(static_cast<std::uint8_t>(255));
    EXPECT_EQ(uint8.GetType(), KvsType::Type::kUInt8);

    auto value = uint8.GetUInt();
    ASSERT_TRUE(value);
    EXPECT_EQ(value.Value(), 255u);
}

TEST_F(KvsTypeTest, uint16)
{
    KvsType uint16(static_cast<std::uint16_t>(12323));
    EXPECT_EQ(uint16.GetType(), KvsType::Type::kUInt16);

    auto value = uint16.GetUInt();
    ASSERT_TRUE(value);
    EXPECT_EQ(value.Value(), 12323u);
}

TEST_F(KvsTypeTest, uint32)
{
    KvsType uint32(static_cast<std::uint32_t>(12323123));
    EXPECT_EQ(uint32.GetType(), KvsType::Type::kUInt32);

    auto value = uint32.GetUInt();
    ASSERT_TRUE(value);
    EXPECT_EQ(value.Value(), 12323123u);
}

TEST_F(KvsTypeTest, uint64)
{
    KvsType uint64(static_cast<std::uint64_t>(12323123232332));
    EXPECT_EQ(uint64.GetType(), KvsType::Type::kUInt64);

    auto value = uint64.GetUInt64();
    ASSERT_TRUE(value);
    EXPECT_EQ(value.Value(), 12323123232332u);
}

TEST_F(KvsTypeTest, sint8)
{
    KvsType int8(static_cast<std::int8_t>(-123));
    EXPECT_EQ(int8.GetType(), KvsType::Type::kSInt8);

    auto value = int8.GetSInt();
    ASSERT_TRUE(value);
    EXPECT_EQ(value.Value(), -123);
}

TEST_F(KvsTypeTest, sint16)
{
    KvsType int16(static_cast<std::int16_t>(-12323));
    EXPECT_EQ(int16.GetType(), KvsType::Type::kSInt16);

    auto value = int16.GetSInt();
    ASSERT_TRUE(value);
    EXPECT_EQ(value.Value(), -12323);
}

TEST_F(KvsTypeTest, sint32)
{
    KvsType int32(static_cast<std::int32_t>(-12323123));
    EXPECT_EQ(int32.GetType(), KvsType::Type::kSInt32);

    auto value = int32.GetSInt();
    ASSERT_TRUE(value);
    EXPECT_EQ(value.Value(), -12323123);
}

TEST_F(KvsTypeTest, sint64)
{
    KvsType int64(static_cast<std::int64_t>(-12323123232332));
    EXPECT_EQ(int64.GetType(), KvsType::Type::kSInt64);

    auto value = int64.GetSInt64();
    ASSERT_TRUE(value);
    EXPECT_EQ(value.Value(), -12323123232332);
}

TEST_F(KvsTypeTest, boolean)
{
    KvsType boolean(true);
    EXPECT_EQ(boolean.GetType(), KvsType::Type::kBoolean);

    auto value = boolean.GetBool();
    ASSERT_TRUE(value);
    EXPECT_TRUE(value.Value());
}

TEST_F(KvsTypeTest, int8_array)
{
    KvsType int_array(std::int8_t(1));
    EXPECT_TRUE(int_array.AddArrayItem(std::int8_t(2)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int8_t(3)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int8_t(4)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int8_t(5)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int8_t(6)));

    const Vector<std::int8_t> expected_result = {1, 2, 3, 4, 5, 6};

    auto result = int_array.GetArray<std::int8_t>();
    ASSERT_TRUE(result);

    Vector<std::int8_t> actual_result = std::move(result).Value();
    EXPECT_EQ(expected_result, actual_result);
}

TEST_F(KvsTypeTest, int16_array)
{
    KvsType int_array(std::int16_t(1000));
    EXPECT_TRUE(int_array.AddArrayItem(std::int16_t(2000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int16_t(3000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int16_t(4000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int16_t(5000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int16_t(6000)));

    const Vector<std::int16_t> expected_result = {1000, 2000, 3000, 4000, 5000, 6000};

    auto result = int_array.GetArray<std::int16_t>();
    ASSERT_TRUE(result);

    Vector<std::int16_t> actual_result = std::move(result).Value();
    EXPECT_EQ(expected_result, actual_result);
}

TEST_F(KvsTypeTest, int32_array)
{
    KvsType int_array(std::int32_t(1000));
    EXPECT_TRUE(int_array.AddArrayItem(std::int32_t(2000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int32_t(3000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int32_t(4000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int32_t(5000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int32_t(600000)));

    const Vector<std::int32_t> expected_result = {1000, 2000, 3000, 4000, 5000, 600000};

    auto result = int_array.GetArray<std::int32_t>();
    ASSERT_TRUE(result);

    Vector<std::int32_t> actual_result = std::move(result).Value();
    EXPECT_EQ(expected_result, actual_result);
}

TEST_F(KvsTypeTest, int64_array)
{
    KvsType int_array(std::int64_t(1000));
    EXPECT_TRUE(int_array.AddArrayItem(std::int64_t(2000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int64_t(3000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int64_t(4000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int64_t(5000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::int64_t(60000000000)));

    const Vector<std::int64_t> expected_result = {1000, 2000, 3000, 4000, 5000, 60000000000};

    auto result = int_array.GetArray<std::int64_t>();
    ASSERT_TRUE(result);

    Vector<std::int64_t> actual_result = std::move(result).Value();
    EXPECT_EQ(expected_result, actual_result);
}

TEST_F(KvsTypeTest, uint8_array)
{
    KvsType int_array(std::uint8_t(1));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint8_t(2)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint8_t(3)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint8_t(4)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint8_t(5)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint8_t(6)));

    const Vector<std::uint8_t> expected_result = {1, 2, 3, 4, 5, 6};

    auto result = int_array.GetArray<std::uint8_t>();
    ASSERT_TRUE(result);

    Vector<std::uint8_t> actual_result = std::move(result).Value();
    EXPECT_EQ(expected_result, actual_result);
}

TEST_F(KvsTypeTest, uint16_array)
{
    KvsType int_array(std::uint16_t(1000));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint16_t(2000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint16_t(3000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint16_t(4000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint16_t(5000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint16_t(6000)));

    const Vector<std::uint16_t> expected_result = {1000, 2000, 3000, 4000, 5000, 6000};

    auto result = int_array.GetArray<std::uint16_t>();
    ASSERT_TRUE(result);

    Vector<std::uint16_t> actual_result = std::move(result).Value();
    EXPECT_EQ(expected_result, actual_result);
}

TEST_F(KvsTypeTest, uint32_array)
{
    KvsType int_array(std::uint32_t(1000));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint32_t(2000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint32_t(3000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint32_t(4000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint32_t(5000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint32_t(600000)));

    const Vector<std::uint32_t> expected_result = {1000, 2000, 3000, 4000, 5000, 600000};

    auto result = int_array.GetArray<std::uint32_t>();
    ASSERT_TRUE(result);

    Vector<std::uint32_t> actual_result = std::move(result).Value();
    EXPECT_EQ(expected_result, actual_result);
}

TEST_F(KvsTypeTest, uint64_array)
{
    KvsType int_array(std::uint64_t(1000));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint64_t(2000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint64_t(3000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint64_t(4000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint64_t(5000)));
    EXPECT_TRUE(int_array.AddArrayItem(std::uint64_t(60000000000)));

    const Vector<std::uint64_t> expected_result = {1000, 2000, 3000, 4000, 5000, 60000000000};

    auto result = int_array.GetArray<std::uint64_t>();
    ASSERT_TRUE(result);

    Vector<std::uint64_t> actual_result = std::move(result).Value();
    EXPECT_EQ(expected_result, actual_result);
}

TEST_F(KvsTypeTest, bool_array)
{
    KvsType int_array(static_cast<bool>(true));
    EXPECT_TRUE(int_array.AddArrayItem(static_cast<bool>(true)));
    EXPECT_TRUE(int_array.AddArrayItem(static_cast<bool>(false)));
    EXPECT_TRUE(int_array.AddArrayItem(static_cast<bool>(true)));

    const Vector<bool> expected_result = {true, true, false, true};

    auto result = int_array.GetArray<bool>();
    ASSERT_TRUE(result);

    Vector<bool> actual_result = std::move(result).Value();
    EXPECT_EQ(expected_result, actual_result);
}

TEST_F(KvsTypeTest, float_array)
{
    KvsType int_array(static_cast<float>(1.0));
    EXPECT_TRUE(int_array.AddArrayItem(static_cast<float>(2.0)));
    EXPECT_TRUE(int_array.AddArrayItem(static_cast<float>(3.0)));
    EXPECT_TRUE(int_array.AddArrayItem(static_cast<float>(-4.0)));

    const Vector<float> expected_result = {1.0, 2.0, 3.0, -4.0};

    auto result = int_array.GetArray<float>();
    ASSERT_TRUE(result);

    Vector<float> actual_result = std::move(result).Value();

    EXPECT_FLOAT_EQ(actual_result.at(0), expected_result.at(0));
    EXPECT_FLOAT_EQ(actual_result.at(1), expected_result.at(1));
    EXPECT_FLOAT_EQ(actual_result.at(2), expected_result.at(2));
    EXPECT_FLOAT_EQ(actual_result.at(3), expected_result.at(3));
}

TEST_F(KvsTypeTest, double_array)
{
    KvsType int_array(static_cast<double>(1.0));
    EXPECT_TRUE(int_array.AddArrayItem(static_cast<double>(2.0)));
    EXPECT_TRUE(int_array.AddArrayItem(static_cast<double>(3.0)));
    EXPECT_TRUE(int_array.AddArrayItem(static_cast<double>(-4.0)));

    const Vector<double> expected_result = {1.0, 2.0, 3.0, -4.0};

    auto result = int_array.GetArray<double>();
    ASSERT_TRUE(result);

    Vector<double> actual_result = std::move(result).Value();

    EXPECT_DOUBLE_EQ(actual_result.at(0), expected_result.at(0));
    EXPECT_DOUBLE_EQ(actual_result.at(1), expected_result.at(1));
    EXPECT_DOUBLE_EQ(actual_result.at(2), expected_result.at(2));
    EXPECT_DOUBLE_EQ(actual_result.at(3), expected_result.at(3));
}

TEST_F(KvsTypeTest, logState)
{
    // arrange
    KvsType simpleType{static_cast<std::int8_t>(-123)};
    simpleType.SetKey("DebugTesting");
    ::testing::internal::CaptureStdout();

    // act
    simpleType.LogState();

    // assert
    const auto actual = ::testing::internal::GetCapturedStdout();
    EXPECT_THAT(actual, ::testing::HasSubstr("========== KVS Object =========="));
    EXPECT_THAT(actual, ::testing::HasSubstr("m_key: DebugTesting"));
    EXPECT_THAT(actual, ::testing::HasSubstr("m_checksum: 0"));
    EXPECT_THAT(actual, ::testing::HasSubstr("m_status: 0"));
    EXPECT_THAT(actual, ::testing::HasSubstr("m_internal_type: sint8"));
    EXPECT_THAT(actual, ::testing::HasSubstr("m_documentation: "));
    EXPECT_THAT(actual, ::testing::HasSubstr("objects: 1"));
    EXPECT_THAT(actual, ::testing::HasSubstr("internal_value_.GetSize(): 1"));
    EXPECT_THAT(actual, ::testing::HasSubstr("========== end of object =========="));
}

struct KVSTypeTest_IncorrectUsage : test::PerBaseTest
{ };

TEST_F(KVSTypeTest_IncorrectUsage, wrong_type_int)
{
    KvsType test_int(static_cast<std::int32_t>(1234));
    EXPECT_FALSE(test_int.GetFloat());
    EXPECT_FALSE(test_int.GetDouble());
    EXPECT_FALSE(test_int.GetString());
    EXPECT_FALSE(test_int.GetBool());
    EXPECT_TRUE(test_int.GetSInt());
    EXPECT_FALSE(test_int.GetUInt());
}

TEST_F(KVSTypeTest_IncorrectUsage, wrong_type_float)
{
    KvsType test_float(static_cast<float>(1234.567));
    EXPECT_TRUE(test_float.GetFloat());
    EXPECT_TRUE(test_float.GetDouble());
    EXPECT_FALSE(test_float.GetString());
    EXPECT_FALSE(test_float.GetBool());
    EXPECT_FALSE(test_float.GetUInt());
    EXPECT_FALSE(test_float.GetSInt());
}

TEST_F(KVSTypeTest_IncorrectUsage, wrong_type_double)
{
    KvsType test_double(static_cast<double>(1234.567));
    EXPECT_TRUE(test_double.GetFloat());
    EXPECT_TRUE(test_double.GetDouble());
    EXPECT_FALSE(test_double.GetString());
    EXPECT_FALSE(test_double.GetBool());
    EXPECT_FALSE(test_double.GetUInt());
    EXPECT_FALSE(test_double.GetSInt());
}

TEST_F(KVSTypeTest_IncorrectUsage, wrong_type_string)
{
    KvsType test_string(ara::core::String("test_string"));
    EXPECT_FALSE(test_string.GetFloat());
    EXPECT_FALSE(test_string.GetDouble());
    EXPECT_TRUE(test_string.GetString());
    EXPECT_FALSE(test_string.GetBool());
    EXPECT_FALSE(test_string.GetUInt());
    EXPECT_FALSE(test_string.GetSInt());
    EXPECT_TRUE(test_string.GetString());
}

TEST_F(KVSTypeTest_IncorrectUsage, wrong_type_uint)
{
    KvsType test_unit(static_cast<std::uint32_t>(123));
    EXPECT_FALSE(test_unit.GetFloat());
    EXPECT_FALSE(test_unit.GetDouble());
    EXPECT_FALSE(test_unit.GetString());
    EXPECT_FALSE(test_unit.GetBool());
    EXPECT_TRUE(test_unit.GetUInt());
    EXPECT_FALSE(test_unit.GetSInt());
    EXPECT_FALSE(test_unit.GetString());
}

struct KVSSerializerTests : test::PerBaseTest
{ };

TEST_F(KVSSerializerTests, simple_integer_test)
{
    KvsType test(123456);
    test.SetKey("TestKey");

    // Serialize a KVS type
    auto serialized = test.SerializeKvsData();
    ASSERT_TRUE(serialized);

    // Construct the type again from the serialized string
    auto test2 = KvsType::DeSerializeKvsData(serialized.Value());
    ASSERT_TRUE(test2);

    // Serialize one more time, the results should be same
    auto serialized2 = test2.Value().SerializeKvsData();
    ASSERT_TRUE(serialized2);

    EXPECT_EQ(serialized.Value(), serialized2.Value());
}

TEST_F(KVSSerializerTests, array_test)
{
    Vector<std::int32_t> testdata{1, 2, 3, 4, 5, 100, 12345678};

    KvsType test;
    test.StoreArray(testdata);
    test.SetKey("TestKey");

    // Serialize a KVS type
    auto serialized = test.SerializeKvsData();
    ASSERT_TRUE(serialized);

    // Construct the type again from the serialized string
    auto test2 = KvsType::DeSerializeKvsData(serialized.Value());
    ASSERT_TRUE(test2);

    // Serialize one more time, the results should be same
    auto serialized2 = test2.Value().SerializeKvsData();
    ASSERT_TRUE(serialized2);

    EXPECT_EQ(serialized.Value(), serialized2.Value());
}

TEST_F(KVSSerializerTests, complex_type_test)
{
    KvsType mainLevel;
    mainLevel.SetKey("main");

    KvsType subInteger(1);
    subInteger.SetKey("subint");

    KvsType subObject;
    subObject.SetKey("subobj");

    KvsType subsubInteger(2);
    subsubInteger.SetKey("subsub");

    EXPECT_TRUE(subObject.AddArrayItem(subsubInteger));
    EXPECT_TRUE(mainLevel.AddArrayItem(subInteger));
    EXPECT_TRUE(mainLevel.AddArrayItem(subObject));

    auto serialized = mainLevel.SerializeKvsData();
    ASSERT_TRUE(serialized);

    // Serialize one more time, the results should be same
    auto deserialized = KvsType::DeSerializeKvsData(serialized.Value());
    ASSERT_TRUE(deserialized);

    auto serialized2 = deserialized.Value().SerializeKvsData();
    ASSERT_TRUE(serialized2);

    EXPECT_EQ(serialized.Value(), serialized2.Value());
}

}  // namespace per
}  // namespace ara
