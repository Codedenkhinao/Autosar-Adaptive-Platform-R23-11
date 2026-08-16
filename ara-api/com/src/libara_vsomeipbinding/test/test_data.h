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

#ifndef _TEST_DATA_H_
#define _TEST_DATA_H_

#include <vector>
#include <cstdint>
#include <cstring>
#include "datatypes.h"
#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/core/array.h"

namespace ara
{
namespace com
{
namespace test
{
namespace vsomeip
{

//----------------------------------------------------
extern std::uint32_t g_prefix_1;
extern ara::core::Vector<Plain> g_plain_vector_1;
extern std::uint32_t g_suffix_1;
extern ara::core::Vector<std::uint8_t> g_serialized_1;
//----------------------------------------------------
extern ara::core::Vector<std::uint8_t> g_serialized_2;
extern std::uint32_t g_prefix_2;
extern Plain g_plain_struct_2;
extern std::uint32_t g_suffix_2;
//----------------------------------------------------
extern ara::core::Vector<std::uint8_t> g_serialized_3;
extern std::uint32_t g_prefix_3;
extern ara::core::Vector<Plain> g_plain_vector_3;
extern std::uint32_t g_suffix_3;
//----------------------------------------------------
extern ara::core::String g_string_4;
extern std::int32_t g_prefix_4;
extern ara::core::Vector<std::uint8_t> g_serialized_4;
//----------------------------------------------------
extern ara::core::Array<Plain, 2> g_plain_array_5;
extern std::uint32_t g_prefix_5;
extern std::uint32_t g_suffix_5;
extern ara::core::Vector<std::uint8_t> g_serialized_5;
//----------------------------------------------------
extern ara::core::Vector<PlainWithLength> g_plain_with_len_vector_6;
extern std::uint32_t g_prefix_6;
extern std::uint32_t g_suffix_6;
extern ara::core::Vector<std::uint8_t> g_serialized_6;
//----------------------------------------------------
extern NestedPlain g_nested_struct_7;
extern ara::core::Vector<std::uint8_t> g_serialized_7;
//----------------------------------------------------
extern ara::core::Vector<TlvStyle> g_tlvstyle_vector_8;
extern ara::core::Vector<std::uint8_t> g_serialized_8;
//----------------------------------------------------
extern ara::core::Vector<TlvStyleWithOptionalArray> g_tlvstyle_with_optional_array_array_9;
extern ara::core::Vector<std::uint8_t> g_serialized_9;

}  // namespace vsomeip
}  // namespace test
}  // namespace com
}  // namespace ara

#endif  //_TEST_DATA_H_
