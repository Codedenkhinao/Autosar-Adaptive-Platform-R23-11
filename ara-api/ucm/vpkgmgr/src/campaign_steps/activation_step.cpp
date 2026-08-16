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

#include "activation_step.h"
#include "ara/core/string.h"
#include "ara/log/logger.h"
#include "error_domain_vucm.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{
using ara::ucm::proxy::PackageManagementProxy;

Result<void, ErrorCode> ActivationStep::Execute(ara::core::StringView ucmID,
    PackageManagementApp<PackageManagementProxy>& app,
    std::condition_variable& fsmActivatingCond,
    std::mutex& fsmActivatingMutex,
    std::mutex& campaignStateFieldReplicaMutex,
    const CampaignStateType& campaignStateFieldReplica,
    ara::core::String const& logPrefix,
    log::Logger& log,
    CampaignResultType& campaignSnapshot,
    bool& activatingError)
{

    log.LogDebug() << logPrefix << "Execute called on ActivationStep"
                   << "of" << ucmID;
    /// before calling Activate(), we need to wait for UCM Master to be in Activating State
    {
        std::unique_lock<std::mutex> lck(fsmActivatingMutex);
        fsmActivatingCond.wait(lck, [&] {
            std::unique_lock<std::mutex> unilock(campaignStateFieldReplicaMutex);
            return (campaignStateFieldReplica == CampaignStateType::kActivating);
        });
    }

    if (app.Activate()) {
        return {};
    }

    log.LogError() << logPrefix << "Activating failed";
    // this flag is connected to impl_ (via a chain of reference) and will serve to inform the main thread of such error
    activatingError = true;
    // make UCM land in the right state (Idle)
    const bool resultRevert = app.RevertProcessedSwPackages();
    if (resultRevert) {
        /// Save the error into VPM History
        UCMStepErrorType UCMStepCurrentError;
        UCMStepCurrentError.ucmId = ucmID;
        UCMStepCurrentError.softwarePackageStep = ara::vucm::SoftwarePackageStepType::kActivate;
        UCMStepCurrentError.returnedError = static_cast<uint8_t>(VUcmErrc::kProcessedSoftwarePackageInconsistent);
        campaignSnapshot.UCMStepError.emplace_back(UCMStepCurrentError);
        return Result<void>::FromError(VUcmErrc::kProcessedSoftwarePackageInconsistent);
    }

    log.LogError() << logPrefix << "UCM Subordinate is in a wrong state";
    // if this point is reached it means that UCM sub does not go to Idle, this will make the VPM stall in Cancelling
    return Result<void>::FromError(VUcmErrc::kProcessedSoftwarePackageInconsistent);
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
