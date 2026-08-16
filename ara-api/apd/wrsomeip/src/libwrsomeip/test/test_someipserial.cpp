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

#include <array>
#include <cstring>
#include "wrsomeip/someipSerial.h"
#include "gtest/gtest.h"
#include "gmock/gmock.h"

using namespace ::testing;

constexpr BOOL boolValue{TRUE};
using BoolArray = std::array<BOOL, 8U>;
constexpr BoolArray boolArray{TRUE, FALSE, TRUE, TRUE, FALSE, TRUE, FALSE, TRUE};

constexpr std::uint8_t uint8Value{0xa6};
using Uint8Array = std::array<std::uint8_t, 8U>;
constexpr Uint8Array uint8Array{0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10};

constexpr std::uint16_t uint16Value{0x1234};
using Uint16Array = std::array<std::uint16_t, 6U>;
constexpr Uint16Array uint16Array{0xaa12, 0xbb34, 0xcc56, 0xdd78, 0xee90, 0xffff};

constexpr std::uint32_t uint32Value{0x12345678};
using Uint32Array = std::array<std::uint32_t, 4U>;
constexpr Uint32Array uint32Array{0xaabb1234, 0xccdd5678, 0xeeff90aa, 0xdabcfe12};

std::string str{"serialization data"};

struct SerializationTest : Test
{
    ~SerializationTest()
    {
        someipSerialDelete(serialization);
    }

    void resetPos()
    {
        serialization->pos = 0;
    }

    const uint32_t SINGLE_VAL{1U};
    std::array<uint8_t, 256> buf;
    const std::uint32_t size = static_cast<std::uint32_t>(buf.size());
    SOMEIP_SERIAL* serialization{someipSerialNew(buf.data(), size)};
};

TEST_F(SerializationTest, shouldDeserializeSingleBoolValue)
{
    ASSERT_TRUE(serialization->pSerBool(serialization, &boolValue, SINGLE_VAL));
    resetPos();
    BOOL deserialized{};
    ASSERT_TRUE(serialization->pDesBool(serialization, &deserialized, SINGLE_VAL));
    ASSERT_EQ(deserialized, boolValue);
}

TEST_F(SerializationTest, shouldDeserializeArrayOfBoolValues)
{
    ASSERT_TRUE(serialization->pSerBool(serialization, boolArray.data(), boolArray.size()));
    BoolArray deserialized{};
    resetPos();
    ASSERT_TRUE(serialization->pDesBool(serialization, deserialized.data(), deserialized.size()));
    ASSERT_EQ(deserialized, boolArray);
}

TEST_F(SerializationTest, shouldDeserializeSingleUint8Value)
{
    ASSERT_TRUE(serialization->pSer8(serialization, &uint8Value, SINGLE_VAL));
    resetPos();
    std::uint8_t deserialized{};
    ASSERT_TRUE(serialization->pDes8(serialization, &deserialized, SINGLE_VAL));
    ASSERT_EQ(deserialized, uint8Value);
}

TEST_F(SerializationTest, shouldDeserializeArrayOfUint8Values)
{
    ASSERT_TRUE(serialization->pSer8(serialization, uint8Array.data(), uint8Array.size()));
    resetPos();
    Uint8Array deserialized{};
    ASSERT_TRUE(serialization->pDes8(serialization, deserialized.data(), deserialized.size()));
    ASSERT_EQ(deserialized, uint8Array);
}

TEST_F(SerializationTest, shouldDeserializeSingleUint16Value)
{
    ASSERT_TRUE(serialization->pSer16(serialization, &uint16Value, SINGLE_VAL));
    resetPos();
    std::uint16_t deserialized{};
    ASSERT_TRUE(serialization->pDes16(serialization, &deserialized, SINGLE_VAL));
    ASSERT_EQ(deserialized, uint16Value);
}

TEST_F(SerializationTest, shouldDeserializeArrayOfUint16Values)
{
    ASSERT_TRUE(serialization->pSer16(serialization, uint16Array.data(), uint16Array.size()));
    resetPos();
    Uint16Array deserialized{};
    ASSERT_TRUE(serialization->pDes16(serialization, deserialized.data(), deserialized.size()));
    ASSERT_EQ(deserialized, uint16Array);
}

TEST_F(SerializationTest, shouldDeserializeSingleUint32Value)
{
    ASSERT_TRUE(serialization->pSer32(serialization, &uint32Value, SINGLE_VAL, FALSE));
    resetPos();
    std::uint32_t deserialized{};
    ASSERT_TRUE(serialization->pDes32(serialization, &deserialized, SINGLE_VAL, FALSE));
    ASSERT_EQ(deserialized, uint32Value);
}

