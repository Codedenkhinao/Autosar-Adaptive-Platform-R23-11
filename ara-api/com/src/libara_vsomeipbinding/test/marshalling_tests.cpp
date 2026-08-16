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

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "ara/com/internal/vsomeip/vsomeip_marshalling.h"
#include "test_data.h"

namespace ara
{
namespace com
{
namespace test
{
namespace vsomeip
{

enum class TestEnum
{
    YUKK,
    MEOW
};

struct TestEnumHash
{
    using argument_type = TestEnum;
    using result_type = std::size_t;

    std::size_t operator()(TestEnum e) const
    {
        return static_cast<std::size_t>(e);
    }
};

namespace
{

const ara::core::Vector<std::pair<TestEnum, ara::core::String>> key_value_sample_values{
    std::pair<TestEnum, ara::core::String>(TestEnum::YUKK, "Yukk"),
    std::pair<TestEnum, ara::core::String>(TestEnum::MEOW, "Meow")};

const ara::core::Vector<ara::core::String> sample_strings{"Louie", "Dewey", "Huey"};

}  // namespace

template <typename T>
struct SampleValues;

template <>
struct SampleValues<ara::core::Map<TestEnum, ara::core::String>>
{
    static const ara::core::Vector<std::pair<TestEnum, ara::core::String>>& values;
};

template <>
struct SampleValues<std::unordered_map<TestEnum, ara::core::String, TestEnumHash>>
{
    static const ara::core::Vector<std::pair<TestEnum, ara::core::String>>& values;
};

template <>
struct SampleValues<std::set<ara::core::String>>
{
    static const ara::core::Vector<ara::core::String>& values;
};

template <>
struct SampleValues<std::unordered_set<ara::core::String>>
{
    static const ara::core::Vector<ara::core::String>& values;
};

template <>
struct SampleValues<ara::core::Vector<ara::core::String>>
{
    static const ara::core::Vector<ara::core::String>& values;
};

template <>
struct SampleValues<ara::core::Vector<TestEnum>>
{
    static const TestEnum values[2];
};

template <>
struct SampleValues<ara::core::Array<int, 3>>
{
    static const ara::core::Vector<int> values;
};

template <>
struct SampleValues<ara::core::Array<ara::core::String, 3>>
{
    static const ara::core::Vector<ara::core::String>& values;
};

const ara::core::Vector<std::pair<TestEnum, ara::core::String>>&
    SampleValues<ara::core::Map<TestEnum, ara::core::String>>::values
    = key_value_sample_values;
const ara::core::Vector<std::pair<TestEnum, ara::core::String>>&
    SampleValues<std::unordered_map<TestEnum, ara::core::String, TestEnumHash>>::values
    = key_value_sample_values;
const ara::core::Vector<ara::core::String>& SampleValues<std::set<ara::core::String>>::values = sample_strings;
const ara::core::Vector<ara::core::String>& SampleValues<std::unordered_set<ara::core::String>>::values
    = sample_strings;
const ara::core::Vector<ara::core::String>& SampleValues<ara::core::Vector<ara::core::String>>::values = sample_strings;
const ara::core::Vector<int> SampleValues<ara::core::Array<int, 3>>::values{17, 73, 1111};
const ara::core::Vector<ara::core::String>& SampleValues<ara::core::Array<ara::core::String, 3>>::values
    = sample_strings;
const TestEnum SampleValues<ara::core::Vector<TestEnum>>::values[2] = {TestEnum::MEOW, TestEnum::YUKK};

template <typename MapType>
class SerializeAssociativeContainer : public ::testing::Test
{
protected:
    ara::core::Vector<std::uint8_t> serialize(const MapType& map)
    {
        ara::core::Vector<std::uint8_t> bytes;
        internal::vsomeip::common::Serializer<MapType> source_serializer(map);
        source_serializer.pushbackTo(bytes);
        return bytes;
    }
};

TYPED_TEST_CASE_P(SerializeAssociativeContainer);

TYPED_TEST_P(SerializeAssociativeContainer, InsertAndSerialize)
{
    TypeParam source(std::begin(SampleValues<TypeParam>::values), std::end(SampleValues<TypeParam>::values));
    ara::core::Vector<std::uint8_t> bytes = SerializeAssociativeContainer<TypeParam>::serialize(source);

    internal::vsomeip::common::Deserializer<TypeParam> destination_deserializer(&bytes[0], bytes.size());
    EXPECT_EQ(bytes.size(), destination_deserializer.getSize());
    TypeParam destination = destination_deserializer.getValue();

    EXPECT_EQ(destination, source);
}

TYPED_TEST_P(SerializeAssociativeContainer, SerializeNoData)
{
    TypeParam source;
    ara::core::Vector<std::uint8_t> bytes = SerializeAssociativeContainer<TypeParam>::serialize(source);

    internal::vsomeip::common::Deserializer<TypeParam> destination_deserializer(&bytes[0], bytes.size());
    EXPECT_EQ(bytes.size(), sizeof(std::uint32_t));
    TypeParam destination = destination_deserializer.getValue();
    EXPECT_TRUE(destination.empty());
}

TYPED_TEST_P(SerializeAssociativeContainer, ThrowOnZeroInput)
{
    ara::core::Vector<unsigned char> bytes;
    EXPECT_THROW(internal::vsomeip::common::Deserializer<TypeParam>(&bytes[0], bytes.size()), std::runtime_error);
}

TYPED_TEST_P(SerializeAssociativeContainer, ThrowOnTooShortInput)
{
    TypeParam source(std::begin(SampleValues<TypeParam>::values), std::end(SampleValues<TypeParam>::values));
    ara::core::Vector<std::uint8_t> bytes = SerializeAssociativeContainer<TypeParam>::serialize(source);

    // Shorten message
    ASSERT_LE(1, bytes.size());
    bytes.resize(bytes.size() - 1);

    // If the constructor already fails with an exception, the test is also considered as passed and we do not need to
    // check getSize() and getValue() anymore.
    try {
        internal::vsomeip::common::Deserializer<TypeParam> destination_deserializer(&bytes[0], bytes.size());
        EXPECT_THROW(destination_deserializer.getValue(), std::runtime_error);
    } catch (std::runtime_error&) {
    }
}

REGISTER_TYPED_TEST_CASE_P(SerializeAssociativeContainer,
    InsertAndSerialize,
    SerializeNoData,
    ThrowOnZeroInput,
    ThrowOnTooShortInput);

using SupportedAssociativeContainerTypes = ::testing::Types<ara::core::Map<TestEnum, ara::core::String>,
    std::unordered_map<TestEnum, ara::core::String, TestEnumHash>,
    std::set<ara::core::String>,
    std::unordered_set<ara::core::String>,
    ara::core::Vector<ara::core::String>,
    ara::core::Vector<TestEnum>>;
INSTANTIATE_TYPED_TEST_CASE_P(SupportedAssociativeContainerTypes,
    SerializeAssociativeContainer,
    SupportedAssociativeContainerTypes);

class MethodInterface
{
public:
    virtual void method(int a1, ara::core::String a2) = 0;
    virtual ~MethodInterface() = default;
};

template <typename TypeParm>
class SerializeArray : public ::testing::Test
{ };

TYPED_TEST_CASE_P(SerializeArray);

TYPED_TEST_P(SerializeArray, SerializeStdArray)
{
    using ArrayType = ara::core::Array<TypeParam, 3>;
    ArrayType test_values;
    std::copy_n(SampleValues<ArrayType>::values.begin(), 3, test_values.begin());

    ara::core::Vector<std::uint8_t> bytes;
    internal::vsomeip::common::Serializer<ArrayType> serializer(test_values);
    serializer.pushbackTo(bytes);

    internal::vsomeip::common::Deserializer<ArrayType> deserializer(bytes.data(), bytes.size());

    EXPECT_EQ(deserializer.getValue(), test_values);
}

REGISTER_TYPED_TEST_CASE_P(SerializeArray, SerializeStdArray);

using SupportedArrayTypes = ::testing::Types<ara::core::String, int>;
INSTANTIATE_TYPED_TEST_CASE_P(SupportedArrayTypes, SerializeArray, SupportedArrayTypes);

class MethodMock : public MethodInterface
{
public:
    MOCK_METHOD2(method, void(int a1, ara::core::String a2));
};

namespace
{
template <typename... Args, std::size_t... I>
void InvokeMethod(MethodInterface& interface,
    internal::vsomeip::common::Unmarshaller<Args...>& unmarshaller,
    std::index_sequence<I...>)
{
    interface.method(unmarshaller.template unmarshal<I>()...);
}
}  // namespace

TEST(UnmarshalAndCallTest, UnmarshallAndCall)
{
    using namespace internal::vsomeip::common;

    ara::core::Vector<std::uint8_t> buffer;
    Marshaller marshaller(buffer);
    marshaller.marshal<int, ara::core::String>(15, "Hallo");

    MethodMock mock;
    EXPECT_CALL(mock, method(15, ara::core::String("Hallo"))).Times(1);

    Unmarshaller<int, ara::core::String> unmarshaller(buffer.data(), buffer.size());
    InvokeMethod(mock, unmarshaller, std::make_index_sequence<2>());
}

TEST(Serialize, map)
{
    using internal::vsomeip::common::Serializer;
    using internal::vsomeip::common::Deserializer;

    ara::core::Vector<std::uint8_t> buffer;

    ara::core::Map<int, int> map1 = {{1, 11}, {2, 22}};
    Serializer<decltype(map1)> s1(map1);
    buffer.clear();
    s1.pushbackTo(buffer);

    Deserializer<decltype(map1)> d1(buffer.data(), buffer.size());
    static_cast<void>(d1.getSize());
    auto v1 = d1.getValue();
    ASSERT_EQ(v1, map1);

    ara::core::Map<int, ara::core::String> map2 = {{1, "11"}, {2, "22"}};
    Serializer<decltype(map2)> s2(map2);
    buffer.clear();
    s2.pushbackTo(buffer);

    Deserializer<decltype(map2)> d2(buffer.data(), buffer.size());
    static_cast<void>(d2.getSize());
    auto v2 = d2.getValue();
    ASSERT_EQ(v2, map2);

    ara::core::Map<ara::core::String, int> map3 = {{"1", 11}, {"2", 22}};
    Serializer<decltype(map3)> s3(map3);
    buffer.clear();
    s3.pushbackTo(buffer);

    Deserializer<decltype(map3)> d3(buffer.data(), buffer.size());
    static_cast<void>(d3.getSize());
    auto v3 = d3.getValue();
    ASSERT_EQ(v3, map3);

    ara::core::Map<ara::core::String, ara::core::String> map4 = {{"1", "11"}, {"2", "22"}};
    Serializer<decltype(map4)> s4(map4);
    buffer.clear();
    s4.pushbackTo(buffer);

    Deserializer<decltype(map4)> d4(buffer.data(), buffer.size());
    static_cast<void>(d4.getSize());
    auto v4 = d4.getValue();
    ASSERT_EQ(v4, map4);
}

TEST(Marshalling, uint8)
{
    std::uint8_t model_number = 0x08;
    ara::core::Vector<std::uint8_t> buffer;
    ara::core::Vector<std::uint8_t> model_buffer = {model_number};

    internal::vsomeip::common::Marshaller marshaller(buffer);
    marshaller.marshal(model_number);

    EXPECT_EQ(buffer, model_buffer);

    internal::vsomeip::common::Unmarshaller<uint8_t> unmarshaller(model_buffer.data(), model_buffer.size());
    uint8_t r = unmarshaller.unmarshal<0>();

    EXPECT_THAT(model_number, r);
}

TEST(Unmarshalling, uint8)
{
    std::uint8_t model_number = 0x08;
    ara::core::Vector<std::uint8_t> model_buffer = {model_number};

    internal::vsomeip::common::Unmarshaller<uint8_t> unmarshaller(model_buffer.data(), model_buffer.size());
    uint8_t r = unmarshaller.unmarshal<0>();

    EXPECT_THAT(model_number, r);
}

TEST(Marshalling, string)
{
    ara::core::Vector<uint8_t> buffer;
    internal::vsomeip::common::Marshaller marshaller(buffer);
    marshaller.marshal(g_prefix_4, g_string_4);

    EXPECT_EQ(g_serialized_4, buffer);

    internal::vsomeip::common::Unmarshaller<uint32_t, ara::core::String> unmarshaller(buffer.data(), buffer.size());
    auto prefix = unmarshaller.unmarshal<0>();
    auto r = unmarshaller.unmarshal<1>();

    EXPECT_THAT(g_prefix_4, prefix);
    EXPECT_THAT(g_string_4, r);
}

TEST(Marshalling, Plain)
{
    ara::core::Vector<std::uint8_t> buffer;
    internal::vsomeip::common::Marshaller marshaller(buffer);
    marshaller.marshal(ara::com::test::vsomeip::g_prefix_2,
        ara::com::test::vsomeip::g_plain_struct_2,
        ara::com::test::vsomeip::g_suffix_2);

    EXPECT_EQ(buffer, ara::com::test::vsomeip::g_serialized_2);
}

TEST(Unmarshalling, Plain)
{
    internal::vsomeip::common::Unmarshaller<std::uint32_t, Plain, std::uint32_t> unmarshaller(
        ara::com::test::vsomeip::g_serialized_2.data(), ara::com::test::vsomeip::g_serialized_2.size());

    std::uint32_t prefix2 = unmarshaller.unmarshal<0>();
    Plain test_struct = unmarshaller.unmarshal<1>();
    std::uint32_t suffix2 = unmarshaller.unmarshal<2>();

    EXPECT_THAT(prefix2, ara::com::test::vsomeip::g_prefix_2);
    EXPECT_THAT(test_struct, ara::com::test::vsomeip::g_plain_struct_2);
    EXPECT_THAT(suffix2, ara::com::test::vsomeip::g_suffix_2);
}

TEST(Marshalling, NestedPlain)
{
    ara::core::Vector<std::uint8_t> buffer;
    internal::vsomeip::common::Marshaller marshaller(buffer);
    marshaller.marshal(ara::com::test::vsomeip::g_nested_struct_7);

    EXPECT_EQ(buffer, ara::com::test::vsomeip::g_serialized_7);
}

TEST(Unmarshalling, NestedPlain)
{
    internal::vsomeip::common::Unmarshaller<NestedPlain> unmarshaller(
        ara::com::test::vsomeip::g_serialized_7.data(), ara::com::test::vsomeip::g_serialized_7.size());
    NestedPlain r = unmarshaller.unmarshal<0>();

    EXPECT_THAT(r, ara::com::test::vsomeip::g_nested_struct_7);
}

TEST(Marshalling, PlainArray)
{
    ara::core::Vector<std::uint8_t> buffer;
    internal::vsomeip::common::Marshaller marshaller(buffer);
    marshaller.marshal(ara::com::test::vsomeip::g_prefix_5,
        ara::com::test::vsomeip::g_plain_array_5,
        ara::com::test::vsomeip::g_suffix_5);
    EXPECT_EQ(ara::com::test::vsomeip::g_serialized_5, buffer);
}

TEST(Unmarshalling, PlainArray)
{
    internal::vsomeip::common::Unmarshaller<uint32_t, ara::core::Array<Plain, 2>, uint32_t> unmarshaller(
        ara::com::test::vsomeip::g_serialized_5.data(), ara::com::test::vsomeip::g_serialized_5.size());
    auto prefix = unmarshaller.unmarshal<0>();
    auto array = unmarshaller.unmarshal<1>();
    auto suffix = unmarshaller.unmarshal<2>();

    EXPECT_THAT(prefix, ara::com::test::vsomeip::g_prefix_5);
    EXPECT_THAT(suffix, ara::com::test::vsomeip::g_suffix_5);
    EXPECT_THAT(array.size(), ara::com::test::vsomeip::g_plain_array_5.size());

    for (size_t i = 0; i < array.size(); i++) {
        EXPECT_THAT(array[i], ara::com::test::vsomeip::g_plain_array_5[i]);
    }
}

TEST(Marshalling, PlainVector)
{
    ara::core::Vector<std::uint8_t> buffer;
    internal::vsomeip::common::Marshaller marshaller(buffer);
    marshaller.marshal(ara::com::test::vsomeip::g_prefix_1,
        ara::com::test::vsomeip::g_plain_vector_1,
        ara::com::test::vsomeip::g_suffix_1);

    EXPECT_EQ(ara::com::test::vsomeip::g_serialized_1, buffer);
}

TEST(Unmarshalling, PlainVector)
{
    internal::vsomeip::common::Unmarshaller<std::uint32_t, ara::core::Vector<Plain>, std::uint32_t> unmarshaller(
        ara::com::test::vsomeip::g_serialized_3.data(), ara::com::test::vsomeip::g_serialized_3.size());

    ara::core::Vector<Plain> v = unmarshaller.unmarshal<1>();
    std::uint32_t int1 = unmarshaller.unmarshal<0>();
    std::uint32_t int2 = unmarshaller.unmarshal<2>();

    EXPECT_EQ(ara::com::test::vsomeip::g_plain_vector_3, v);
    EXPECT_EQ(int1, ara::com::test::vsomeip::g_prefix_3);
    EXPECT_EQ(int2, ara::com::test::vsomeip::g_suffix_3);
}

TEST(Marshalling, PlainWithLengthVector)
{
    ara::core::Vector<std::uint8_t> buffer;
    internal::vsomeip::common::Marshaller marshaller(buffer);
    marshaller.marshal(ara::com::test::vsomeip::g_prefix_6,
        ara::com::test::vsomeip::g_plain_with_len_vector_6,
        ara::com::test::vsomeip::g_suffix_6);

    EXPECT_EQ(ara::com::test::vsomeip::g_serialized_6, buffer);
}

TEST(Unmarshalling, PlainWithLengthVector)
{
    internal::vsomeip::common::Unmarshaller<uint32_t, ara::core::Vector<PlainWithLength>, uint32_t> unmarshaller(
        ara::com::test::vsomeip::g_serialized_6.data(), ara::com::test::vsomeip::g_serialized_6.size());

    auto resultPrefix = unmarshaller.unmarshal<0>();
    auto result = unmarshaller.unmarshal<1>();
    auto resultSuffix = unmarshaller.unmarshal<2>();

    EXPECT_THAT(resultPrefix, ara::com::test::vsomeip::g_prefix_6);
    EXPECT_THAT(resultSuffix, ara::com::test::vsomeip::g_suffix_6);
    EXPECT_THAT(result.size(), ara::com::test::vsomeip::g_plain_with_len_vector_6.size());

    for (size_t i = 0; i < result.size(); i++) {
        EXPECT_THAT(result[i], ara::com::test::vsomeip::g_plain_with_len_vector_6[i]);
    }
}

TEST(Marshalling, TlvStyleVector)
{
    ara::core::Vector<std::uint8_t> buffer;
    internal::vsomeip::common::Marshaller marshaller(buffer);
    marshaller.marshal(g_tlvstyle_vector_8);

    EXPECT_EQ(g_serialized_8, buffer);
}

TEST(Unmarshalling, TlvStyleVector)
{
    internal::vsomeip::common::Unmarshaller<ara::core::Vector<TlvStyle>> unmarshaller(
        g_serialized_8.data(), g_serialized_8.size());
    ara::core::Vector<TlvStyle> v = unmarshaller.unmarshal<0>();

    EXPECT_TLVSTYLE_ARRAY_EQ(v, g_tlvstyle_vector_8);
}

TEST(Marshalling, TlvStyleWithOptionalArray)
{
    ara::core::Vector<std::uint8_t> buffer;
    internal::vsomeip::common::Marshaller marshaller(buffer);
    marshaller.marshal(g_tlvstyle_with_optional_array_array_9);

    EXPECT_EQ(g_serialized_9, buffer);
}

TEST(Unmarshalling, TlvStyleWithOptionalArray)
{
    internal::vsomeip::common::Unmarshaller<ara::core::Vector<TlvStyleWithOptionalArray>> unmarshaller(
        g_serialized_9.data(), g_serialized_9.size());
    ara::core::Vector<TlvStyleWithOptionalArray> v = unmarshaller.unmarshal<0>();

    EXPECT_TLVSTYLE_OPTIONALARRAY_ARRAY_EQ(v, g_tlvstyle_with_optional_array_array_9);
}

}  // namespace vsomeip
}  // namespace test
}  // namespace com
}  // namespace ara
