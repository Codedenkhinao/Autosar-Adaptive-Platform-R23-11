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

#include "gtest/gtest.h"

#include "ara/per/key_value_storage.h"
#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/test_helpers/manifest_data.h"

#include "ara/core/utility.h"

#include "ara/per/test/file/file_helper.h"

#include "ara/per/test/per_base_test.h"

using ara::core::String;
using ara::core::Vector;

constexpr auto kKeyUInt8Name = "key-uint8";
constexpr auto kKeyUInt16Name = "key-uint16";
constexpr auto kKeyUInt32Name = "key-uint32";
constexpr auto kKeyUInt64Name = "key-uint64";

constexpr auto kKeyInt8Name = "key-int8";
constexpr auto kKeyInt16Name = "key-int16";
constexpr auto kKeyInt32Name = "key-int32";
constexpr auto kKeyInt64Name = "key-int64";

constexpr auto kKeyBoolName = "key-bool";
constexpr auto kKeyStringName = "key-string";

constexpr auto kKeyFloatName = "key-float";
constexpr auto kKeyDoubleName = "key-double";

constexpr uint8_t kKeyUInt8Value = static_cast<uint8_t>(240);
constexpr uint16_t kKeyUInt16Value = static_cast<uint16_t>(2400);
constexpr uint32_t kKeyUInt32Value = static_cast<uint32_t>(240000);
constexpr uint64_t kKeyUInt64Value = static_cast<uint64_t>(240000000000);

constexpr int8_t kKeyInt8Value = static_cast<int8_t>(-110);
constexpr int16_t kKeyInt16Value = static_cast<int16_t>(-2400);
constexpr int32_t kKeyInt32Value = static_cast<int32_t>(-240000);
constexpr int64_t kKeyInt64Value = static_cast<int64_t>(-240000000000);

constexpr bool kKeyBoolValue = true;
constexpr auto kKeyStringValue = "hello world!";

constexpr float kKeyFloatValue = 1.234567f;
constexpr double kKeyDoubleValue = 1.234567;

namespace ara
{
namespace per
{

struct KVSApiTests : test::PerBaseTest
{
public:
    KVSApiTests()
    { }

    template <class T>
    bool InitDBWithVector(ara::core::Vector<T> const& data)
    {
        auto result = OpenKeyValueStorage(manifestData_.specifier_);
        if (!result) {
            return false;
        }

        auto db = std::move(result).Value();
        db->RemoveAllKeys();
        return db->SetValue(String("key-" + GetTestCaseName()), data).HasValue() && db->SyncToStorage().HasValue();
    }

    template <class T>
    bool ReadVectorFromDB(ara::core::Vector<T>& data_read)
    {
        auto result = OpenKeyValueStorage(manifestData_.specifier_);
        if (!result) {
            return false;
        }

        auto data = result.Value()->GetValue<ara::core::Vector<T>>(String("key-" + GetTestCaseName()));
        if (data.HasValue()) {
            data_read = data.Value();
            return true;
        }

        return false;
    }

    template <typename T>
    void TestVectors(ara::core::Vector<T> const& expected_vector)
    {
        typename std::remove_reference<decltype(expected_vector)>::type temp_type;
        typename std::remove_const<decltype(temp_type)>::type result_vector{};

        ScopedFile file(manifestData_.uri_);
        bool initDBres = InitDBWithVector(expected_vector);
        ASSERT_TRUE(initDBres);
        ASSERT_TRUE(ReadVectorFromDB(result_vector));
        EXPECT_EQ(result_vector, expected_vector);
    }

    template <class T>
    ara::core::Result<T> GetVectorFromDB()
    {
        auto result = OpenKeyValueStorage(manifestData_.specifier_);
        return result ? result.Value()->GetValue<T>(String("key-" + GetTestCaseName()))
                      : ara::core::Result<T>::FromError(result.Error());
    }

    template <class T>
    void TestVectorsWithResult(const T& expected_vector)
    {
        typename std::remove_reference<decltype(expected_vector)>::type temp_type;
        using vector_t = typename std::remove_const<decltype(temp_type)>::type;

        ScopedFile file(manifestData_.uri_);

        bool initDBres = InitDBWithVector(expected_vector);
        ASSERT_TRUE(initDBres);
        auto result = GetVectorFromDB<vector_t>();
        ASSERT_TRUE(result);
        EXPECT_TRUE(result.Value() == expected_vector);
    }

