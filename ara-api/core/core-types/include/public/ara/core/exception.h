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

#ifndef APD_ARA_CORE_EXCEPTIONS_H
#define APD_ARA_CORE_EXCEPTIONS_H

#include "ara/core/error_code.h"

#include <exception>
#include <system_error>
#include <utility>
#include <ostream>

namespace ara
{
namespace core
{

/// @uptrace{SWS_CORE_00601, 179bfbef2d9db9b81dd7c78283042db1bfa1b024}
class Exception : public std::exception
{
    ErrorCode const mErrorCode;

public:
    /// @uptrace{SWS_CORE_00611, f0968792c1370966ae9d18b8dae5a90f1eece4d1}
    explicit Exception(ErrorCode err) noexcept
        : mErrorCode(std::move(err))
    { }

    /// @uptrace{SWS_CORE_00615, 7ae73adfb721c554c705ad80add7059c21293e9b}
    Exception(Exception&& other) = default;

    /// @uptrace{SWS_CORE_00616, a5d02742ab5b428d9f267d18fc9316962d098e8a}
    Exception& operator=(Exception&& other) & = default;

    /// @uptrace{SWS_CORE_00617, 3f9750b70f100b9a3db45fd33e00c6b2d949bee8}
    virtual ~Exception() = default;

    /// @uptrace{SWS_CORE_00613, 2393d1a7a1f8203f0e08741d9a571c471c7da973}
    ErrorCode const& Error() const noexcept
    {
        return mErrorCode;
    }

    /// @uptrace{SWS_CORE_00612, 84f2a9a0ddfbdae02fc7cdaf3742bba88743d667}
    char const* what() const noexcept override
    {
        return std::exception::what();
    }

protected:
    /// @uptrace{SWS_CORE_00614, 4413ed7e1bf41a06ed5dfda787f35d3d02190b5c}
    Exception& operator=(Exception const& other) = default;

    /// @uptrace{SWS_CORE_00618, 0407a48af7836760b82013eef25e7436cf794bce}
    Exception(Exception const& other) = default;
};

}  // namespace core
}  // namespace ara

#endif  // APD_ARA_CORE_EXCEPTIONS_H
