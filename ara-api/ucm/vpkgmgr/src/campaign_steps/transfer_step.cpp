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

#include <chrono>
#include <condition_variable>
#include <memory>

#include "ara/com/internal/runtime.h"
#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/exec/execution_client.h"
#include "ara/log/logger.h"

#include "ara/ucm/packagemanagement_proxy.h"
#include "error_domain_vucm.h"
#include "package_management_app.h"
#include "transfer_step.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{
using ara::ucm::proxy::PackageManagementProxy;
using ara::ucm::TransferIdType;

Result<void, ErrorCode> TransferStep::Execute(ara::core::StringView ucmID,
    const ara::core::Map<ara::core::String, TransferIdType>& swpNameToTidForTransfer,
    ara::core::Map<ara::core::String, TransferIdType>& swpNameToTidForProcess,
    PackageManagementApp<PackageManagementProxy>& app,
    ara::core::String const& logPrefix,
    log::Logger& log,
    CampaignResultType& campaignSnapshot,
    bool& transferringError)
{
    std::size_t last_path_separator_position(softwarePackageRef_.find_last_of("/"));
    if (last_path_separator_position != ara::core::String::npos) {
        softwarePackageRef_ = softwarePackageRef_.substr(last_path_separator_position + 1, ara::core::String::npos);
    }

    log.LogDebug() << logPrefix << "Execute called on TransferStep" << softwarePackageRef_ << "of" << ucmID;

    const TransferIdType swpTransferID = [this, &swpNameToTidForTransfer]() {
        for (auto const& pair : swpNameToTidForTransfer) {
            if (pair.first == softwarePackageRef_) {
                return (pair.second);
            }
        }
        // below cstdint macro is used because, bizarrely, 0ull leads to an error on Jenkins nativecompilation
        return UINT64_C(0);
    }();

    const ara::core::String packagePath = "/sysroot/var/lib/apd_ucm/swps/vpm/" + std::to_string(swpTransferID) + ".zip";
    // forward TransferSoftwarePackage call to UCM subordinate

    log.LogDebug() << logPrefix << "TransferSoftwarePackage is called on" << packagePath;
    if (app.TransferSoftwarePackage(packagePath, transferId_)) {
        log.LogInfo() << logPrefix << "TransferSoftwarePackage succeeded on" << packagePath;
        // update swpNameToTidForProcess so that process actions can use it later on
        swpNameToTidForProcess.emplace(std::pair<ara::core::String, TransferIdType>(softwarePackageRef_, transferId_));
        return {};
    }

    log.LogError() << logPrefix << "TransferSoftwarePackage failed on" << packagePath;
    // this flag is connected to impl_ (via a chain of reference) and will serve to inform the main thread of such error
    transferringError = true;
    /// Save the error into VPM History
    UCMStepErrorType UCMStepCurrentError;
    UCMStepCurrentError.ucmId = ucmID;
    UCMStepCurrentError.softwarePackageStep = ara::vucm::SoftwarePackageStepType::kTransfer;
    UCMStepCurrentError.returnedError = static_cast<uint8_t>(VUcmErrc::kTransferFailed);
    campaignSnapshot.UCMStepError.emplace_back(UCMStepCurrentError);
    return Result<void>::FromError(VUcmErrc::kTransferFailed);
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
