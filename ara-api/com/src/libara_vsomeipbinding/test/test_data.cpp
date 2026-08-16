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

#include "test_data.h"

namespace ara
{
namespace com
{
namespace test
{
namespace vsomeip
{

//----------------------------------------------------
std::uint32_t g_prefix_1 = 0x77777777;
std::uint32_t g_suffix_1 = 0x88888888;
ara::core::Vector<Plain> g_plain_vector_1
    = {{{0x44444455, 0x3456}, {0x44444456, 0x3457}, {0x44444457, 0x3458}, {0x44444458, 0x3459}}};

ara::core::Vector<std::uint8_t> g_serialized_1 = {0x77,
    0x77,
    0x77,
    0x77,  // first int
    0x00,
    0x00,
    0x00,
    0x18,  // length of vector in bytes
    0x44,
    0x44,
    0x44,
    0x55,  // elements of array, no length prefixes for each element
    0x34,
    0x56,
    0x44,
    0x44,
    0x44,
    0x56,
    0x34,
    0x57,
    0x44,
    0x44,
    0x44,
    0x57,
    0x34,
    0x58,
    0x44,
    0x44,
    0x44,
    0x58,
    0x34,
    0x59,
    0x88,
    0x88,
    0x88,
    0x88};

//----------------------------------------------------

ara::core::Vector<std::uint8_t> g_serialized_2
    = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e};

std::uint32_t g_prefix_2 = 0x01020304;
Plain g_plain_struct_2 = {0x05060708, 0x090a};
std::uint32_t g_suffix_2 = 0x0b0c0d0e;

//----------------------------------------------------

ara::core::Vector<std::uint8_t> g_serialized_3 = {
    0x00,
    0x00,
    0x00,
    0x01,  // first int
    0x00,
    0x00,
    0x00,
    0x0c,  // size
    0x05,
    0x06,
    0x07,
    0x08,
    0x09,
    0x0a,
    0x0b,
    0x0c,
    0x0d,
    0x0e,
    0x0f,
    0x10,
    0x01,
    0x00,
    0x00,
    0x00,  // last int
    0x88,
    0x99  // extra bytes just for test
};

std::uint32_t g_prefix_3 = 0x00000001;
ara::core::Vector<Plain> g_plain_vector_3 = {{{0x05060708, 0x090a}, {0x0b0c0d0e, 0x0f10}}};
std::uint32_t g_suffix_3 = 0x01000000;

//----------------------------------------------------

ara::core::String g_string_4 = "Hallo";
std::int32_t g_prefix_4 = 15;
ara::core::Vector<std::uint8_t> g_serialized_4 = {
    0x00,
    0x00,
    0x00,
    0x0f,  // prefix
    0x00,
    0x00,
    0x00,
    0x09,  // len in bytes
    0xef,
    0xbb,
    0xbf,  // BOM
    0x48,
    0x61,
    0x6c,
    0x6c,
    0x6f,  // bytes
    0x00  // null-terminator
};

//----------------------------------------------------

ara::core::Array<Plain, 2> g_plain_array_5 = {{{0x44444455, 0x3456}, {0x44444455, 0x3456}}};
std::uint32_t g_prefix_5 = 0x77777777;
std::uint32_t g_suffix_5 = 0x88888888;

ara::core::Vector<std::uint8_t> g_serialized_5 = {
    0x77,
    0x77,
    0x77,
    0x77,  // prefix
    // no size for arrays
    0x44,
    0x44,
    0x44,
    0x55,
    0x34,
    0x56,  // element1
    0x44,
    0x44,
    0x44,
    0x55,
    0x34,
    0x56,  // element2
    0x88,
    0x88,
    0x88,
    0x88  // suffix
};

//----------------------------------------------------

ara::core::Vector<PlainWithLength> g_plain_with_len_vector_6
    = {{{0x00333355, 0x789A}, {0x44444455, 0x3456}, {0x44444455, 0x3456}, {0x44444455, 0x3456}}};
std::uint32_t g_prefix_6 = 0x77777777;
std::uint32_t g_suffix_6 = 0x88888888;

ara::core::Vector<std::uint8_t> g_serialized_6 = {
    0x77,
    0x77,
    0x77,
    0x77,  // prefix
    0x00,
    0x00,
    0x00,
    0x28,  // vector size in bytes
    0x00,
    0x00,
    0x00,
    0x06,  // element size in bytes
    0x00,
    0x33,
    0x33,
    0x55,
    0x78,
    0x9a,
    0x00,
    0x00,
    0x00,
    0x06,
    0x44,
    0x44,
    0x44,
    0x55,
    0x34,
    0x56,
    0x00,
    0x00,
    0x00,
    0x06,
    0x44,
    0x44,
    0x44,
    0x55,
    0x34,
    0x56,
    0x00,
    0x00,
    0x00,
    0x06,
    0x44,
    0x44,
    0x44,
    0x55,
    0x34,
    0x56,
    0x88,
    0x88,
    0x88,
    0x88  // suffix
};

//----------------------------------------------------
NestedPlain g_nested_struct_7 = {0x44444455, 0x3456, {0x22333333, 0x6789}};
ara::core::Vector<std::uint8_t> g_serialized_7
    = {0x44, 0x44, 0x44, 0x55, 0x34, 0x56, 0x22, 0x33, 0x33, 0x33, 0x67, 0x89};

//----------------------------------------------------

ara::core::Vector<TlvStyle> g_tlvstyle_vector_8 = {{
    {
        0x05060708,
        ara::core::nullopt  // value not set
    },
    {0x04050607, {{0x6688}}},
    {0x03040506, {{0x7799}}},
}};

ara::core::Vector<std::uint8_t> g_serialized_8 = {0x00,
    0x00,
    0x00,
    0x1d,  // total length bytes
    0x06,  // length of element (1 byte, see declaration)
    0x2e,
    0xee,  // tag + wireType == 4bytes basetype
    0x05,
    0x06,
    0x07,
    0x08,  // value_x
    // note absence of value_y
    0x0a,  // note different element size
    0x2e,
    0xee,
    0x04,
    0x05,
    0x06,
    0x07,
    0x1f,
    0xff,  // value_y present, 2 bytes basetype
    0x66,
    0x88,
    0x0a,
    0x2e,
    0xee,
    0x03,
    0x04,
    0x05,
    0x06,
    0x1f,
    0xff,
    0x77,
    0x99};

//----------------------------------------------------

ara::core::Vector<TlvStyleWithOptionalArray> g_tlvstyle_with_optional_array_array_9
    = {{{0x7788, {{1, 2, 3, 4, 5, 6, 7}}}, {0x6699, ara::core::nullopt}}};

ara::core::Vector<std::uint8_t> g_serialized_9 = {
    0x00,
    0x00,
    0x00,
    0x1f,  // total length in bytes
    0x17,  // length of element
    0x21,
    0x23,  // tag + wire type == 4bytes basetype
    0x00,
    0x00,
    0x77,
    0x88,  // value_x
    0x44,
    0x56,  // tag + wire type == complex type, this means length follows
    0x0e,  // length of nested element
    0x00,
    0x01,
    0x00,
    0x02,
    0x00,
    0x03,
    0x00,
    0x04,
    0x00,
    0x05,
    0x00,
    0x06,
    0x00,
    0x07,
    0x06,  // length of element
    0x21,
    0x23,  // tag + wire type == 4bytes basetype
    0x00,
    0x00,
    0x66,
    0x99
    // no optional bytestream
};

}  // namespace vsomeip
}  // namespace test
}  // namespace com
}  // namespace ara
