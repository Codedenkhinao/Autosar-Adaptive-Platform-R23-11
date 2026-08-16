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

#ifndef ARA_UCM_PKGMGR_SAMPLE_PACKAGE_MANAGEMENT_APP_H_
#define ARA_UCM_PKGMGR_SAMPLE_PACKAGE_MANAGEMENT_APP_H_

#include "ara/log/logger.h"
#include "data_transfer.h"
#include "ara/core/string.h"
#include "ara/log/logger.h"
#include "data_transfer.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

using ara::ucm::PackageManagementStatusType;

template <class PackageManagementService>
class PackageManagementApp
{
public:
    PackageManagementApp(std::mutex& currentStatusMutex,
        PackageManagementStatusType& currentStatusBuffer,
        ara::core::String const& logPrefix);

    ~PackageManagementApp();

    void SetSubscriptionStateChangeHandler(std::function<void(ara::com::SubscriptionState substate)> handler);

    const PackageManagementStatusType& GetCurrentStatus() const;

    /// @brief Initializes this object with the given service.
    ///
    /// @return True if initialization is successful, else false
    bool Init(std::shared_ptr<PackageManagementService> service);

    /// @brief Transfers a software package that is located at the given path
    ///
    /// @param[in] packagePath The full file path to a software package archive
    /// @param[out] lastTransferId The transfer id equivalent to the current session fetched from the DataTransfer
    /// object
    ///
    /// @return True if the package has been successfully transferred, else false
    bool TransferSoftwarePackage(const ara::core::String& packagePath, ara::ucm::TransferIdType& lastTransferId);

    /// @brief Delete transferd software packages
    ///
    /// @return True if the packages has been successfully deleted, else false
    bool DeleteSoftwarePackages() const;

    /// @brief Installs a software package that has been transferred.
    /// @param[in] transferId the id of the software package that will be installed
    /// @return True If the installation was successful, else false.
    bool ProcessSwPackage(TransferIdType transferId) const;

    /// @brief Calls Activate
    ///
    /// @return True if the activation was successful, else false.
    bool Activate() const;
    ///@brief Finish to finalize the installation process.
    ///
    /// @return True If the finalization was successful, else false.
    bool Finish() const;
    /// @brief Rollbacks the latest software package that has been install and set
    /// to be Activated.
    ///
    /// @return True If the rollback was successful, else false.
    bool Rollback() const;
    /// @brief Cancel the current processing
    ///
    /// @param processingTransferId Id of the package being processed
    ///
    /// @return CancelReturnType.
    bool Cancel(ara::ucm::TransferIdType processingTransferId) const;
    /// @brief Revert processed SW packages
    ///
    /// @returns True If the RevertProcessedSwPackages was successful, else false.
    bool RevertProcessedSwPackages() const;

    /// @brief It registers the status field notification.
    ///
    /// @return True if successfully registered, else false.
    bool UpdateStatus();
    /// @brief Check the expected status.
    ///
    /// @return True if the current status is equal to askedStatus, else false.
    bool IsCorrectStatus(PackageManagementStatusType askedStatus) const;
    /// @brief Checks if there are pending changes to the set of SoftwareClusters.
    ///
    /// @return True if the there are changes, else false.
    bool AreChangesPending() const;
    /// @brief Gets the transfer id of the package being processed.
    ///
    /// @return TransferIdType.
    ara::ucm::TransferIdType GetProcessingTransferId() const;

    /// @brief mutex to protect currentStatus shared data
    std::mutex& currentStatusMutex_;
    std::condition_variable cond_;

private:
    /// @brief the instance of the PackageManagement service that is used by this
    /// app
    std::shared_ptr<PackageManagementService> serviceRequested_;

    ///@brief The size of bytes for transmitting data blocks to UCM
    static constexpr uint64_t kBlockSize_ = 128;

    ///@brief Used to store current value of UCM server state and to make it available to Subordinates class
    PackageManagementStatusType& currentStatus_;

    /// @brief For logging errors related with ucm service.
    ara::core::String const logPrefix_;
    log::Logger& log_ = ara::log::CreateLogger("PMAP", "PackageManagementApp", ara::log::LogLevel::kVerbose);
};

/// @brief Loads a binary file into memory
///
/// @param[in] filePath The full file path to the file that should be loaded
/// @param[out] binaryPackage The output buffer vector that will contain the
/// result
///
/// @return True if the file was found and loaded, else false
bool LoadBinaryFile(const ara::core::String& filePath, ara::core::Vector<uint8_t>& binaryPackage);
/// @brief Convert current status to string.
/// @return Status string
ara::core::String CurrentStatusToString(PackageManagementStatusType status);

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_SAMPLE_PACKAGE_MANAGEMENT_APP_H_
