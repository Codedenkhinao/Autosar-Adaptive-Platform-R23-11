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

#ifndef PACKAGE_MANAGER_EXECUTOR_OF_VERIFY_H
#define PACKAGE_MANAGER_EXECUTOR_OF_VERIFY_H

// std
// boost
// ara
#include "ara/core/future.h"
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

class ExecutorOfVerify
{
public:
    ExecutorOfVerify() noexcept = default;
    virtual ~ExecutorOfVerify() = default;

    ExecutorOfVerify(ExecutorOfVerify&&) = delete;
    ExecutorOfVerify& operator=(ExecutorOfVerify&&) = delete;
    ExecutorOfVerify(ExecutorOfVerify&) = delete;
    ExecutorOfVerify& operator=(ExecutorOfVerify&) = delete;

    /// @brief Perform the verification
    ///
    /// @param option for the verification. Comes from ACTIVATING
    /// @uptrace{SWS_UCM_00154, 8bf9580f59d19108febf06a764bb10a48224873d}
    /// @uptrace{SWS_UCM_00155, c1d53900d0df783edff9a9acf0669e46fca4e67e}
    /// @uptrace{SWS_UCM_00085, 8e3bf330c39d9e3efbebecfa60b2c1282e0528d0}
    /// @uptrace{SWS_UCM_00107, fe5a90cd6b652044e515c9bf808ac2bb27f67001}
    /// @uptrace{SWS_UCM_00293, 22b4a514945ea63c7c2bfb9dbf9d5c8469336825}
    /// @uptrace{SWS_UCM_00264}
    virtual void runInThread(std::unique_ptr<ara::core::Promise<void>> activatePromise,
        FsmManager& fsm,
        std::unique_lock<std::mutex> lock) noexcept;

    virtual void runInThreadAfterReboot(FsmManager& fsm, std::unique_lock<std::mutex> lock) noexcept;

public:
    ara::core::Result<void> Verify(bool needToReboot,
        FileSystemSWCLManager& swclManager,
        UpdateRequestAdapter& smservice,
        ara::log::Logger& log) const noexcept;
    ara::core::Result<void> VerifyBeforeRestart() const noexcept;
    ara::core::Result<void> VerifyOnRestart(bool needToReboot,
        UpdateRequestAdapter& smservice,
        ara::log::Logger& log) const noexcept;
    ara::core::Result<void> VerifyAfterRestart(FileSystemSWCLManager& swclManager,
        UpdateRequestAdapter& smservice,
        ara::log::Logger& log) const noexcept;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // PACKAGE_MANAGER_EXECUTOR_OF_VERIFY_H
