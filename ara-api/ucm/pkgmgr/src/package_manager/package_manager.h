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

#ifndef ARA_UCM_PKGMGR_PACKAGE_MANAGER_PACKAGE_MANAGER_H_
#define ARA_UCM_PKGMGR_PACKAGE_MANAGER_PACKAGE_MANAGER_H_

// std
#include <memory>  // unique_ptr
// ara
#include "ara/log/logger.h"
#include "ara/ucm/packagemanagement_skeleton.h"  // skeleton::PackageManagementSkeleton

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class PackageManagerImpl;

/// @brief This is the implementation of the PackageManagement service interface
/// which can be used by clients to install, update or uninstall applications,
/// configuration data, calibration data or manifests.
class PackageManager : public ara::ucm::skeleton::PackageManagementSkeleton
{
    using Skeleton = ara::ucm::skeleton::PackageManagementSkeleton;

public:
    /// @brief Initializes a new instance of this service with the given instance id
    ///
    /// @param instance_id Instance identifier required by ara com
    explicit PackageManager(ara::com::InstanceIdentifier instance_id) noexcept;

    /// @brief Set an implementation for this service
    ///
    /// The sequence to initialize UCM is as follows: first create this class, then create PackageManagerImpl, then
    /// connect them by using this function. In this way the dependency between the instances is broken. Please note
    /// that by calling this function the current class takes an ownership over an instance of PackageManagerImpl.
    ///
    /// @param implementation to be set
    ///
    /// @returns nothing
    void SetImplementation(std::unique_ptr<PackageManagerImpl> implementation) noexcept;

    /// @brief Activate the processed components.
    ///
    /// @param option for activation
    /// @return The result of the activate operation, which specifies if the
    /// operation was successful.
    ///
    /// @uptrace{SWS_UCM_00025, 51b32236d5eb3dcb5a7cdeb54854c0563ecefbe3}
    /// @uptrace{SWS_UCM_00099, 1947fc740a25146e7357f89f6021616cbb051640}
    /// TODO: UCM cannot update itself currently
    /// @uptrace{SWS_UCM_00100}
    /// TODO: UCM cannot update host currently
    /// @uptrace{SWS_UCM_00101}
    /// @uptrace{SWS_UCM_00085, 8e3bf330c39d9e3efbebecfa60b2c1282e0528d0}
    /// @uptrace{SWS_UCM_00153, 742cb93a48f2e7d026f37c5dbc776c48602ab831}
    /// @uptrace{SWS_UCM_00154, 8bf9580f59d19108febf06a764bb10a48224873d}
    /// @uptrace{SWS_UCM_00261, f7cb2eba33adadd656a743174d1622bbc63e6f1f}
    /// @uptrace{SWS_UCM_00263, 6840cb06728ed67a711786023546bc8b4865f1a2}
    /// @uptrace{SWS_UCM_00242, 73214f4c5fcf508c981481a552fccc1019e95708}
    /// @uptrace{SWS_UCM_00281, 3db46661bca746546729e8a74d18394158ec6cad}
    auto Activate() noexcept -> decltype(Skeleton::Activate()) override;

    /// @brief Abort an ongoing processing of a Software Package.
    ///
    /// @param id Transfer ID of Software Package.
    ///
    /// @return The result of cancelling operation, which specifies if the
    /// it was successful.
    /// TODO: ReVerify the functionalty.
    /// @uptrace{SWS_UCM_00003, 0b265b01624d87a97e8603cfc2e0d4e853320271}
    /// @uptrace{SWS_UCM_00167}
    auto Cancel(const TransferIdType& id) noexcept -> decltype(Skeleton::Cancel(id)) override;

    /// @brief Delete a transferred Software Package.
    ///
    /// @param id Transfer ID of Software Package.
    ///
    /// @return The result of operation, which specifies if the
    /// request was successful.
    ///
    /// @uptrace{SWS_UCM_00021, b60dc63985b81ee22a37dc191bc08245fb6da304}
    auto DeleteTransfer(const TransferIdType& id) noexcept -> decltype(Skeleton::DeleteTransfer(id)) override;

