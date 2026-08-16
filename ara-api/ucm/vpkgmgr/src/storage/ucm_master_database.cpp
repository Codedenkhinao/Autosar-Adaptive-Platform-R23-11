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

// std
#include <fstream>
// rapidjson
#include "rapidjson/writer.h"
#include "rapidjson/prettywriter.h"
#include "rapidjson/filereadstream.h"
#include "rapidjson/error/en.h"
#include <rapidjson/istreamwrapper.h>
// ara generated
#include "ara/ucm/impl_type_historytype.h"
// ucm lib
#include "extraction/filesystem.h"  //for the returned error like libs::UcmFilesystemErrc::kNoSuchFileOrDirectory
// current
#include "ucm_master_database.h"

using ara::ucm::ResultType;

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

ara::core::Result<void> VpmDatabase::SaveLastSnapshot(const CampaignHistoryVectorType& campaignSnapshot) const
{
    /// representation of the history for one Campaign
    rapidjson::Document campaignHistory;
    rapidjson::Document::AllocatorType& allocator = campaignHistory.GetAllocator();
    campaignHistory.SetArray();

    for (auto campaignItem : campaignSnapshot) {
        rapidjson::Value append;
        append.SetObject();
        rapidjson::Value subactionhistory = PopulateSubActionHistory(campaignItem.historyVector, allocator);
        append.AddMember("campaignHistory", subactionhistory, allocator);
        rapidjson::Value campaignResult = PopulateCampaignResultHistory(campaignItem.campaignResult, allocator);
        append.AddMember("campaignResult", campaignResult, allocator);
        campaignHistory.PushBack(append, allocator);
    }

    rapidjson::StringBuffer buffer;
    rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
    campaignHistory.Accept(writer);

    if (!fs_.UpdateCampaignHistoryFile(vpmHistoryFile_, buffer.GetString())) {
        log_.LogError() << "UCM Master history database update failed!";
        return ara::core::Result<void>::FromError({ara::ucm::libs::UcmFilesystemErrc::kNoSuchFileOrDirectory});
    }
    return {};
}

rapidjson::Value VpmDatabase::PopulateSubActionHistory(const UCMHistoryVectorType& subsHistory,
    rapidjson::Document::AllocatorType& allocator) const
{
    using ara::ucm::ActionType;
    rapidjson::Value ucmSubHistoryList(rapidjson::Type::kArrayType);

    for (auto const& subHistory : subsHistory) {
        /// representation of the action history + ID of one UCM subordinate
        rapidjson::Value ucmSubSnapshot(rapidjson::Type::kObjectType);

        rapidjson::Value ucmId(subHistory.ucmId.c_str(), allocator);
        ucmSubSnapshot.AddMember("ucmID", ucmId, allocator);

        rapidjson::Value ucmActionList(rapidjson::Type::kArrayType);
        for (auto const& action : subHistory.historyVector) {
            rapidjson::Value ucmAction(rapidjson::Type::kObjectType);

            rapidjson::Value ucmActionTime;
            ucmActionTime.SetUint64(action.time);
            ucmAction.AddMember("Time", ucmActionTime, allocator);

            rapidjson::Value ucmActionName(action.name.c_str(), allocator);
            ucmAction.AddMember("Name", ucmActionName, allocator);

            rapidjson::Value packageVersion(action.version.c_str(), allocator);
            ucmAction.AddMember("Version", packageVersion, allocator);

            /// stringify the Action type to serialize it
            const ara::core::String actionTypeString = [this](ActionType actType) {
                if (actType == ActionType::kInstall)
                    return "kInstall";
                else if (actType == ActionType::kUpdate)
                    return "kUpdate";
                else if (actType == ActionType::kRemove)
                    return "kRemove";
                else {
                    log_.LogError() << __func__ << "undefined action type:"
                                    << static_cast<std::underlying_type_t<ActionType>>(actType);
                    return "kUndefined";
                }
            }(action.action);
            rapidjson::Value actionType(actionTypeString.c_str(), allocator);
            ucmAction.AddMember("Action", actionType, allocator);

            /// stringify the Resolution type to serialize it
            const ara::core::String resolutionTypeString = [this](ResultType res) {
                if (res == ResultType::kActivated)
                    return "kActivated";
                else if (res == ResultType::kActivatedAndRolledBack)
                    return "kActivatedAndRolledBack";
                else if (res == ResultType::kVerificationFailed)
                    return "kVerificationFailed";
                else {
                    log_.LogError() << __func__
                                    << "undefined ResultType:" << static_cast<std::underlying_type_t<ResultType>>(res);
                    return "";
                }
            }(action.resolution);

            rapidjson::Value actionResolution(resolutionTypeString.c_str(), allocator);
            ucmAction.AddMember("Resolution", actionResolution, allocator);

            ucmActionList.PushBack(ucmAction, allocator);
        }
        ucmSubSnapshot.AddMember("ucmActions", ucmActionList, allocator);
        ucmSubHistoryList.PushBack(ucmSubSnapshot, allocator);
    }
    return ucmSubHistoryList;
}

