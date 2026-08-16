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

#ifndef ARA_EXEC_INTERNAL_EXCEPTION_H_
#define ARA_EXEC_INTERNAL_EXCEPTION_H_

#include "ara/core/string.h"

#include <stdexcept>

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief Base class for all Execution Management exceptions.
class Exception : public std::exception
{
    using Parent = std::exception;

public:
    /// @brief Constructor.
    ///
    /// @param message A string message.
    explicit Exception(const ara::core::String& message) noexcept
        : Parent()
        , message_(message)
    { }

    /// @brief Constructor.
    ///
    /// @param message A C-string message.
    explicit Exception(const char* const message) noexcept
        : Parent()
        , message_(message)
    { }

    /// @brief Gets the string message
    ///
    /// @returns the string stored in this exception containing the message.
    virtual const ara::core::String& GetMessage() const noexcept
    {
        return message_;
    }

    /// @brief Gets the C-string message
    ///
    /// @returns the C-string stored in this exception containing the message.
    virtual const char* what() const noexcept override
    {
        return message_.c_str();
    }

private:
    /// @brief String containing a message.
    ara::core::String message_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_EXCEPTION_H_
