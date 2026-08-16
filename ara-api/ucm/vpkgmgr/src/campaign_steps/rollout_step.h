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

#ifndef ARA_UCM_VPKGMGR_ROLLOUT_STEP_H_
#define ARA_UCM_VPKGMGR_ROLLOUT_STEP_H_

#include <boost/property_tree/ptree.hpp>

#include "ara/core/error_code.h"
#include "ara/core/map.h"
#include "ara/core/result.h"
#include "ara/core/string.h"

#include "ara/vucm/impl_type_campaignresulttype.h"
#include "ara/vucm/impl_type_campaignstatetype.h"
#include "ara/ucm/impl_type_transferidtype.h"
#include "campaign_steps/constants.h"
#include "ucm_step.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{
using ara::core::Result;
using ara::core::ErrorCode;
using ara::vucm::CampaignStateType;

class RolloutStep
{

public:
    /// Initialize a rollout step
    RolloutStep(const boost::property_tree::ptree rolloutStepTree,
        const ara::core::Map<ara::core::String, ara::ucm::TransferIdType>& swpNameToTidForTransfer,
        const ara::core::Map<ara::core::String, ara::core::String>& ucmRefToUcmId,
        std::atomic_uint32_t& swpToTransferToSubordinateCounter,
        std::atomic_uint32_t& swpToProcessCounter)
        : rolloutStepTree_(rolloutStepTree)
        , ucmRefToUcmId_(ucmRefToUcmId)
        , swpNameToTidForTransfer_(swpNameToTidForTransfer)
        , swpToTransferToSubordinateCounter_(swpToTransferToSubordinateCounter)
        , swpToProcessCounter_(swpToProcessCounter)
    {
        // get the name of the rollout step
        rolloutStepIdentifier_ = rolloutStepTree_.get_child(arxml::kShortNameTag).data();

        const auto safetyConditions = rolloutStepTree_.get_child(arxml::kSafetyConditionsTag);
        std::transform(safetyConditions.begin(),
            safetyConditions.end(),
            std::back_inserter(safetyConditions_),
            [&](const std::pair<const std::string, boost::property_tree::ptree>& safetyCondition)
                -> VehicleConditionType {
                return {safetyCondition.second.data(), SafetyStateType::NotSafe};
            });
    }

    bool AreSafetyConditionsRequired() const;

    bool IsProcessingStarted() const;

    /// Do the rollout (in threads)
    ///
    /// TODO: This might be related to AR-111662 and AR-116516
    /// @uptrace{SWS_VUCM_01248, 9270d4f5c3c8a75c5733c1fa690f953c13c0a955}
    Result<void, ErrorCode> Execute(MasterSubsSyncElements& masterSubsSyncElements,
        const CampaignStateType& campaignStateFieldReplica,
        CampaignResultType& campaignSnapshot,
        bool& transferringError,
        bool& processingError,
        bool& activatingError);

    /// ptree representing this RolloutStep
    boost::property_tree::ptree rolloutStepTree_;

    /// Store the identifier e.g. for log output
    ara::core::String rolloutStepIdentifier_;

    VehicleConditionCollectionType safetyConditions_;

private:
    /// map allows to obtain a UCM-ID by FQN model name
    const ara::core::Map<ara::core::String, ara::core::String>& ucmRefToUcmId_;
    /// below maps allow to keep track of the software packages (via their name), from their transfers to their
    /// activations
    const ara::core::Map<ara::core::String, ara::ucm::TransferIdType>& swpNameToTidForTransfer_;
    /// @brief Stores the number of swps left to be transferred to UCM Subordinates
    std::atomic_uint32_t& swpToTransferToSubordinateCounter_;
    ara::core::Map<ara::core::String, ara::ucm::TransferIdType> swpNameToTidForProcess_;
    ///@brief Stores the number of swps left to be processed by UCM Subordinates
    std::atomic_uint32_t& swpToProcessCounter_;
    log::Logger& log_ = ara::log::CreateLogger("ROLL", "Rollout step", ara::log::LogLevel::kVerbose);

    std::function<bool()> isProcessingStarted_;
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_ROLLOUT_STEP_H_
