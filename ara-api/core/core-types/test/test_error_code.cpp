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

#include "ara/core/error_code.h"
#include "ara/core/future_error_domain.h"

#include "test_domain.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <type_traits>

using ::testing::Eq;
using ::testing::Not;
using ::testing::Ref;
using ::testing::NotNull;

TEST(ErrorCodeTest, StaticTypeProperties)
{
    EXPECT_TRUE(std::is_trivially_copy_constructible<ara::core::ErrorCode>::value);
    EXPECT_TRUE(std::is_trivially_move_constructible<ara::core::ErrorCode>::value);
    EXPECT_TRUE(std::is_trivially_copy_assignable<ara::core::ErrorCode>::value);
    EXPECT_TRUE(std::is_trivially_move_assignable<ara::core::ErrorCode>::value);
    EXPECT_TRUE(std::is_trivially_destructible<ara::core::ErrorCode>::value);
    EXPECT_TRUE(std::is_nothrow_destructible<ara::core::ErrorCode>::value);

    EXPECT_TRUE(std::is_trivially_copyable<ara::core::ErrorCode>::value);
    EXPECT_TRUE(std::is_standard_layout<ara::core::ErrorCode>::value);
}

TEST(ErrorCodeTest, Constructor1_WorksConstexpr)
{
    using namespace ara::core;

    constexpr ErrorDomain const& domain = GetTestErrorDomain();

    // 2-arguments ctor
    constexpr ErrorCode const error1b(TestErrc::some_error, 11);
    constexpr ErrorDomain const& errorDomain1b = error1b.Domain();
    constexpr ErrorDomain::CodeType const code1b = error1b.Value();
    constexpr ErrorDomain::SupportDataType const errorExtra1b = error1b.SupportData();
    EXPECT_THAT(errorDomain1b, Ref(domain));
    EXPECT_THAT(code1b, Eq(static_cast<ErrorDomain::CodeType>(TestErrc::some_error)));
    EXPECT_THAT(errorExtra1b, Eq(11));

    // 1-argument ctor
    constexpr ErrorCode const error1c(TestErrc::some_error);
    constexpr ErrorDomain const& errorDomain1c = error1c.Domain();
    constexpr ErrorDomain::CodeType const code1c = error1c.Value();
    constexpr ErrorDomain::SupportDataType const errorExtra1c = error1c.SupportData();
    EXPECT_THAT(errorDomain1c, Ref(domain));
    EXPECT_THAT(code1c, Eq(static_cast<ErrorDomain::CodeType>(TestErrc::some_error)));
    EXPECT_THAT(errorExtra1c, Eq(0));
}

TEST(ErrorCodeTest, Constructor2_WorksConstexpr)
{
    using namespace ara::core;

    constexpr ErrorDomain const& domain = GetTestErrorDomain();
    constexpr ErrorDomain::CodeType const code = static_cast<ErrorDomain::CodeType>(TestErrc::some_error);

    // 3-arguments ctor
    constexpr ErrorCode const error3b(code, GetTestErrorDomain(), 14);
    constexpr ErrorDomain const& errorDomain3b = error3b.Domain();
    constexpr ErrorDomain::CodeType const code3b = error3b.Value();
    constexpr ErrorDomain::SupportDataType const errorExtra3b = error3b.SupportData();
    EXPECT_THAT(errorDomain3b, Ref(domain));
    EXPECT_THAT(code3b, Eq(static_cast<ErrorDomain::CodeType>(TestErrc::some_error)));
    EXPECT_THAT(errorExtra3b, Eq(14));

    // 2-arguments ctor
    constexpr ErrorCode const error3c(code, GetTestErrorDomain());
    constexpr ErrorDomain const& errorDomain3c = error3c.Domain();
    constexpr ErrorDomain::CodeType const code3c = error3c.Value();
    constexpr ErrorDomain::SupportDataType const errorExtra3c = error3c.SupportData();
    EXPECT_THAT(errorDomain3c, Ref(domain));
    EXPECT_THAT(code3c, Eq(static_cast<ErrorDomain::CodeType>(TestErrc::some_error)));
    EXPECT_THAT(errorExtra3c, Eq(0));
}