rapidjson::Value VpmDatabase::PopulateCampaignResultHistory(const CampaignResultType& campaignResult,
    rapidjson::Document::AllocatorType& allocator) const
{
    /// stringify the campaignResolution type to serialize it
    rapidjson::Value ucmMasterResolutions(rapidjson::Type::kArrayType);
    for (auto& ucmMasterResolution : campaignResult.campaignResolution) {
        const ara::core::String campaignResolutionString = [this](UCMMasterResolutionType ucmMasterRes) {
            switch (ucmMasterRes) {
            case UCMMasterResolutionType::kSuccess: {
                return "kSuccess";
            }
            case UCMMasterResolutionType::kUCMError: {
                return "kUCMError";
            }
            case UCMMasterResolutionType::kInvalidVehiclePackageManifest: {
                return "kInvalidVehiclePackageManifest";
            }
            case UCMMasterResolutionType::kSubordinateNotAvailableOnTheNetwork: {
                return "kSubordinateNotAvailableOnTheNetwork";
            }
            case UCMMasterResolutionType::kVehicleStateManagerCommunicationError: {
                return "kVehicleStateManagerCommunicationError";
            }
            case UCMMasterResolutionType::kVehicleDriverInterfaceCommunicationError: {
                return "kVehicleDriverInterfaceCommunicationError";
            }
            case UCMMasterResolutionType::kCampaignCancelled: {
                return "kCampaignCancelled";
            }
            case UCMMasterResolutionType::kUnsupportedSafetyCondition: {
                return "kUnsupportedSafetyCondition";
            }
            default: {
                log_.LogError() << __func__ << "undefined UCM Master resolution value:"
                                << static_cast<std::underlying_type_t<UCMMasterResolutionType>>(ucmMasterRes);
                return "kUndefined";
            }
            }
        }(ucmMasterResolution);
        rapidjson::Value campaignResolution(campaignResolutionString.c_str(), allocator);
        ucmMasterResolutions.PushBack(campaignResolution, allocator);
    }

    rapidjson::Value ucmStepErrors(rapidjson::Type::kArrayType);

    for (auto& ucmStepErr : campaignResult.UCMStepError) {
        rapidjson::Value ucmStepError(rapidjson::Type::kObjectType);

        rapidjson::Value ucmIdentifier(ucmStepErr.ucmId.c_str(), allocator);
        ucmStepError.AddMember("ucmId", ucmIdentifier, allocator);

        rapidjson::Value returnedError;
        returnedError.SetUint64(ucmStepErr.returnedError);
        ucmStepError.AddMember("returnedError", returnedError, allocator);

        /// stringify the softwarePackageStep type to serialize it
        const ara::core::String SwpStepTypeString = [this](SoftwarePackageStepType swpStepType) {
            switch (swpStepType) {
            case SoftwarePackageStepType::kTransfer: {
                return "kTransfer";
            }
            case SoftwarePackageStepType::kProcess: {
                return "kProcess";
            }
            case SoftwarePackageStepType::kActivate: {
                return "kActivate";
            }
            default: {
                log_.LogError() << __func__ << "undefined software package step type:"
                                << static_cast<std::underlying_type_t<SoftwarePackageStepType>>(swpStepType);
                return "kUndefined";
            }
            }
        }(ucmStepErr.softwarePackageStep);
        rapidjson::Value softwarePackageStep(SwpStepTypeString.c_str(), allocator);
        ucmStepError.AddMember("softwarePackageStep", softwarePackageStep, allocator);

        ucmStepErrors.PushBack(ucmStepError, allocator);
    }

    rapidjson::Value campaignStartTime;
    campaignStartTime.SetUint64(campaignResult.campaignStartTime);

    rapidjson::Value campaignResolutionTime;
    campaignResolutionTime.SetUint64(campaignResult.campaignResolutionTime);

    rapidjson::Value driverNotified(campaignResult.driverNotified);

    rapidjson::Value campaignRes(rapidjson::Type::kObjectType);
    campaignRes.AddMember("campaignResolution", ucmMasterResolutions, allocator);
    campaignRes.AddMember("ucmStepErrors", ucmStepErrors, allocator);
    campaignRes.AddMember("campaignStartTime", campaignStartTime, allocator);
    campaignRes.AddMember("campaignResolutionTime", campaignResolutionTime, allocator);
    campaignRes.AddMember("driverNotified", driverNotified, allocator);
    return campaignRes;
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