TEST_F(SerializationTest, shouldDeserializeThreeBytesOfSingleUint32Value)
{
    ASSERT_TRUE(serialization->pSer32(serialization, &uint32Value, SINGLE_VAL, TRUE));
    resetPos();
    std::uint32_t deserialized{};
    ASSERT_TRUE(serialization->pDes32(serialization, &deserialized, SINGLE_VAL, TRUE));
    constexpr std::uint32_t expected{0x345678};
    ASSERT_EQ(deserialized, expected);
}

TEST_F(SerializationTest, shouldDeserializeArrayOfUint32Values)
{
    ASSERT_TRUE(serialization->pSer32(serialization, uint32Array.data(), uint32Array.size(), FALSE));
    resetPos();
    Uint32Array deserialized{};
    ASSERT_TRUE(serialization->pDes32(serialization, deserialized.data(), deserialized.size(), FALSE));
    ASSERT_EQ(deserialized, uint32Array);
}

TEST_F(SerializationTest, shouldDeserializeArrayOfUint32ValuesThreeBytesEach)
{
    ASSERT_TRUE(serialization->pSer32(serialization, uint32Array.data(), uint32Array.size(), TRUE));
    resetPos();
    Uint32Array deserialized{};
    ASSERT_TRUE(serialization->pDes32(serialization, deserialized.data(), deserialized.size(), TRUE));
    constexpr Uint32Array expected{0xbb1234, 0xdd5678, 0xff90aa, 0xbcfe12};
    ASSERT_EQ(deserialized, expected);
}

TEST_F(SerializationTest, shouldDeserializeString)
{
    ASSERT_TRUE(
        serialization->pSerStr(serialization, reinterpret_cast<uint8_t*>(const_cast<char*>(str.data())), str.size()));
    resetPos();
    std::array<uint8_t, 32> deserialized;
    ASSERT_TRUE(serialization->pDesStr(serialization, deserialized.data(), deserialized.size()));
    ASSERT_EQ(0, std::memcmp(str.data(), deserialized.data(), str.size()));
}

struct SerializationFailureBufferTooSmallTest : Test
{
    ~SerializationFailureBufferTooSmallTest()
    {
        someipSerialDelete(serialization);
    }

    void resetPos()
    {
        serialization->pos = 0;
    }

    std::array<uint8_t, 1> smallBuf;
    const std::uint32_t size = static_cast<std::uint32_t>(smallBuf.size());
    SOMEIP_SERIAL* serialization{someipSerialNew(smallBuf.data(), size)};
};

TEST_F(SerializationFailureBufferTooSmallTest, shouldNotSerializeArrayOfBoolValues)
{
    ASSERT_FALSE(serialization->pSerBool(serialization, boolArray.data(), boolArray.size()));
}

TEST_F(SerializationFailureBufferTooSmallTest, shouldNotSerializeArrayOfUint8Values)
{
    ASSERT_FALSE(serialization->pSer8(serialization, uint8Array.data(), uint8Array.size()));
}

TEST_F(SerializationFailureBufferTooSmallTest, shouldNotSerializeArrayOfUint16Values)
{
    ASSERT_FALSE(serialization->pSer16(serialization, uint16Array.data(), uint16Array.size()));
}

TEST_F(SerializationFailureBufferTooSmallTest, shouldNotSerializeArrayOfUint32Values)
{
    ASSERT_FALSE(serialization->pSer32(serialization, uint32Array.data(), uint32Array.size(), FALSE));
}

TEST_F(SerializationFailureBufferTooSmallTest, shouldNotSerializeString)
{
    ASSERT_FALSE(
        serialization->pSerStr(serialization, reinterpret_cast<uint8_t*>(const_cast<char*>(str.data())), str.size()));
}

struct DeserializationFailureBufferAtEndTest : SerializationTest
{
    void setPosToEnd()
    {
        serialization->pos = buf.size();
    }
};

TEST_F(DeserializationFailureBufferAtEndTest, shouldNotDeserializeArrayOfBoolValues)
{
    ASSERT_TRUE(serialization->pSerBool(serialization, boolArray.data(), boolArray.size()));
    setPosToEnd();
    BoolArray deserialized{};
    ASSERT_FALSE(serialization->pDesBool(serialization, deserialized.data(), deserialized.size()));
}

TEST_F(DeserializationFailureBufferAtEndTest, shouldNotDeserializeArrayOfUint8Values)
{
    ASSERT_TRUE(serialization->pSer8(serialization, uint8Array.data(), uint8Array.size()));
    setPosToEnd();
    Uint8Array deserialized{};
    ASSERT_FALSE(serialization->pDes8(serialization, deserialized.data(), deserialized.size()));
}

