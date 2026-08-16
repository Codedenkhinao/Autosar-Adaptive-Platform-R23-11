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

#include "ara/exec/find_process.h"
#include "find_process_client.h"

#include "ara/core/promise.h"
#include "ara/core/result.h"

#include <thread>

namespace ara
{
namespace exec
{

namespace
{
/// @brief Static instance
ara::exec::internal::findprocess::FindProcessClient findProcessClient_;
}  // namespace

ara::core::Future<ara::core::Optional<FindProcessResult>> FindProcess(pid_t pid, ara::log::Logger* const log)
{
    ara::core::Promise<ara::core::Optional<FindProcessResult>> promise;
    ara::core::Future<ara::core::Optional<FindProcessResult>> future = promise.get_future();
    std::thread(
        [](ara::core::Promise<ara::core::Optional<FindProcessResult>>&& p, pid_t pid_, ara::log::Logger* const log_) {
            ara::core::Result<ara::core::Optional<FindProcessResult>> res = findProcessClient_.FindProcess(pid_, log_);
            if (res.HasValue()) {
                p.set_value(std::move(res.Value()));
            } else {
                p.SetError(std::move(res.Error()));
            }
        },
        std::move(promise),
        pid,
        log)
        .detach();
    return future;
}

}  // namespace exec
}  // namespace ara