    template <class T>
    void TestEmptyVector()
    {
        ScopedFile file(manifestData_.uri_);

        const Vector<T> empty_vector{};
        bool initDBres = InitDBWithVector(empty_vector);
        ASSERT_FALSE(initDBres);
    }

    bool CreateTestDatabase(ara::core::InstanceSpecifier specifier)
    {
        auto result = OpenKeyValueStorage(specifier);
        if (!result) {
            return false;
        }

        auto db = std::move(result).Value();

        db->RemoveAllKeys();

        db->SetValue(kKeyUInt8Name, kKeyUInt8Value);
        db->SetValue(kKeyUInt16Name, kKeyUInt16Value);
        db->SetValue(kKeyUInt32Name, kKeyUInt32Value);
        db->SetValue(kKeyUInt64Name, kKeyUInt64Value);

        db->SetValue(kKeyInt8Name, kKeyInt8Value);
        db->SetValue(kKeyInt16Name, kKeyInt16Value);
        db->SetValue(kKeyInt32Name, kKeyInt32Value);
        db->SetValue(kKeyInt64Name, kKeyInt64Value);

        db->SetValue(kKeyBoolName, kKeyBoolValue);
        db->SetValue(kKeyStringName, String(kKeyStringValue));

        db->SetValue(kKeyFloatName, kKeyFloatValue);
        db->SetValue(kKeyDoubleName, kKeyDoubleValue);

        return db->SyncToStorage().HasValue();
    }

    void SetUp() override
    {
        manifestData_ = ara::per::ManifestData(ara::core::InstanceSpecifier("ara/port/simple"),
            false,
            "database",
            "database.json",
            128,
            8192,
            1,
            "",
            testFileInitData,
            false,
            false,
            0,
            0,
            "",
            "",
            "",
            "");

        manifest_.AccessInstance().AddData(manifestData_);
    }

    void TearDown() override
    { }

    String GetTestCaseName()
    {
        return ::testing::UnitTest::GetInstance()->current_test_info()->name();
    }

protected:
    DefaultTestManifest manifest_;
    ara::per::ManifestData manifestData_;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
};

TEST_F(KVSApiTests, vector_byte)
{
    Vector<ara::core::Byte> expected_vector;
    for (uint8_t i = 0; i < 10; ++i) {
        expected_vector.push_back(ara::core::Byte{i});
    }

    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_uint8)
{
    const Vector<uint8_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xff};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_uint8_result)
{
    const Vector<uint8_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xff};
    TestVectorsWithResult(expected_vector);
}

TEST_F(KVSApiTests, vector_uint16)
{
    const Vector<uint16_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15000, 65535};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_uint16_result)
{
    const Vector<uint16_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15000, 65535};
    TestVectorsWithResult(expected_vector);
}

TEST_F(KVSApiTests, vector_uint32)
{
    const Vector<uint32_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15000, 65535, 4294967295};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_uint32_result)
{
    const Vector<uint32_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15000, 65535, 4294967295};
    TestVectorsWithResult(expected_vector);
}

TEST_F(KVSApiTests, vector_uint64)
{
    const Vector<uint64_t> expected_vector{
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15000, 65535, 4294967295, 18446744073709551615UL};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_uint64_result)
{
    const Vector<uint64_t> expected_vector{
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15000, 65535, 4294967295, 18446744073709551615UL};
    TestVectorsWithResult(expected_vector);
}

TEST_F(KVSApiTests, vector_int8)
{
    const Vector<int8_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -127};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_int8_result)
{
    const Vector<int8_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -127};
    TestVectorsWithResult(expected_vector);
}

TEST_F(KVSApiTests, vector_int16)
{
    const Vector<int16_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -15000};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_int16_result)
{
    const Vector<int16_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -15000};
    TestVectorsWithResult(expected_vector);
}

TEST_F(KVSApiTests, vector_int32)
{
    const Vector<int32_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -15000};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_int32_result)
{
    const Vector<int32_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -15000};
    TestVectorsWithResult(expected_vector);
}

TEST_F(KVSApiTests, vector_int64)
{
    const Vector<int64_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -15000, -65534444445444};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_int64_result)
{
    const Vector<int64_t> expected_vector{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -15000, -65534444445444};
    TestVectorsWithResult(expected_vector);
}