TEST_F(DeserializationFailureBufferAtEndTest, shouldNotDeserializeArrayOfUint16Values)
{
    ASSERT_TRUE(serialization->pSer16(serialization, uint16Array.data(), uint16Array.size()));
    setPosToEnd();
    Uint16Array deserialized{};
    ASSERT_FALSE(serialization->pDes16(serialization, deserialized.data(), deserialized.size()));
}

TEST_F(DeserializationFailureBufferAtEndTest, shouldNotDeserializeArrayOfUint32Values)
{
    ASSERT_TRUE(serialization->pSer32(serialization, uint32Array.data(), uint32Array.size(), FALSE));
    setPosToEnd();
    Uint32Array deserialized{};
    ASSERT_FALSE(serialization->pDes32(serialization, deserialized.data(), deserialized.size(), FALSE));
}

TEST_F(DeserializationFailureBufferAtEndTest, shouldNotDeserializeString)
{
    ASSERT_TRUE(
        serialization->pSerStr(serialization, reinterpret_cast<uint8_t*>(const_cast<char*>(str.data())), str.size()));
    setPosToEnd();
    std::array<uint8_t, 32> deserialized;
    ASSERT_FALSE(serialization->pDesStr(serialization, deserialized.data(), deserialized.size()));
}

constexpr const uint32_t ZERO_LEN = 0;

struct SerializationFailureZeroLengthTest : SerializationTest
{ };

TEST_F(SerializationFailureZeroLengthTest, shouldNotSerializeArrayOfBoolValues)
{
    ASSERT_FALSE(serialization->pSerBool(serialization, boolArray.data(), ZERO_LEN));
}

TEST_F(SerializationFailureZeroLengthTest, shouldNotSerializeArrayOfUint8Values)
{
    ASSERT_FALSE(serialization->pSer8(serialization, uint8Array.data(), ZERO_LEN));
}

TEST_F(SerializationFailureZeroLengthTest, shouldNotSerializeArrayOfUint16Values)
{
    ASSERT_FALSE(serialization->pSer16(serialization, uint16Array.data(), ZERO_LEN));
}

TEST_F(SerializationFailureZeroLengthTest, shouldNotSerializeArrayOfUint32Values)
{
    ASSERT_FALSE(serialization->pSer32(serialization, uint32Array.data(), ZERO_LEN, FALSE));
}

TEST_F(SerializationFailureZeroLengthTest, shouldSerializeStringDespiteZeroLength)
{
    ASSERT_TRUE(
        serialization->pSerStr(serialization, reinterpret_cast<uint8_t*>(const_cast<char*>(str.data())), ZERO_LEN));
}

TEST_F(SerializationFailureZeroLengthTest, shouldNotDeserializeArrayOfBoolValues)
{
    ASSERT_TRUE(serialization->pSerBool(serialization, boolArray.data(), boolArray.size()));
    resetPos();
    BoolArray deserialized{};
    ASSERT_FALSE(serialization->pDesBool(serialization, deserialized.data(), ZERO_LEN));
}

TEST_F(SerializationFailureZeroLengthTest, shouldNotDeserializeArrayOfUint8Values)
{
    ASSERT_TRUE(serialization->pSer8(serialization, uint8Array.data(), uint8Array.size()));
    resetPos();
    Uint8Array deserialized{};
    ASSERT_FALSE(serialization->pDes8(serialization, deserialized.data(), ZERO_LEN));
}

TEST_F(SerializationFailureZeroLengthTest, shouldNotDeserializeArrayOfUint16Values)
{
    ASSERT_TRUE(serialization->pSer16(serialization, uint16Array.data(), uint16Array.size()));
    resetPos();
    Uint16Array deserialized{};
    ASSERT_FALSE(serialization->pDes16(serialization, deserialized.data(), ZERO_LEN));
}

TEST_F(SerializationFailureZeroLengthTest, shouldNotDeserializeArrayOfUint32Values)
{
    ASSERT_TRUE(serialization->pSer32(serialization, uint32Array.data(), uint32Array.size(), FALSE));
    resetPos();
    Uint32Array deserialized{};
    ASSERT_FALSE(serialization->pDes32(serialization, deserialized.data(), ZERO_LEN, FALSE));
}

TEST_F(SerializationFailureZeroLengthTest, shouldDeserializeStringDespiteZeroLength)
{
    ASSERT_TRUE(
        serialization->pSerStr(serialization, reinterpret_cast<uint8_t*>(const_cast<char*>(str.data())), str.size()));
    resetPos();
    std::array<uint8_t, 32> deserialized;
    ASSERT_TRUE(serialization->pDesStr(serialization, deserialized.data(), ZERO_LEN));
}
