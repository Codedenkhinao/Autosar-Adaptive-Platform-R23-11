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

#include <sstream>
#include <thread>

#include "ara/log/logger.h"

#include "calls.h"
#include "campaign_steps/constants.h"
#include "error_domain_vucm.h"
#include "rollout_step.h"
#include "ucm_step.h"
#include "vehicle_package.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

Result<void, ErrorCode> RolloutStep::Execute(MasterSubsSyncElements& masterSubsSyncElements,
    const CampaignStateType& campaignStateFieldReplica,
    CampaignResultType& campaignSnapshot,
    bool& transferringError,
    bool& processingError,
    bool& activatingError)
{
    using ara::ucm::UcmErrc;

    std::ostringstream stream;
    stream << rolloutStepIdentifier_  //
           << ", SWPs to transfer: " << swpToTransferToSubordinateCounter_  //
           << ", SWPs to process: " << swpToProcessCounter_;
    const ara::core::String prefix = wrapped(stream.str());

    // create the vector of UCM Step Instances
    const auto& ucmProcessings = rolloutStepTree_.get_child(arxml::kUcmProcessingsTag);

    ara::core::Vector<UcmStep> ucmStepVector;
    std::transform(ucmProcessings.begin(),
        ucmProcessings.end(),
        std::back_inserter(ucmStepVector),
        [&](const auto& ucmProcessing) {
            UcmStep ucmStepInstance{ucmProcessing.second,
                swpNameToTidForTransfer_,
                swpNameToTidForProcess_,
                ucmRefToUcmId_,
                swpToTransferToSubordinateCounter_,
                swpToProcessCounter_,
                masterSubsSyncElements,
                campaignStateFieldReplica,
                rolloutStepIdentifier_,  // for better identification
                campaignSnapshot,
                transferringError,
                processingError,
                activatingError};
            return ucmStepInstance;
        });

    isProcessingStarted_ = [&ucmStepVector]() {
        return std::any_of(
            ucmStepVector.begin(), ucmStepVector.end(), [](const auto ucmStep) { return ucmStep.kProcessingSwitch_; });
    };

    // std::future is used here because it is returned by std::async
    ara::core::Vector<std::future<bool>> futureVector;
    for (auto& ucmStep : ucmStepVector) {
        // this will launch 1 asynchronous "task" per UCM
        futureVector.emplace_back(std::async(std::launch::async, &UcmStep::UcmTask, &ucmStep));
    }

    // wait for all promises to be fulfilled
    for (auto& future : futureVector) {
        if (!future.get()) {
            log_.LogError() << prefix << "UCM step failed, campaign stopped";
            /// TODO: return a more appropriate error like "kActionStepFailed"
            return Result<void>::FromError(VUcmErrc::kOperationNotPermitted);
        }
    }

    log_.LogInfo() << prefix << "all UCM steps executed successfully";
    log_.LogDebug() << prefix << "number of SWP Steps in the pipe at the end:" << SwpStep::swpStepCount_;

    if (SwpStep::swpStepCount_ == 0) {
        log_.LogInfo() << prefix << "successful";
        return {};
    } else {
        log_.LogError() << prefix << "some SWP steps have not been executed";
        /// TODO: return a more appropriate error like "kActionStepNotExecuted"
        return Result<void>::FromError(VUcmErrc::kOperationNotPermitted);
    }
}

bool RolloutStep::AreSafetyConditionsRequired() const
{
    return !safetyConditions_.empty() && safetyConditions_[0].condition != arxml::kNoSafetyConditionsTag;
}

bool RolloutStep::IsProcessingStarted() const
{
    if (!isProcessingStarted_) {
        log_.LogInfo() << "Rollout step" << rolloutStepIdentifier_ << "processing check is not available yet!";
        return false;
    }

    return isProcessingStarted_();
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