    /// @brief Finish the processing for the current set of
    /// processed Software Packages. Cleanup all data of the processing
    /// including the sources of the Software Packages.
    ///
    /// @return The result of the finish operation, which specifies if the
    /// operation was successful.
    ///
    /// @uptrace{SWS_UCM_00020, 0d31e8afbfbd0bdcd60e93292fc00a495381cfca}
    /// @uptrace{SWS_UCM_00259, 567d87e04f8b8bbc9e47b34c64e9e2a0d8885056}
    auto Finish() noexcept -> decltype(Skeleton::Finish()) override;

    /// @brief Retrieve all actions performed by UCM in provided time range.
    ///
    /// @param timestampGE  begin (left side) of the time window, inclusive (Greater-or-Equal)
    /// @param timestampLT  end (right side) of the time window, exclusive (Less-Than)
    ///
    /// @returns the list of all actions performed by UCM in provided time range
    ///
    /// @uptrace{SWS_UCM_00115, 2f096ac59fbace266d2c5f603dff170f83f63bf2}
    /// TODO: Implement AR-111662 and AR-116516
    /// @uptrace{SWS_UCM_00160, 6a456ed8248f7dbdcadefcc3a881bd76d33fd7d6}
    auto GetHistory(const std::uint64_t& timestampGE, const std::uint64_t& timestampLT) noexcept
        -> decltype(Skeleton::GetHistory(timestampGE, timestampLT)) override;

    /// @brief Get the UCM Instance Identifier.
    ///
    /// @return The Identifier of UCM Instance.
    auto GetId() noexcept -> decltype(Skeleton::GetId()) override;

    /// @brief Retrieve a list of SoftwareClusters that have pending changes.
    /// The returned list includes all SoftwareClusters that are to be added,
    /// updated or removed. The list of changes is extended
    /// in the course of processing software Packages.
    ///
    /// @return List of SoftwareClusters that are in state kAdded,
    /// kUpdating or kRemoved.
    ///
    /// @uptrace{SWS_UCM_00030, 7d591bcbe5ea0abd1d315c3f89a8378d84ced6b7}
    auto GetSwClusterChangeInfo() noexcept -> decltype(Skeleton::GetSwClusterChangeInfo()) override;

    /// @brief Retrieve a list of SoftwareClusters.
    ///
    /// @return List of installed SoftwareClusters that are in state kPresent.
    ///
    /// @uptrace{SWS_UCM_00004, 54120a5c8005849371f39360d2fd4e216fdd9bbd}
    auto GetSwClusterInfo() noexcept -> decltype(Skeleton::GetSwClusterInfo()) override;

    /// @brief Retrieve a Software Package list.
    ///
    /// @return List of all Software Packages that have been successfully
    /// transferred and are ready to be installed.
    ///
    /// TODO: marked obsolete, remove when removed from spec
    /// @uptrace{SWS_UCM_00069, e1d9dad44f6f70972781128a7eceabc1e8350cf0}
    auto GetSwPackages() noexcept -> decltype(Skeleton::GetSwPackages()) override;

    /// @brief Retrieve a Software Clusters manifest data.
    ///
    /// @return Manifest data
    ///
    /// @uptrace{SWS_UCM_00311}
    auto GetSwClusterManifestInfo(const SwNameType& swName) noexcept
        -> decltype(Skeleton::GetSwClusterManifestInfo(swName)) override;

    /// @brief Get the progress of the currently processed Software Package.
    ///
    /// @param id Transfer ID of Software Package.
    ///
    /// @return The progress of the current package processing (0x00 - 0x64).
    ///
    /// @uptrace{SWS_UCM_00018, 84a310bd45c5ae000ada1dc17f1302ba7bb9a0b3}
    auto GetSwProcessProgress(const TransferIdType& id) noexcept
        -> decltype(Skeleton::GetSwProcessProgress(id)) override;

    /// @brief Process transferred Software Package.
    ///
    /// @param id Transfer ID of Software Package.
    ///
    /// @return The result of processing, which specifies if the
    /// operation was successful.
    ///
    /// @uptrace{SWS_UCM_00001, 9da6dc21e02d92b81d6f3b264ab6b54301c0811b}
    /// @uptrace{SWS_UCM_00137, 655d5ddac4e52418166c5dc069a651e0ceb5c2d4}
    /// TODO: Implement defined order AR-120246
    /// @uptrace{SWS_UCM_00277}
    auto ProcessSwPackage(const TransferIdType& id) noexcept -> decltype(Skeleton::ProcessSwPackage(id)) override;

