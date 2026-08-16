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

#ifndef ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_STATE_H_
#define ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_STATE_H_

#include <memory>
// ara
#include "ara/core/future.h"
#include "ara/core/promise.h"
// ucm-libs
#include "transfer/receive_types.h"
// local
#include "ara/ucm/packagemanagement_common.h"  // PackageManagementStatusType

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class UcmInternalInfo;

class FsmManager;

/// @brief This class is the base class for all classes
/// that represent Package Manager States
/// such as Ready, Processing and so on
class PackageManagerState
{
    // This class should not have any members as sometimes it calls a destructor implicitely.
public:
    PackageManagerState() noexcept = default;
    virtual ~PackageManagerState() = default;

    /// @brief Activate the processed components.
    ///
    /// @param option Activate option (specifies the type of activation)
    ///
    /// @return The result of the pre-activate operation. Real result of activation should be
    /// tracked via the change of states of the UCM. If It switches to ACTIVATED, it succeeded,
    /// otherwise it will move to ROLLING-BACK and eventually to ROLLED-BACK.
    ///
    /// @uptrace{SWS_UCM_00025, 51b32236d5eb3dcb5a7cdeb54854c0563ecefbe3}
    /// @uptrace{SWS_UCM_00099, 1947fc740a25146e7357f89f6021616cbb051640}
    /// TODO: UCM cannot update itself currently
    /// @uptrace{SWS_UCM_00100}
    /// TODO: UCM cannot update host currently
    /// @uptrace{SWS_UCM_00101}
    /// @uptrace{SWS_UCM_00241, 08c8c28b1af9caee89d30cb3aebd5636978410ad}
    virtual ara::core::Future<void> Activate(FsmManager& owner, std::unique_lock<std::mutex> lock) noexcept;

    /// @brief Finish the processing for the current set of
    /// processed Software Packages. Cleanup all data of the processing
    /// including the sources of the Software Packages.
    ///
    /// @return The result of the finish operation, which specifies if the
    /// operation was successful.
    ///
    /// @uptrace{SWS_UCM_00020, 0d31e8afbfbd0bdcd60e93292fc00a495381cfca}
    /// @uptrace{SWS_UCM_00240, b055958f35b23e18e1cb0de1a05f70ab80e423c2}
    virtual ara::core::Future<void> Finish(FsmManager& owner, std::unique_lock<std::mutex> lock) noexcept;

    /// @brief Revert the changes done by processing (ProcessSwPackage) of one
    /// or several software packages.
    ///
    /// @return The result of the revert operation, which specifies if the
    /// operation was successful.
    ///
    /// @uptrace{SWS_UCM_00024, 3e3e68affee1f49ba5bf5aea475c42221d27d3e1}
    /// @uptrace{SWS_UCM_00279, 60451a958a14cc02588d9c2c196f58572435975c}
    /// @uptrace{SWS_UCM_00236, 4727c5d8d3538bcd097f79a2aeec8a80173b14db}
    /// @uptrace{SWS_UCM_00237, 131857daa01926f94b3e936ca4282fcbdf2deb46}
    virtual ara::core::Future<void> RevertProcessedSwPackages(FsmManager& owner,
        std::unique_lock<std::mutex> lock) noexcept;

    /// @brief Rollback the system to the state
    /// before the packages were processed.
    ///
    /// @return The result of the rollback operation, which specifies if the
    /// operation was successful.
    ///
    /// @uptrace{SWS_UCM_00005, b65b510e652e67989fcbe115b5e8b5f1895ec741}
    /// @uptrace{SWS_UCM_00239, b0f20f2d813eb64c3f52f32ea6152a5b7e134b30}
    virtual ara::core::Future<void> Rollback(FsmManager& owner, std::unique_lock<std::mutex> lock) noexcept;

    /// @brief Process transferred Software Package.
    ///
    /// @param id Transfer ID of Software Package.
    ///
    /// @return The result of processing, which specifies if the
    /// operation was successful.
    ///
    /// @uptrace{SWS_UCM_00001, 9da6dc21e02d92b81d6f3b264ab6b54301c0811b}
    /// @uptrace{SWS_UCM_00266, a32ebc3b57e65195a834b18094b14ce7ab2b04e7}
    /// @uptrace{SWS_UCM_00267}
    virtual ara::core::Future<void> ProcessSwPackage(FsmManager& owner,
        const TransferIdType& id,
        const UcmInternalInfo& info,
        std::unique_lock<std::mutex> lock) noexcept;

    /// Internal messages. (For details please see the "Figure 7.5: State Machine for the package processing using
    /// service interface: PackageManagement" in "Specification of Update and Configuration Management")
    virtual void Done(FsmManager& owner, ara::core::Promise<void>) noexcept;

    virtual void RollbackDone(FsmManager& owner) noexcept;

    virtual void OnProcessSwPackageSucceeded(FsmManager& owner) noexcept;

    virtual void OnProcessSwPackageFailed(FsmManager& owner) noexcept;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PACKAGE_MANAGER_STATE_PACKAGE_MANAGER_STATE_H_
