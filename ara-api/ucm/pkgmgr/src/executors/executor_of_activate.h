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

#ifndef PACKAGE_MANAGER_EXECUTOR_OF_ACTIVATE_H
#define PACKAGE_MANAGER_EXECUTOR_OF_ACTIVATE_H

// std
// boost
// ara
#include "ara/core/future.h"  // ara::core::Future
#include "ara/core/promise.h"  // ara::core::Promise

// pkgmgr
#include "storage/filesystem_swcl_manager.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class FileSystemSWCLManager;
class FsmManager;
class UpdateRequestAdapter;

struct ExecutorOfActivate
{
    ExecutorOfActivate() noexcept = default;
    virtual ~ExecutorOfActivate() = default;

    ExecutorOfActivate(ExecutorOfActivate&&) = delete;
    ExecutorOfActivate& operator=(ExecutorOfActivate&&) = delete;
    ExecutorOfActivate(ExecutorOfActivate&) = delete;
    ExecutorOfActivate& operator=(ExecutorOfActivate&) = delete;

    /// @brief Perform the activation
    ///
    /// @param option for the activation
    /// TODO: Improve the dependency checking?
    /// @uptrace{SWS_UCM_00026, 243b4ac88c72a2c4fc6f59c3f46bf819f1031e19}
    /// @uptrace{SWS_UCM_00022, beddf391910d370d80df8b7a0fdbdddd0603ea4c}
    /// @uptrace{SWS_UCM_00257, faa76897e930a2d9036f15d0e55e16680981e251}
    /// @uptrace{SWS_UCM_00258, 0b014f2e30b4e6d1676636cea5d1a50bdd4bcc68}
    /// @uptrace{SWS_UCM_00263, 6840cb06728ed67a711786023546bc8b4865f1a2}
    /// @uptrace{SWS_UCM_00242, 73214f4c5fcf508c981481a552fccc1019e95708}
    /// @uptrace{SWS_UCM_00280, 4c40e6478ca1a8cab042b2e6d59b0393cf393134}
    /// TODO: Implement retry strategies AR-115917
    /// @uptrace{SWS_VUCM_00298}
    /// @uptrace{SWS_UCM_00260}
    /// @uptrace{SWS_UCM_00262}
    /// @uptrace{SWS_UCM_00281, 3db46661bca746546729e8a74d18394158ec6cad}
    /// @uptrace{SWS_UCM_00286, 46712a7aa117960870d28e78cb635ba4df4a79b2}
    /// @uptrace{SWS_UCM_00287, db3dec35dc8887fb77a6742e73d2a8a4031b9c86}
    virtual ara::core::Future<void> runInThread(FsmManager& fsm, std::unique_lock<std::mutex> lock) const noexcept;

    ara::core::Result<void, ara::core::ErrorCode> Activate(FileSystemSWCLManager& swclManager,
        UpdateRequestAdapter& smservice,
        ara::log::Logger& log) const noexcept;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // PACKAGE_MANAGER_EXECUTOR_OF_ACTIVATE_H
