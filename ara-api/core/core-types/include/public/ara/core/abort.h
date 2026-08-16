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

#ifndef APD_ARA_CORE_ABORT_H_
#define APD_ARA_CORE_ABORT_H_

#include <iostream>
#include <functional>

namespace ara
{
namespace core
{
namespace internal
{

[[noreturn]] void WithLock(std::function<void()> f);
void CallAbortHandler();

}  // namespace internal

/// @uptrace{SWS_CORE_00053, 045b49c80827d1dcbae5432dfdc335093ce3dc9d}
void AbortHandlerPrototype() noexcept;

/// @uptrace{SWS_CORE_00050, 7c00864e9f7c957a8a6ade979ce5cf1f78a8a664}
using AbortHandler = decltype(&AbortHandlerPrototype);

/// @uptrace{SWS_CORE_00051, 53ebeb137b8f3d624dcedb61d5fabd83006be914}
AbortHandler SetAbortHandler(AbortHandler handler) noexcept;

/// @uptrace{SWS_CORE_00052, d6b8986b84f0584e41fdb23afc015a6fab214262}
template <typename... Args>
[[noreturn]] void Abort(const Args&... args) noexcept
{
    internal::WithLock([args...]() {
        /// @uptrace{SWS_CORE_12403, 0e5c9b30d13a7051da5d54876d59118c2bd18199}
        std::cerr << "Explicit Operation Abortion: ";
        using expander = int[];
        expander{0, (static_cast<void>(std::cerr << args), 0)...};

        std::cerr << std::endl;

        internal::CallAbortHandler();
    });
}

}  // namespace core
}  // namespace ara

#endif  // APD_ARA_CORE_ABORT_H_
