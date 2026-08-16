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

#include <memory>

using ::testing::Eq;
using ::testing::Not;
using ::testing::IsEmpty;

// An allocator for strings that mimics the behavior of std::allocator
class StatelessStringAllocator
{
public:
    using size_type = size_t;
    using difference_type = ssize_t;
    using pointer = char*;
    using const_pointer = char const*;
    using reference = char&;
    using const_reference = char const&;
    using value_type = char;

    template <typename U>
    struct rebind
    {
        typedef StatelessStringAllocator other;
    };

    constexpr StatelessStringAllocator() noexcept = default;

    constexpr StatelessStringAllocator(StatelessStringAllocator const& other) noexcept = default;

    ~StatelessStringAllocator() = default;

    StatelessStringAllocator& operator=(StatelessStringAllocator const&) = default;

    pointer allocate(size_type n)
    {
        if (n == 0)
            return nullptr;
        pointer p = static_cast<char*>(::operator new(n));
        return p;
    }

    void deallocate(pointer p, size_t n)
    {
        static_cast<void>(n);
        // Note: p cannot be nullptr
        ::operator delete(p);
    }

    constexpr size_type max_size() const
    {
        return size_type(-1);
    }

    void construct(pointer p, const_reference val)
    {
        ::new (static_cast<void*>(p)) char(val);
    }

    void destroy(pointer p)
    {
        static_cast<void>(p);
    }
};

// Fine for the purpose of testing
using StatefulStringAllocator = StatelessStringAllocator;

TEST(BasicStringTest, TypeIsAvailableAndCompilable)
{
    ara::core::BasicString<std::allocator<char>> s1;
    ara::core::BasicString<> s2;

    SUCCEED();
}

TEST(BasicStringTest, SwapOverloadWorks)
{
    ara::core::BasicString<> s1 = "The Quick Brown Fox";
    ara::core::BasicString<> s2 = "Jumps Over the Lazy Dog";

    ara::core::swap(s1, s2);

    ASSERT_THAT(s1, Eq("Jumps Over the Lazy Dog"));
    ASSERT_THAT(s2, Eq("The Quick Brown Fox"));
}

TEST(BasicStringTest, ConstructWithCustomStatelessAllocator)
{
    ara::core::BasicString<StatelessStringAllocator> s;

    ASSERT_THAT(s, IsEmpty());
    ASSERT_THAT(s, Eq(""));
}

TEST(BasicStringTest, ConstructWithCustomStatefulAllocator)
{
    StatefulStringAllocator mem;

    ara::core::BasicString<StatefulStringAllocator> s(mem);
    ASSERT_THAT(s, IsEmpty());
    ASSERT_THAT(s, Eq(""));

    ara::core::BasicString<StatefulStringAllocator> s2("The Quick Brown Fox", mem);
    ASSERT_THAT(s2, Not(IsEmpty()));
    ASSERT_THAT(s2, Eq("The Quick Brown Fox"));
}
