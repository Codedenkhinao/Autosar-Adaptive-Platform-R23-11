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

#include "find_process_client.h"
#include "ara/exec/internal/findprocess/posix_shared_robust_mutex_wrapper.h"

namespace ara
{
namespace exec
{
namespace internal
{
namespace findprocess
{

ara::core::Result<ara::core::Optional<FindProcessResult>> FindProcessClient::FindProcess(const pid_t pid,
    ara::log::Logger* const log)
{
    // Lock the mutex to ensure that the required data_ has been
    // initialized.
    // std::lock_guard<std::mutex> might throw an exception.
    try {
        std::lock_guard<std::mutex> lock(lock_);
        if (!data_) {
            data_ = std::make_unique<LookupData>();
        }

        if (!data_->IsInitialized()) {
            ara::core::Result<void> res = data_->LoadSharedMem();
            if (!res.HasValue()) {
                return ara::core::Result<ara::core::Optional<FindProcessResult>>::FromError(res.Error());
            }
        }
    } catch (PosixSharedRobustMutexWrapper::PosixSharedRobustMutexWrapperException&) {
        return ara::core::Result<ara::core::Optional<FindProcessResult>>::FromError(
            ara::exec::FindProcessErrc::kInternalError);
    }
    return data_->FindProcess(pid, log);
}

}  // namespace findprocess
}  // namespace internal
}  // namespace exec
}  // namespace ara
