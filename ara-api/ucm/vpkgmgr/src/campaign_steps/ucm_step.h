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

#ifndef ARA_UCM_VPKGMGR_UCM_STEP_H_
#define ARA_UCM_VPKGMGR_UCM_STEP_H_

#include <atomic>
#include "ara/core/future.h"
#include "ara/core/promise.h"
#include "ara/core/vector.h"
#include "ara/log/logger.h"

#include "ara/vucm/impl_type_campaignresulttype.h"
#include "ara/vucm/impl_type_campaignstatetype.h"
#include "calls.h"
#include "campaign_steps/constants.h"
#include "find_service.h"
#include "master_subs_sync_elements.h"
#include "swpkg_step.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{
using ara::ucm::TransferIdType;

class UcmStep
{
public:
    /// Initialize this client to connect to a specific UCM
    UcmStep(const boost::property_tree::ptree& ucmStepTree,
        const ara::core::Map<ara::core::String, TransferIdType>& swpNameToTidForTransfer,
        ara::core::Map<ara::core::String, TransferIdType>& swpNameToTidForProcess,
        const ara::core::Map<ara::core::String, ara::core::String>& ucmRefToUcmId,
        std::atomic_uint32_t& swpToTransferToSubordinateCounter,
        std::atomic_uint32_t& swpToProcessCounter,
        MasterSubsSyncElements& masterSubsSyncElements,
        const CampaignStateType& campaignStateFieldReplica,
        ara::core::String const& outerContext,
        CampaignResultType& campaignSnapshot,
        bool& transferringError,
        bool& processingError,
        bool& activatingError)
        : swpNameToTidForTransfer_(swpNameToTidForTransfer)
        , swpNameToTidForProcess_(swpNameToTidForProcess)
        , ucmRefToUcmId_(ucmRefToUcmId)
        , swpToTransferToSubordinateCounter_(swpToTransferToSubordinateCounter)
        , swpToProcessCounter_(swpToProcessCounter)
        , masterSubsSyncElements_(masterSubsSyncElements)
        , campaignStateFieldReplica_(campaignStateFieldReplica)
        , outerContext_{outerContext}
        , campaignSnapshot_{campaignSnapshot}
        , transferringError_{transferringError}
        , processingError_{processingError}
        , activatingError_{activatingError}
    {
        const auto& shortName = ucmStepTree.get_child(arxml::kShortNameTag).data();
        log_.LogInfo() << wrapped(outerContext_) << "creating UCM step" << shortName;
        softwarePackageSteps_ = ucmStepTree.get_child(arxml::kSoftwarePackageStepsTag);

        const auto& ucmRef = ucmStepTree.get_child(arxml::kUcmRefTag).data();
        const bool isUcmIdFound
            = std::any_of(ucmRefToUcmId.begin(), ucmRefToUcmId.end(), [this, ucmRef](const auto& pair) {
                  if (ucmRef.find(pair.second.c_str()) != std::string::npos) {
                      ucmIdentifier_ = pair.second;
                      return true;
                  }
                  return false;
              });

        std::ostringstream stream;
        stream << outerContext_ << ", " << shortName;

        if (isUcmIdFound) {
            stream << ", sub: " << ucmIdentifier_;
        }
        prefix_ = wrapped(stream.str());
    }

    /// Will be launched as a concurrent task by std::async
    /// One task by Ucm Subordinate will be launched in parallel
    /// @uptrace{SWS_VUCM_01215} -> half implemented, Rollback is properly called, but Revert is not, so far
    /// @uptrace{SWS_VUCM_01216, d2732a29f8baba8412edd6c6b3e30b413291baca}
    /// @uptrace{SWS_VUCM_01266, 6aa730b453e726da1be664527360e8c3fe9828ef}
    bool UcmTask();

    ///@brief Used to make current value of UCM sub state available to Subordinates class
    PackageManagementStatusType currentStatusBuffer_;

    /// will trigger the transition from kSoftwarePackage_Transferring state to kProcessing as per [SWS_UCM_01227]
    bool kProcessingSwitch_ = false;

private:
    /// Actions to performed by UCM Master after a Transfer Step has been executed
    void PostTransferStep();
    /// Actions to performed by UCM Master after a Process Step has been executed
    void PostProcessStep(PackageManagementApp<ara::ucm::proxy::PackageManagementProxy>& app);
    /// Actions to performed by UCM Master after an Activate Step has been executed
    bool PostActivateStep(PackageManagementApp<ara::ucm::proxy::PackageManagementProxy>& app);
    /// Execute all Action Steps contained in every Software Package steps of the campaign
    bool ExecuteActionSteps(PackageManagementApp<ara::ucm::proxy::PackageManagementProxy>& app);
    /// Establish the connexion between the UCM Master and a UCM Subordinate
    bool UcmSubConnection(PackageManagementApp<ara::ucm::proxy::PackageManagementProxy>& app);

    ara::core::Optional<ara::vucm::vpkgmgr::ServiceProxyPtr> FindService();
    std::unique_ptr<PackageManagementApp<ara::ucm::proxy::PackageManagementProxy>> CreateApp();

    /// Variable to help the logging
    ara::core::String prefix_;

    /// ptree representing this Software Package Step
    boost::property_tree::ptree softwarePackageSteps_;

    /// Maps used by the action steps to know on which TransferId to operate
    const ara::core::Map<ara::core::String, TransferIdType>& swpNameToTidForTransfer_;
    ara::core::Map<ara::core::String, TransferIdType>& swpNameToTidForProcess_;

    /// Map used to obtain a UCM-ID by FQN model name
    const ara::core::Map<ara::core::String, ara::core::String>& ucmRefToUcmId_;

    ///@brief Stores the number of swps left to be transferred to UCM Subordinates
    std::atomic_uint32_t& swpToTransferToSubordinateCounter_;

    ///@brief Stores the number of swps left to be processed by UCM Subordinates
    std::atomic_uint32_t& swpToProcessCounter_;

    /// @brief a struct of all cond_var and related mutexes to sync between Campaign Threads, VPM Thread and
    /// Subordinates
    MasterSubsSyncElements& masterSubsSyncElements_;

    /// @brief the current Campaign State status
    const CampaignStateType& campaignStateFieldReplica_;

    /// @brief Logger for logging errors
    ara::core::String const outerContext_;
    log::Logger& log_ = ara::log::CreateLogger("USTP", "UCM Step", ara::log::LogLevel::kVerbose);

    /// @brief the list of SwpSteps for this particular UCM subordinate
    ara::core::Vector<SwpStep> swpStepVector_;

    /// Used to map process steps to a transfer id
    ara::core::Map<ara::core::String, TransferIdType> swclNameToTransferId_;

    /// Store the identifier e.g. for log output
    /// The instance to connect to
    ara::core::String ucmIdentifier_;

    /// @brief the errors detected in the current campaign
    CampaignResultType& campaignSnapshot_;

    /// @brief flag informing whether an error happened during a Transfer Step
    bool& transferringError_;
    /// @brief flag informing whether an error happened during a Processing Step
    bool& processingError_;
    /// @brief flag informing whether an error happened during a Activating Step
    bool& activatingError_;
    /// @brief function to check the value of CampaignStateField in a thread-safe fashion
    bool CampaignStateFieldReplicaEqual(const CampaignStateType state);
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_UCM_STEP_H_
