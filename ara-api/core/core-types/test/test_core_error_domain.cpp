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

#include "ara/core/core_error_domain.h"
#include "ara/core/error_code.h"
#include "ara/core/exception.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <type_traits>

using ::testing::Eq;
using ::testing::NotNull;
using ::testing::Ref;

TEST(CoreErrorDomainTest, StaticTypeProperties)
{
    static_assert(std::is_enum<ara::core::CoreErrorDomain::Errc>::value, "Nested type Errc is not an enum");
    static_assert(std::is_same<ara::core::CoreErrorDomain::Errc, ara::core::CoreErrc>::value,
        "Nested type Errc is not the expected enum");

    static_assert(
        std::is_class<ara::core::CoreErrorDomain::Exception>::value, "Nested type Exception is not a class type");
    static_assert(std::is_base_of<ara::core::Exception, ara::core::CoreErrorDomain::Exception>::value,
        "Nested type Exception is not derived from ara::core::Exception");

    static_assert(std::is_final<ara::core::CoreErrorDomain>::value, "ErrorDomain subclass is not final");

    SUCCEED();
}

TEST(CoreErrorDomainTest, Name)
{
    constexpr ara::core::CoreErrorDomain core;

    EXPECT_THAT(core.Name(), Eq("Core"));
}

TEST(CoreErrorDomainTest, Message)
{
    constexpr ara::core::CoreErrorDomain core;

    ara::core::CoreErrc err = ara::core::CoreErrc::kInvalidArgument;
    ara::core::ErrorDomain::CodeType num = static_cast<ara::core::ErrorDomain::CodeType>(err);
    EXPECT_THAT(core.Message(num), Eq("Invalid argument"));

    ara::core::ErrorDomain::CodeType invalidNum = 0x12345678;
    EXPECT_THAT(core.Message(invalidNum), NotNull());
}

TEST(CoreErrorDomainTest, Throw)
{
    ara::core::ErrorCode const ec(ara::core::CoreErrc::kInvalidArgument);

    constexpr ara::core::CoreErrorDomain core;
    EXPECT_THROW(core.ThrowAsException(ec), ara::core::CoreException);
}

TEST(CoreErrorDomainTest, CoreErrorDomainAccessor)
{
    constexpr ara::core::ErrorDomain const& core = ara::core::GetCoreErrorDomain();

    EXPECT_THAT(core.Name(), Eq("Core"));
}

TEST(CoreErrorDomainTest, MakeErrorCodeOverload)
{
    ara::core::ErrorDomain const& core = ara::core::GetCoreErrorDomain();

    constexpr ara::core::ErrorCode ec = MakeErrorCode(ara::core::CoreErrc::kInvalidArgument, 0);

    EXPECT_THAT(ec.Domain(), Ref(core));
    EXPECT_THAT(ec.SupportData(), Eq(0));
    EXPECT_THAT(ec.Value(), Eq(static_cast<ara::core::ErrorDomain::CodeType>(ara::core::CoreErrc::kInvalidArgument)));
}
