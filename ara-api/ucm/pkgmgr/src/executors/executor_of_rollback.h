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

#ifndef PACKAGE_MANAGER_EXECUTOR_OF_ROLLBACK_H
#define PACKAGE_MANAGER_EXECUTOR_OF_ROLLBACK_H

// std
// boost
// ara
#include "ara/core/future.h"
// generated
// ucm-libs
// pkgmgr
#include "storage/filesystem_swcl_manager.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class FsmManager;
class FileSystemSWCLManager;
class UpdateRequestAdapter;

struct ExecutorOfRollback
{
    ExecutorOfRollback() noexcept = default;
    virtual ~ExecutorOfRollback() = default;

    ExecutorOfRollback(ExecutorOfRollback&&) = delete;
    ExecutorOfRollback& operator=(ExecutorOfRollback&&) = delete;
    ExecutorOfRollback(ExecutorOfRollback&) = delete;
    ExecutorOfRollback& operator=(ExecutorOfRollback&) = delete;

    /// @brief Perform the rollback
    ///
    /// @uptrace{SWS_UCM_00005, b65b510e652e67989fcbe115b5e8b5f1895ec741}
    /// @uptrace{SWS_UCM_00110, 0b6f5384fadbe10dab26fb6075881d6fd012a470}
    /// TODO:
    /// @uptrace{SWS_UCM_00299}
    /// @uptrace{SWS_UCM_00300, 0786f697dcd71020e24a6b5ddcc03b52f009927b}
    /// TODO:
    /// @uptrace{SWS_UCM_00302}
    /// @uptrace{SWS_UCM_00286, 46712a7aa117960870d28e78cb635ba4df4a79b2}
    /// @uptrace{SWS_UCM_00287, db3dec35dc8887fb77a6742e73d2a8a4031b9c86}
    virtual void runInThread(FsmManager& fsm, std::unique_lock<std::mutex> lock) const noexcept;

    bool SmPrepareRollback(FileSystemSWCLManager& swclManager,
        UpdateRequestAdapter& smservice,
        ara::log::Logger& log) const noexcept;
    bool SmResetMachine(bool needToReboot, UpdateRequestAdapter& smservice, ara::log::Logger& log) const noexcept;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // PACKAGE_MANAGER_EXECUTOR_OF_ROLLBACK_H
