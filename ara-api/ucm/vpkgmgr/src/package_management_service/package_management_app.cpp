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

#include <fstream>

#include "ara/core/future.h"
#include "ara/core/promise.h"
#include "ara/ucm/packagemanagement_proxy.h"
#include "calls.h"
#include "package_management_app.h"

using ara::com::ServiceHandleContainer;
using ara::core::Future;
using ara::core::String;
using ara::ucm::PackageManagement;
using ara::ucm::TransferIdType;
using ara::ucm::PackageManagementStatusType;

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

template <class PackageManagementService>
PackageManagementApp<PackageManagementService>::PackageManagementApp(std::mutex& currentStatusMutex,
    PackageManagementStatusType& currentStatusBuffer,
    ara::core::String const& logPrefix)
    : currentStatusMutex_{currentStatusMutex}
    , currentStatus_{currentStatusBuffer}
    , logPrefix_{logPrefix}
{ }

template <class PackageManagementService>
PackageManagementApp<PackageManagementService>::~PackageManagementApp()
{
    if (serviceRequested_->CurrentStatus.IsSubscribed()) {
        serviceRequested_->CurrentStatus.UnsetReceiveHandler();
        serviceRequested_->CurrentStatus.Unsubscribe();
        serviceRequested_->CurrentStatus.UnsetSubscriptionStateChangeHandler();
    }
}

template <class PackageManagementService>
void PackageManagementApp<PackageManagementService>::SetSubscriptionStateChangeHandler(
    std::function<void(ara::com::SubscriptionState substate)> handler)
{
    serviceRequested_->CurrentStatus.SetSubscriptionStateChangeHandler(handler);
}

