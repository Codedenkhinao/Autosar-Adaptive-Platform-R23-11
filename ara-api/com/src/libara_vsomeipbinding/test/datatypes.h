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

#ifndef _DATATYPES_H_
#define _DATATYPES_H_
#include <set>
#include "ara/core/optional.h"
#include "ara/core/array.h"

namespace ara
{
namespace com
{
namespace test
{
namespace vsomeip
{

struct Plain
{
    std::uint32_t value_x;
    std::uint16_t value_y;

    using IsEnumerableTag = void;
    template <typename F>
    void enumerate(F& fun)
    {
        fun(value_x);
        fun(value_y);
    }

    bool operator==(const Plain& other) const
    {
        return value_x == other.value_x && value_y == other.value_y;
    }
};

struct NestedPlain
{
    std::uint32_t value_x;
    std::uint16_t value_y;
    Plain value_z;

    using IsEnumerableTag = void;
    template <typename F>
    void enumerate(F& fun)
    {
        fun(value_x);
        fun(value_y);
        fun(value_z);
    }

    bool operator==(const NestedPlain& other) const
    {
        return value_x == other.value_x && value_y == other.value_y && value_z == other.value_z;
    }
};

struct PlainWithLength
{
    std::uint32_t value_x;
    std::uint16_t value_y;

    using LengthFieldPresent = void;
    using LengthFieldType = std::uint32_t;
    template <typename F>
    void enumerate(F& fun)
    {
        fun(value_x);
        fun(value_y);
    }

    bool operator==(const PlainWithLength& other) const
    {
        return value_x == other.value_x && value_y == other.value_y;
    }
};

struct TlvStyle
{
    std::uint32_t value_x;
    ara::core::Optional<std::uint16_t> value_y;

    using Is_TLV_tag = void;
    using LengthFieldType = std::uint8_t;
    using TLVLengthFieldType = std::uint8_t;

    template <typename F>
    void enumerate(F& fun)
    {
        fun(value_x, 0x0EEE);
        fun(value_y, 0x0FFF);
    }

    template <typename F>
    bool dispatch(std::uint32_t tag, F& fun)
    {
        bool result = true;
        switch (tag) {
        case 0x0EEE: {
            fun(value_x);
            break;
        }
        case 0x0FFF: {
            fun(value_y);
            break;
        }
        default: {
            result = false;
            break;
        }
        }
        return result;
    }

    std::set<std::uint16_t> required_fields(void)
    {
        return {0x0EEE};
    }
};

#define EXPECT_TLVSTYLE_EQ(one, another)         \
    do {                                         \
        EXPECT_EQ(one.value_x, another.value_x); \
        EXPECT_EQ(one.value_y, another.value_y); \
    } while (0)
#define EXPECT_TLVSTYLE_ARRAY_EQ(reference, actual)                      \
    do {                                                                 \
        EXPECT_EQ(reference.size(), actual.size());                      \
        for (std::size_t cmp_i = 0; cmp_i < reference.size(); cmp_i++) { \
            EXPECT_TLVSTYLE_EQ(reference[cmp_i], actual[cmp_i]);         \
        }                                                                \
    } while (0)

using array_of_7_int16 = ara::core::Array<std::uint16_t, 7>;

struct TlvStyleWithOptionalArray
{
    std::uint32_t value_x;
    ara::core::Optional<array_of_7_int16> value_y;

    using Is_TLV_tag = void;
    using LengthFieldType = std::uint8_t;
    using TLVLengthFieldType = std::uint8_t;

    template <typename F>
    void enumerate(F& fun)
    {
        fun(value_x, 0x0123);
        fun(value_y, 0x0456);
    }

    template <typename F>
    bool dispatch(std::uint32_t tag, F& fun)
    {
        bool result = true;
        switch (tag) {
        case 0x0123: {
            fun(value_x);
            break;
        }
        case 0x0456: {
            fun(value_y);
            break;
        }
        default: {
            result = false;
            break;
        }
        }
        return result;
    }

    std::set<std::uint16_t> required_fields(void)
    {
        return {0x0123};
    }
};

#define EXPECT_TLVSTYLE_OPTIONALARRAY_EQ(one, another) \
    do {                                               \
        EXPECT_EQ(one.value_x, another.value_x);       \
        EXPECT_EQ(one.value_y, another.value_y);       \
    } while (0)

#define EXPECT_TLVSTYLE_OPTIONALARRAY_ARRAY_EQ(reference, actual)              \
    do {                                                                       \
        EXPECT_EQ(reference.size(), actual.size());                            \
        for (std::size_t cmp_i = 0; cmp_i < reference.size(); cmp_i++) {       \
            EXPECT_TLVSTYLE_OPTIONALARRAY_EQ(reference[cmp_i], actual[cmp_i]); \
        }                                                                      \
    } while (0)

}  // namespace vsomeip
}  // namespace test
}  // namespace com
}  // namespace ara

#endif  //_DATATYPES_H_