TEST_F(KVSApiTests, vector_bool)
{
    const Vector<bool> expected_vector{true, false, true, true, true, false};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_bool_result)
{
    const Vector<bool> expected_vector{true, false, true, true, true, false};
    TestVectorsWithResult(expected_vector);
}

TEST_F(KVSApiTests, vector_string)
{
    const Vector<String> expected_vector{"quick", "fox", "jumped", "over", "lazy", "dog"};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_string_result)
{
    const Vector<String> expected_vector{"quick", "fox", "jumped", "over", "lazy", "dog"};
    TestVectorsWithResult(expected_vector);
}

TEST_F(KVSApiTests, vector_float)
{
    const Vector<float> expected_vector{0.0, 0.1, 100.0, 40000.0};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_float_result)
{
    const Vector<float> expected_vector{0.0, 0.1, 100.0, 40000.0};
    TestVectorsWithResult(expected_vector);
}

TEST_F(KVSApiTests, vector_double)
{
    const Vector<double> expected_vector{0.0, 0.1, 100.0, 40000.0, 12345678910112.0};
    TestVectors(expected_vector);
}

TEST_F(KVSApiTests, vector_double_result)
{
    const Vector<double> expected_vector{0.0, 0.1, 100.0, 40000.0, 12345678910112.0};
    TestVectorsWithResult(expected_vector);
}

/*TEST_F(KVSApiTests, empty_vector_string)
{
    TestEmptyVector<String>();
}

TEST_F(KVSApiTests, empty_vector_int)
{
    TestEmptyVector<int>();
}

TEST_F(KVSApiTests, empty_vector_uint)
{
    TestEmptyVector<unsigned>();
}

TEST_F(KVSApiTests, empty_vector_float)
{
    TestEmptyVector<float>();
}

TEST_F(KVSApiTests, empty_vector_double)
{
    TestEmptyVector<double>();
}

TEST_F(KVSApiTests, empty_vector_bool)
{
    TestEmptyVector<bool>();
}
*/
// Basic test
TEST_F(KVSApiTests, SimpleReadWrite)
{
    ScopedFile dbfile(manifestData_.uri_);

    auto result = OpenKeyValueStorage(manifestData_.specifier_);
    ASSERT_TRUE(result);
    auto db = std::move(result).Value();

    const String stringValue("MyStoredValue");
    db->SetValue("TestKey", stringValue);

    auto retval = db->GetValue<String>("TestKey");
    EXPECT_TRUE(retval.HasValue());
    EXPECT_EQ(retval.Value(), stringValue);
}

// Write supported basic files to a single database
TEST_F(KVSApiTests, writeSupportedValuesToADatabase)
{
    ScopedFile dbfile(manifestData_.uri_);

    // Step one, create a database
    ASSERT_TRUE(CreateTestDatabase(manifestData_.specifier_));

    // Step two, check the read values.
    auto result = OpenKeyValueStorage(manifestData_.specifier_);
    ASSERT_TRUE(result);

    auto db = std::move(result).Value();

    auto u8 = db->GetValue<uint8_t>(kKeyUInt8Name);
    EXPECT_TRUE(u8.HasValue());
    EXPECT_EQ(u8.Value(), kKeyUInt8Value);

    auto u16 = db->GetValue<uint16_t>(kKeyUInt16Name);
    EXPECT_TRUE(u16.HasValue());
    EXPECT_EQ(u16.Value(), kKeyUInt16Value);

    auto u32 = db->GetValue<uint32_t>(kKeyUInt32Name);
    EXPECT_TRUE(u32.HasValue());
    EXPECT_EQ(u32.Value(), kKeyUInt32Value);

    auto u64 = db->GetValue<uint64_t>(kKeyUInt64Name);
    EXPECT_TRUE(u64.HasValue());
    EXPECT_EQ(u64.Value(), kKeyUInt64Value);

    auto s8 = db->GetValue<int8_t>(kKeyInt8Name);
    EXPECT_TRUE(s8.HasValue());
    EXPECT_EQ(s8.Value(), kKeyInt8Value);

    auto s16 = db->GetValue<int16_t>(kKeyInt16Name);
    EXPECT_TRUE(s16.HasValue());
    EXPECT_EQ(s16.Value(), kKeyInt16Value);

    auto s32 = db->GetValue<int32_t>(kKeyInt32Name);
    EXPECT_TRUE(s32.HasValue());
    EXPECT_EQ(s32.Value(), kKeyInt32Value);

    auto s64 = db->GetValue<int64_t>(kKeyInt64Name);
    EXPECT_TRUE(s64.HasValue());
    EXPECT_EQ(s64.Value(), kKeyInt64Value);

    auto b = db->GetValue<bool>(kKeyBoolName);
    EXPECT_TRUE(b.HasValue());
    EXPECT_EQ(b.Value(), kKeyBoolValue);

    auto f = db->GetValue<float>(kKeyFloatName);
    EXPECT_TRUE(f.HasValue());
    EXPECT_FLOAT_EQ(f.Value(), kKeyFloatValue);

    auto d = db->GetValue<double>(kKeyDoubleName);
    EXPECT_TRUE(d.HasValue());
    EXPECT_DOUBLE_EQ(d.Value(), kKeyDoubleValue);

    auto s = db->GetValue<String>(kKeyStringName);
    EXPECT_TRUE(s.HasValue());
    EXPECT_EQ(s.Value(), kKeyStringValue);
}