template <class PackageManagementService>
const PackageManagementStatusType& PackageManagementApp<PackageManagementService>::GetCurrentStatus() const
{
    return currentStatus_;
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::Init(std::shared_ptr<PackageManagementService> service)
{
    serviceRequested_ = service;

    if (serviceRequested_) {
        log_.LogInfo() << wrapped(logPrefix_) << "Init success. Service initialized";
        return true;
    } else {
        log_.LogFatal() << wrapped(logPrefix_) << "Init failed. Service not initialized";
        return false;
    }
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::IsCorrectStatus(PackageManagementStatusType askedStatus) const
{
    log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_)) << __func__ << "requested"
                   << CurrentStatusToString(askedStatus) << "while currentStatus is"
                   << CurrentStatusToString(currentStatus_);
    if (currentStatus_ != askedStatus) {
        return false;
    }
    return true;
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::UpdateStatus()
{
    if (serviceRequested_->CurrentStatus.IsSubscribed()) {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "already subscribed for CurrentStatus";
        return false;
    }

    // Register event receive callback
    serviceRequested_->CurrentStatus.SetReceiveHandler([this]() {
        std::unique_lock<std::mutex> lck(currentStatusMutex_);
        serviceRequested_->CurrentStatus.GetNewSamples(
            [this, &lck](auto state) {
                log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                               << "state transition notification :" << CurrentStatusToString(*state);
                this->currentStatus_ = *state;
                lck.unlock();
            },
            1);
        cond_.notify_all();
    });
    // }
    // Initial update of service before subscription, as handler already uses value
    // This is necessary in case application is being re-attached to the service
    // after a crash.
    auto state = serviceRequested_->CurrentStatus.Get();
    this->currentStatus_ = state.get();

    // Subscribe to field
    const auto res = serviceRequested_->CurrentStatus.Subscribe(1);
    if (!res) {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "failed to subscribe for CurrentStatus";
        return false;
    }

    // serviceRequested_ got initialized via callback.
    log_.LogDebug() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                    << "subscribed for CurrentStatus";
    return true;
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::TransferSoftwarePackage(const ara::core::String& packagePath,
    ara::ucm::TransferIdType& lastTransferId)
{
    ara::core::Vector<uint8_t> buffer;
    const bool found = LoadBinaryFile(packagePath, buffer);
    if (!found) {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "transfer failed, because the software package not found at" << packagePath;
        return false;
    }

    DataTransfer<PackageManagementService> dataTransfer{serviceRequested_, logPrefix_, log_};
    if (!dataTransfer.InitSession(buffer.size())) {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "failed to initialize the transfer session with size" << std::to_string(buffer.size());
        return false;
    }

    lastTransferId = dataTransfer.currentSession_;

    if (!dataTransfer.Transfer(buffer)) {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "failed to transfer the TransferId" << dataTransfer.currentSession_;
        return false;
    }

    if (!dataTransfer.ExitSession()) {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "failed to exit the transfer session of TransferId" << dataTransfer.currentSession_;
        return false;
    }
    log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                   << "succeeded to transfer the TransferId" << dataTransfer.currentSession_;
    return true;
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::DeleteSoftwarePackages() const
{
    DataTransfer<PackageManagementService> dataTransfer(serviceRequested_, logPrefix_, log_);
    PackageManagement::GetSwPackagesOutput getSwPackageResult = dataTransfer.GetSwPackages();

    for (auto const& entry : getSwPackageResult.packages) {
        const ara::ucm::TransferIdType id = entry.transferId;
        const bool deleteTransferResult = dataTransfer.DeleteSwPackage(id);

        if (!deleteTransferResult) {
            log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                            << "failed to delete transferId" << id << "with error:" << deleteTransferResult;
        }
    }

    getSwPackageResult = dataTransfer.GetSwPackages();
    if (getSwPackageResult.packages.size() != 0) {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "remaining packages:" << static_cast<int>(getSwPackageResult.packages.size());
        return false;
    }
    return true;
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::Activate() const
{
    log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_)) << "executing Activate()";

    const auto result = serviceRequested_->Activate().GetResult();

    if (result.HasValue()) {
        log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                       << "successfully executed Activate()";
        return true;
    } else {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "failed to execute Activate():" << result.Error().Message();
        return false;
    }
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::ProcessSwPackage(TransferIdType transferId) const
{
    log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                   << "executing ProcessSwPackage() of TransferId" << transferId;

    const auto result = serviceRequested_->ProcessSwPackage(transferId).GetResult();

    if (result.HasValue()) {
        log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                       << "successfully executed ProcessSwPackage() of TransferId" << transferId;
        return true;
    } else {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "failed to execute ProcessSwPackage() of TransferId" << transferId
                        << "with error:" << result.Error().Message();
        return false;
    }
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::Finish() const
{
    log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_)) << "executing Finish()";

    const auto result = serviceRequested_->Finish().GetResult();

    if (result.HasValue()) {
        log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                       << "successfully executed Finish()";
        return true;
    } else {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "failed to execute Finish():" << result.Error().Message();
        return false;
    }
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::Rollback() const
{
    log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_)) << "executing Rollback()";

    const auto result = serviceRequested_->Rollback().GetResult();

    if (result.HasValue()) {
        log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                       << "successfully executed Rollback()";
        return true;
    } else {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "failed to execute Rollback():" << result.Error().Message();
        return false;
    }
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::Cancel(ara::ucm::TransferIdType processingTransferId) const
{
    log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                   << "executing Cancel() of TransferId" << processingTransferId;

    const auto result = serviceRequested_->Cancel(processingTransferId).GetResult();

    if (result.HasValue()) {
        log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                       << "successfully executed Cancel() of TransferId" << processingTransferId;
        return true;
    } else {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "failed to execute Cancel() of TransferId" << processingTransferId
                        << " failed:" << result.Error().Message();
        return false;
    }
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::RevertProcessedSwPackages() const
{
    log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                   << "executing RevertProcessedSwPackages()";

    const auto result = serviceRequested_->RevertProcessedSwPackages().GetResult();

    if (result.HasValue()) {
        log_.LogInfo() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                       << "successfully executed RevertProcessedSwPackages()";
        return true;
    } else {
        log_.LogError() << wrapped(logPrefix_ + ", " + CurrentStatusToString(currentStatus_))
                        << "failed to execute RevertProcessedSwPackages():" << result.Error().Message();
        return false;
    }
}

template <class PackageManagementService>
bool PackageManagementApp<PackageManagementService>::AreChangesPending() const
{
    Future<PackageManagement::GetSwClusterChangeInfoOutput> futureChangeInfoOutput
        = serviceRequested_->GetSwClusterChangeInfo();
    PackageManagement::GetSwClusterChangeInfoOutput changeInfoOutput = futureChangeInfoOutput.get();
    return !(changeInfoOutput.swInfo.empty());
}

template <class PackageManagementService>
ara::ucm::TransferIdType PackageManagementApp<PackageManagementService>::GetProcessingTransferId() const
{
    Future<PackageManagement::GetSwPackagesOutput> futureGetPackagesOutput = serviceRequested_->GetSwPackages();
    PackageManagement::GetSwPackagesOutput GetPackagesOutput = futureGetPackagesOutput.get();

    // In case no packages are being processed, then return an error.
    /// TODO: Error to be implemented with the implementation of error domains
    const ara::ucm::TransferIdType activeTransferId = [&GetPackagesOutput]() {
        for (ara::ucm::SwPackageInfoType package : GetPackagesOutput.packages) {
            if (package.state == ara::ucm::SwPackageStateType::kProcessing) {
                return (package.transferId);
            }
        }
        // below cstdint macro is used because, bizarrely, 0ull leads to an error on Jenkins nativecompilation
        return UINT64_C(0);
    }();

    return activeTransferId;
}

bool LoadBinaryFile(const ara::core::String& filePath, ara::core::Vector<uint8_t>& binaryPackage)
{
    bool fileFound = false;
    std::ifstream ifs;
    ifs.open(filePath.c_str(), std::ios::binary | std::ios::in);
    if (ifs.is_open()) {
        char c;
        while (ifs.get(c)) {
            binaryPackage.emplace_back(c);
        }

        fileFound = true;
    }
    ifs.close();

    return fileFound;
}

ara::core::String CurrentStatusToString(PackageManagementStatusType status)
{
    switch (status) {
    case PackageManagementStatusType::kProcessing:
        return "Processing";

    case PackageManagementStatusType::kIdle:
        return "Idle";

    case PackageManagementStatusType::kReady:
        return "Ready";

    case PackageManagementStatusType::kActivating:
        return "Activating";

    case PackageManagementStatusType::kVerifying:
        return "Verifying";

    case PackageManagementStatusType::kActivated:
        return "Activated";

    case PackageManagementStatusType::kRollingBack:
        return "Rolling Back";

    case PackageManagementStatusType::kRollingBackFailed:
        return "Rolling Back Failed";

    case PackageManagementStatusType::kRolledBack:
        return "Rolled Back";

    case PackageManagementStatusType::kCleaningUp:
        return "Cleaning Up";

    default:
        return "Unknown PackageManagementStatusType (value is " + std::to_string(static_cast<int>(status)) + ")";
    }
}

template class PackageManagementApp<ara::ucm::proxy::PackageManagementProxy>;
}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
