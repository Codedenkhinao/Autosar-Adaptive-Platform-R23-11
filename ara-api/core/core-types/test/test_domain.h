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

#ifndef APD_ARA_CORE_TEST_DOMAIN_H_
#define APD_ARA_CORE_TEST_DOMAIN_H_

#include "ara/core/error_code.h"
#include "ara/core/error_domain.h"
#include "ara/core/exception.h"

enum class TestErrc : ara::core::ErrorDomain::CodeType
{
    some_error = 1,
    another_error,
};

struct TestException : public ara::core::Exception
{
    explicit TestException(ara::core::ErrorCode err) noexcept
        : Exception(err)
    { }
};

class TestErrorDomain final : public ara::core::ErrorDomain
{
public:
    using Errc = TestErrc;
    using Exception = TestException;

    constexpr TestErrorDomain() noexcept
        : ErrorDomain(1234)
    { }

    char const* Name() const noexcept override
    {
        return "dummy";
    }

    char const* Message(ErrorDomain::CodeType errorCode) const noexcept override
    {
        static_cast<void>(errorCode);
        return "dummy";
    }

    void ThrowAsException(ara::core::ErrorCode const& errorCode) const noexcept(false) override
    {
        ara::core::ifc::ThrowOrTerminate<Exception>(errorCode);
    }
};

constexpr TestErrorDomain g_testErrorDomain;

inline constexpr ara::core::ErrorDomain const& GetTestErrorDomain() noexcept
{
    return g_testErrorDomain;
}

inline constexpr ara::core::ErrorCode MakeErrorCode(TestErrc code,
    ara::core::ErrorDomain::SupportDataType data) noexcept
{
    return ara::core::ErrorCode(static_cast<ara::core::ErrorDomain::CodeType>(code), GetTestErrorDomain(), data);
}

#endif  // APD_ARA_CORE_TEST_DOMAIN_H_