TEST(ErrorCodeTest, Constructor_Implicit_WorksConstexpr)
{
    using namespace ara::core;

    constexpr ErrorCode const error = TestErrc::some_error;

    constexpr ErrorDomain::CodeType const errorValue = error.Value();
    constexpr ErrorDomain::SupportDataType const errorExtra = error.SupportData();
    constexpr ErrorDomain const& errorDomain = error.Domain();
    EXPECT_THAT(errorValue, Eq(static_cast<ErrorDomain::CodeType>(TestErrc::some_error)));
    EXPECT_THAT(errorExtra, Eq(0));
    constexpr ErrorDomain const& domain = GetTestErrorDomain();
    EXPECT_THAT(errorDomain, Ref(domain));
}

TEST(ErrorCodeTest, Comparison_IsConstexpr)
{
    constexpr ara::core::ErrorCode const error1 = TestErrc::some_error;
    constexpr ara::core::ErrorCode const error2 = TestErrc::some_error;

    constexpr bool const errorsAreSame = (error1 == error2);
    constexpr bool const errorsAreNotSame = (error1 != error2);
    EXPECT_THAT(errorsAreSame, true);
    EXPECT_THAT(errorsAreNotSame, false);
}

TEST(ErrorCodeTest, Equals_ConsidersDomain)
{
    ara::core::ErrorDomain::CodeType const code = 42;
    ara::core::ErrorCode const error1(code, GetTestErrorDomain());
    ara::core::ErrorCode const error2(code, ara::core::GetFutureErrorDomain());
    EXPECT_THAT(error1, Not(Eq(error2)));

    ara::core::ErrorCode const error3{static_cast<TestErrc>(code)};
    EXPECT_THAT(error3, Eq(error1));
}

TEST(ErrorCodeTest, Equals_ConsidersValue)
{
    ara::core::ErrorDomain::CodeType const code1 = 42;
    ara::core::ErrorDomain::CodeType const code2 = 43;
    ara::core::ErrorCode const error1(code1, GetTestErrorDomain());
    ara::core::ErrorCode const error2(code2, GetTestErrorDomain());
    EXPECT_THAT(error1, Not(Eq(error2)));

    ara::core::ErrorCode const error3(code1, GetTestErrorDomain());
    EXPECT_THAT(error3, Eq(error1));
}

TEST(ErrorCodeTest, Equals_IgnoresSupportData)
{
    ara::core::ErrorDomain::CodeType const code = 42;
    ara::core::ErrorCode const error1(code, GetTestErrorDomain());
    ara::core::ErrorCode const error2(code, GetTestErrorDomain(), 1234);
    ara::core::ErrorCode const error3(code, GetTestErrorDomain(), 56789);
    EXPECT_THAT(error1, Eq(error2));
    EXPECT_THAT(error1, Eq(error3));
    EXPECT_THAT(error2, Eq(error3));
}

TEST(ErrorCodeTest, CopyCtor_Works)
{
    using namespace ara::core;

    ErrorCode const error1 = TestErrc::some_error;
    ErrorCode const error2(error1);

    EXPECT_THAT(error2.Value(), Eq(static_cast<ErrorDomain::CodeType>(TestErrc::some_error)));
}

static void Sink(ara::core::ErrorCode const&)
{
    // Nothing to be done
}

TEST(ErrorCodeTest, CopyAssignment_Works)
{
    using namespace ara::core;

    ErrorCode error1 = TestErrc::some_error;
    Sink(error1);  // suppress a cppcheck redundantAssignment warning
    ErrorCode const error2 = future_errc::broken_promise;

    error1 = error2;
    EXPECT_THAT(error1.Value(), Eq(static_cast<ErrorDomain::CodeType>(future_errc::broken_promise)));
}

TEST(ErrorCodeTest, MoveCtor_Works)
{
    using namespace ara::core;

    ErrorCode const error(ErrorCode{TestErrc::some_error});
    EXPECT_THAT(error.Value(), Eq(static_cast<ErrorDomain::CodeType>(TestErrc::some_error)));
}

TEST(ErrorCodeTest, MoveAssignment_Works)
{
    using namespace ara::core;

    ErrorCode error1 = TestErrc::some_error;
    Sink(error1);  // suppress a cppcheck redundantAssignment warning
    ErrorCode error2 = future_errc::broken_promise;

    error1 = std::move(error2);
    EXPECT_THAT(error1.Value(), Eq(static_cast<ErrorDomain::CodeType>(future_errc::broken_promise)));
}

TEST(ErrorCodeTest, ThrowAsException_Works)
{
    ara::core::ErrorCode const error = TestErrc::some_error;

    bool wasThrown = false;
    try {
        error.ThrowAsException();
    } catch (TestException const& ex) {
        wasThrown = true;
        EXPECT_THAT(ex.Error(), Eq(error));
    }
    EXPECT_TRUE(wasThrown);
}
