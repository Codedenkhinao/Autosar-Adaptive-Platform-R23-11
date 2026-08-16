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

#ifndef ARA_EXEC_INTERNAL_EXEC_ARGUMENTS_H_
#define ARA_EXEC_INTERNAL_EXEC_ARGUMENTS_H_

#include "ara/core/string.h"
#include "ara/core/vector.h"

#include <string>

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief Helper class for managing execution arguments.
///
/// The class collects/stores arguments and provides access to them in a form suitable
/// for POSIX exec-family finctinos.
///
/// @uptrace{SWS_EM_01012, 6bf1bfff8e530f84ad90b3c4c9374f35028a8f9e}
class ExecArguments final
{
public:
    ExecArguments();
    explicit ExecArguments(size_t reserve);
    explicit ExecArguments(const ara::core::Vector<ara::core::String>& arguments);
    ExecArguments(const ExecArguments& other);

    ExecArguments& operator=(const ExecArguments&) = delete;

    /// @brief AddArgument adds one argument to the internal collection
    ///
    /// @param argument the argument value
    void AddArgument(const ara::core::String& argument);

    /// @brief Return NULL-terminated array of pointers to arguments.
    ///
    /// @note execv() should use it in this way: execv("", const_cast<char* const*>(GetArgv()));
    /// @note Any call for AddArgument() invalidates the earlier returned value.
    const char* const* GetArgv();

private:
    ara::core::Vector<ara::core::String> arguments_;
    ara::core::Vector<const char*> argv_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_EXEC_ARGUMENTS_H_
