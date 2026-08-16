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

#ifndef ARA_EXEC_INTERNAL_CONFIG_ENTER_EXIT_TIMEOUT_H_
#define ARA_EXEC_INTERNAL_CONFIG_ENTER_EXIT_TIMEOUT_H_

#include "ara/core/optional.h"
#include "apd/manifestreader/manifest_node.h"

#include <chrono>

namespace ara
{
namespace exec
{
namespace internal
{
namespace config
{

/// @brief EnterExitTimeout represents Startup and Shutdown timeouts for States and Processes.
struct EnterExitTimeout final
{
    EnterExitTimeout();

    ara::core::Optional<std::chrono::nanoseconds> GetEnterTimeout() const noexcept
    {
        if (enterTimeout_.has_value()) {
            return std::chrono::nanoseconds(*enterTimeout_);
        } else {
            return ara::core::nullopt;
        }
    }
    std::chrono::nanoseconds GetExitTimeout() const noexcept
    {
        return std::chrono::nanoseconds(exitTimeout_);
    }

    ara::core::Optional<std::int64_t> enterTimeout_;
    std::int64_t exitTimeout_;
};

}  // namespace config
}  // namespace internal
}  // namespace exec
}  // namespace ara

MR_HEADER(ara::exec::internal::config::EnterExitTimeout)
    MR_OPTIONAL_FIELD("enter_timeout_ns", enterTimeout_)
    MR_FIELD("exit_timeout_ns", exitTimeout_)
MR_FOOTER

#endif  // ARA_EXEC_INTERNAL_CONFIG_ENTER_EXIT_TIMEOUT_H_
