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

#include "ara/core/abort.h"

#include <atomic>
#include <mutex>
#include <iostream>
#include <cstdlib>
#include <cassert>

namespace ara
{
namespace core
{

namespace internal
{
static std::atomic<ara::core::AbortHandler> g_abortHandler;
static std::mutex g_abortMutex;

[[noreturn]] void WithLock(std::function<void()> f)
{
    /// @uptrace{SWS_CORE_12407, 242abed5dea8d00072fcb1bdcc69628f8825fca7}
    std::lock_guard<std::mutex> lock(g_abortMutex);
    f();
    /// @uptrace{SWS_CORE_12402, fb772407998edec2904c1626cc658273c948b396}
    /// @uptrace{SWS_CORE_12405, 7676296e5dd14e6520081007a2df86136832a075}
    /// @uptrace{SWS_CORE_12406, 8c957aeb8eb2a0c32ffda86dfa6679b8d412e964}
    std::abort();
}

void CallAbortHandler()
{
    /// @uptrace{SWS_CORE_12404, 618c9505c0e10a5137fd1a38472e76584270424d}
    ara::core::AbortHandler const handler = g_abortHandler.load();
    if (handler != nullptr) {
        handler();
    }
}
}  // namespace internal

AbortHandler SetAbortHandler(AbortHandler handler) noexcept
{
    assert(internal::g_abortHandler.is_lock_free());

    AbortHandler oldHandler = internal::g_abortHandler.exchange(handler);
    return oldHandler;
}

}  // namespace core
}  // namespace ara