// Write supported basic files to a single database
TEST_F(KVSApiTests, checkGetValueWithResult)
{
    ScopedFile dbfile(manifestData_.uri_);

    // Step one, create a database
    ASSERT_TRUE(CreateTestDatabase(manifestData_.specifier_));

    // Step two, check the read values.
    auto result = OpenKeyValueStorage(manifestData_.specifier_);
    ASSERT_TRUE(result);

    auto db = std::move(result).Value();

    auto result_u8 = db->GetValue<uint8_t>(kKeyUInt8Name);
    ASSERT_TRUE(result_u8.HasValue());
    EXPECT_EQ(result_u8.Value(), kKeyUInt8Value);

    auto result_u16 = db->GetValue<uint16_t>(kKeyUInt16Name);
    ASSERT_TRUE(result_u16.HasValue());
    EXPECT_EQ(result_u16.Value(), kKeyUInt16Value);

    auto result_u32 = db->GetValue<uint32_t>(kKeyUInt32Name);
    ASSERT_TRUE(result_u32.HasValue());
    EXPECT_EQ(result_u32.Value(), kKeyUInt32Value);

    auto result_u64 = db->GetValue<uint64_t>(kKeyUInt64Name);
    ASSERT_TRUE(result_u64.HasValue());
    EXPECT_EQ(result_u64.Value(), kKeyUInt64Value);

    auto result_s8 = db->GetValue<int8_t>(kKeyInt8Name);
    ASSERT_TRUE(result_s8.HasValue());
    EXPECT_EQ(result_s8.Value(), kKeyInt8Value);

    auto result_s16 = db->GetValue<int16_t>(kKeyInt16Name);
    ASSERT_TRUE(result_s16.HasValue());
    EXPECT_EQ(result_s16.Value(), kKeyInt16Value);

    auto result_s32 = db->GetValue<int32_t>(kKeyInt32Name);
    ASSERT_TRUE(result_s32.HasValue());
    EXPECT_EQ(result_s32.Value(), kKeyInt32Value);

    auto result_s64 = db->GetValue<int64_t>(kKeyInt64Name);
    ASSERT_TRUE(result_s64.HasValue());
    EXPECT_EQ(result_s64.Value(), kKeyInt64Value);

    auto result_bool = db->GetValue<bool>(kKeyBoolName);
    ASSERT_TRUE(result_bool.HasValue());
    EXPECT_EQ(result_bool.Value(), kKeyBoolValue);

    auto result_float = db->GetValue<float>(kKeyFloatName);
    ASSERT_TRUE(result_float.HasValue());
    EXPECT_EQ(result_float.Value(), kKeyFloatValue);

    auto result_double = db->GetValue<double>(kKeyDoubleName);
    ASSERT_TRUE(result_double.HasValue());
    EXPECT_EQ(result_double.Value(), kKeyDoubleValue);

    auto result_string = db->GetValue<String>(kKeyStringName);
    ASSERT_TRUE(result_string.HasValue());
    EXPECT_EQ(result_string.Value(), kKeyStringValue);
}

}  // namespace per
}  // namespace ara
