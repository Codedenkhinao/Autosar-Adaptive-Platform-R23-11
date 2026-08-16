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
#include "ara/core/string.h"
#include "ara/exec/execution_client.h"
#include "ara/log/logger.h"

#include "ara/ucm/packagemanagement_proxy.h"
#include "error_domain_vucm.h"
#include "package_management_app.h"
#include "process_step.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{
using ara::ucm::proxy::PackageManagementProxy;

Result<void, ErrorCode> ProcessStep::Execute(ara::core::StringView ucmID,
    const Map<ara::core::String, TransferIdType>& swpNameToTidForProcess,
    PackageManagementApp<PackageManagementProxy>& app,
    ara::core::String const& logPrefix,
    log::Logger& log,
    CampaignResultType& campaignSnapshot,
    bool& processingError)
{
    using ara::ucm::UcmErrc;

    std::size_t last_path_separator_position(softwarePackageRef_.find_last_of("/"));
    if (last_path_separator_position != ara::core::String::npos) {
        softwarePackageRef_ = softwarePackageRef_.substr(last_path_separator_position + 1, ara::core::String::npos);
    }

    bool transferIdExists = false;
    // use swpNameToTidForProcess to know which package to process
    for (const auto& mapElement : swpNameToTidForProcess) {
        if (mapElement.first == softwarePackageRef_) {
            // trigger UCM subordinate to process the transferID corresponding to the softwarePackageRef_ of this step
            const bool resultProcess = app.ProcessSwPackage(mapElement.second);
            if (resultProcess) {
                log.LogInfo() << logPrefix << "Processing of the software package" << mapElement.first
                              << "was successful";
                return {};
            } else {
                transferIdExists = true;
            }
        }
    }
    // this flag is connected to impl_ (via a chain of reference) and will serve to inform the main thread of such error
    processingError = true;

    // make UCM land in the right state (Idle)
    if (app.IsCorrectStatus(ara::ucm::PackageManagementStatusType::kReady)) {
        if (app.RevertProcessedSwPackages()) {
            log.LogInfo() << logPrefix << "UCM Subordinate landed properly in Idle state";
        } else {
            log.LogError() << logPrefix << "UCM Subordinate is in a wrong state";
            // if this point is reached it means that UCM sub does not go to Idle, this will make the VPM stall in
            // Cancelling
        }
    }
    /// Save the error into VPM History
    UCMStepErrorType UCMStepCurrentError;
    UCMStepCurrentError.ucmId = ucmID;
    UCMStepCurrentError.softwarePackageStep = ara::vucm::SoftwarePackageStepType::kProcess;
    UCMStepCurrentError.returnedError = static_cast<uint8_t>(VUcmErrc::kInvalidTransferId);
    campaignSnapshot.UCMStepError.emplace_back(UCMStepCurrentError);

    if (transferIdExists) {
        return Result<void>::FromError(VUcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    log.LogError() << logPrefix << "No TransferId corresponds to this process step";
    return Result<void>::FromError(VUcmErrc::kInvalidTransferId);
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
