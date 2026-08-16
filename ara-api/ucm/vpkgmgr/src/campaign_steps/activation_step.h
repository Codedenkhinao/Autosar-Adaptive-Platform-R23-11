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

#ifndef ARA_UCM_VPKGMGR_ACTIVATION_STEP_H_
#define ARA_UCM_VPKGMGR_ACTIVATION_STEP_H_

#include "ara/core/error_code.h"

#include "ara/core/map.h"
#include "ara/core/result.h"
#include "ara/core/result.h"
#include "ara/core/string.h"

#include "ara/vucm/impl_type_campaignresulttype.h"
#include "ara/vucm/impl_type_campaignstatetype.h"
#include "ara/ucm/impl_type_swnametype.h"
#include "ara/ucm/impl_type_transferidtype.h"
#include "package_management_service/package_management_app.h"

namespace ara
{
namespace log
{
class Logger;
}
namespace vucm
{
namespace vpkgmgr
{
using ara::core::Result;
using ara::core::ErrorCode;
using ara::core::Map;
using ara::ucm::TransferIdType;

class ActivationStep
{
public:
    /// @brief Execute the Activation step, i.e. trigger UCM Subordinate to activate the SwPackage identified by the
    /// current Transfer ID
    ///
    /// @param ucmID The ID of the UCM subordinate that shall compute the action
    /// @param app proxy of the UCM subordinate on which Activate() call will be executed
    /// @param fsmActivatingCond condition variable to delay Activate() call until VPM is in state kActivating
    /// @param fsmActivatingMutex mutex to use above condition variable
    /// @param campaignStateFieldReplica to check the current state of VPM
    /// TODO: This might be related to AR-111662 and AR-116516
    /// @uptrace{SWS_VUCM_01248, 9270d4f5c3c8a75c5733c1fa690f953c13c0a955}
    Result<void, ErrorCode> Execute(ara::core::StringView ucmID,
        PackageManagementApp<ara::ucm::proxy::PackageManagementProxy>& app,
        std::condition_variable& fsmActivatingCond,
        std::mutex& fsmActivatingMutex,
        std::mutex& campaignStateFieldReplicaMutex,
        const CampaignStateType& campaignStateFieldReplica,
        ara::core::String const& logPrefix,
        log::Logger& log,
        CampaignResultType& campaignSnapshot,
        bool& activatingError);
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_ACTIVATION_STEP_H_