    /// @brief Revert the changes done by processing (ProcessSwPackage) of one
    /// or several software packages.
    ///
    /// @return The result of the revert operation, which specifies if the
    /// operation was successful.
    ///
    /// @uptrace{SWS_UCM_00024, 3e3e68affee1f49ba5bf5aea475c42221d27d3e1}
    auto RevertProcessedSwPackages() noexcept -> decltype(Skeleton::RevertProcessedSwPackages()) override;

    /// @brief Rollback the system to the state
    /// before the packages were processed.
    ///
    /// @return The result of the rollback operation, which specifies if the
    /// operation was successful.
    ///
    /// @uptrace{SWS_UCM_00005, b65b510e652e67989fcbe115b5e8b5f1895ec741}
    /// @uptrace{SWS_UCM_00111, 0fd160fff6e32e202a6aab78bfe4207a69f9fe28}
    /// @uptrace{SWS_UCM_00155, c1d53900d0df783edff9a9acf0669e46fca4e67e}
    /// @uptrace{SWS_UCM_00261, f7cb2eba33adadd656a743174d1622bbc63e6f1f}
    /// @uptrace{SWS_UCM_00110, 0b6f5384fadbe10dab26fb6075881d6fd012a470}
    /// @uptrace{SWS_UCM_00282, 4a59bf84be8ed7ebb5a1a28e395c191b2acb9065}
    auto Rollback() noexcept -> decltype(Skeleton::Rollback()) override;

    /// @brief Block-wise transfer of a Software Package.
    ///
    /// @param id Transfer ID of the currently running request.
    /// @param data Data block of the Software Package.
    /// @param blockCounter Block counter of the current block.
    ///
    /// @return The result of transferring current data block, which specifies if the
    /// sw package has been successfully transferred.
    ///
    /// @uptrace{SWS_UCM_00007, 1f06ff0dbb62befd08052e7695c09b0f3a05cbbf}
    /// @uptrace{SWS_UCM_00008, f400298ac5a56430ea4e5109cab7425b31a15126}
    auto TransferData(const TransferIdType& id, const ByteVectorType& data, const std::uint64_t& blockCounter) noexcept
        -> decltype(Skeleton::TransferData(id, data, blockCounter)) override;

    /// @brief Finish the transfer of a Software Package.
    ///
    /// @param id Transfer ID of the currently running request.
    ///
    /// @return The result of finishing this sw package transfer, which specifies if the
    /// sw package has been successfully transferred.
    ///
    /// @uptrace{SWS_UCM_00007, 1f06ff0dbb62befd08052e7695c09b0f3a05cbbf}
    /// @uptrace{SWS_UCM_00010, 51f4427c62246fc8068bbe5f948197df0b597cb5}
    /// TODO: Implements-AR-116624
    /// @uptrace{SWS_UCM_00103, 973496ab86ae72c751c5168d45a8789016c0369b}
    auto TransferExit(const TransferIdType& id) noexcept -> decltype(Skeleton::TransferExit(id)) override;

    /// @brief Start the transfer of a Software Package.
    /// Transfer Id for subsequent calls to TransferData will be generated
    /// and returned as a part of TransferStartOutput.
    ///
    /// @param size Size (in bytes) of the Software Package to be transferred.
    ///
    /// @return The struct which contains the result of the transfer start operation
    /// and transfer id generated for this operation.
    ///
    /// @uptrace{SWS_UCM_00007, 1f06ff0dbb62befd08052e7695c09b0f3a05cbbf}
    /// @uptrace{SWS_UCM_00088, 2c554af2e9b7d2245f4a77c537c6c6c98f81081a}
    auto TransferStart(const std::uint64_t& size) noexcept -> decltype(Skeleton::TransferStart(size)) override;

    /// @brief Smart pointer to the implementation class
    std::unique_ptr<PackageManagerImpl> impl_;

private:
    /// @brief Logger for logging errors
    const ara::log::Logger& log_{ara::log::CreateLogger("PKGM", "Package Manager", ara::log::LogLevel::kVerbose)};
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_PACKAGE_MANAGER_PACKAGE_MANAGER_H_
