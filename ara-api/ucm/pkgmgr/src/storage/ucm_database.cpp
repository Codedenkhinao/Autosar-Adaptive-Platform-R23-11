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
// pkgmgr
#include "parsing/version.h"
// current
#include "ucm_database.h"

#include <sstream>

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

namespace json
{
static constexpr const char* const kActionTag = "action";
static constexpr const char* const kFailureErrorTag = "failureError";
static constexpr const char* const kNameTag = "name";
static constexpr const char* const kResolutionTag = "resolution";
static constexpr const char* const kTimeTag = "time";
static constexpr const char* const kVersionTag = "version";
}  // namespace json

ara::core::Result<void> UcmDatabase::SaveLastSnapshot(const HistoryVectorType& actionsOfThisUpdateSequence,
    const std::uint64_t swclActTimeStamp) const noexcept
{
    log_.LogDebug() << __func__;
    if (actionsOfThisUpdateSequence.empty()) {
        log_.LogWarn() << "no new actions to save";
        return {};
    }

    /// representation of one update sequence, which is an array of objects
    rapidjson::Document jsonUpdateSequence;
    jsonUpdateSequence.SetArray();

    for (auto const& action : actionsOfThisUpdateSequence) {
        auto actionJson = SerializeAction(jsonUpdateSequence.GetAllocator(), action);
        rapidjson::Value timeValue;
        timeValue.SetUint64(swclActTimeStamp);
        rapidjson::Value timeTag{json::kTimeTag, jsonUpdateSequence.GetAllocator()};
        actionJson.AddMember(timeTag, timeValue, jsonUpdateSequence.GetAllocator());

        jsonUpdateSequence.PushBack(actionJson, jsonUpdateSequence.GetAllocator());
    }

    rapidjson::StringBuffer buffer;
    rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
    jsonUpdateSequence.Accept(writer);

    if (!fs_.UpdateCampaignHistoryFile(historyFile_, buffer.GetString())) {
        log_.LogError() << "UCM history database update failed!";
        ara::core::Result<void>::FromError({libs::UcmFilesystemErrc::kNoSuchFileOrDirectory});
    }
    return {};
}

ara::core::Result<HistoryVectorType> UcmDatabase::RetrieveUcmFullHistory() noexcept
{
    rapidjson::Document jsonDoc;
    ara::core::String historyFileBuf;
    if (!fs_.ReadFromFile(historyFile_.c_str(), historyFileBuf)) {
        log_.LogError() << "File does not exist!";
        return ara::core::Result<HistoryVectorType>::FromError({libs::UcmFilesystemErrc::kNoSuchFileOrDirectory});
    }

    if (historyFileBuf.empty()) {
        log_.LogError() << "History file is empty";
        return ara::core::Result<HistoryVectorType>::FromError({libs::UcmFilesystemErrc::kEmptyFile});
    }

    if (jsonDoc.Parse(historyFileBuf.c_str()).HasParseError() || !jsonDoc.IsArray()) {
        log_.LogError() << "Invalid file format";
        return ara::core::Result<HistoryVectorType>::FromError({libs::UcmFilesystemErrc::kInvalidFileFormat});
    };

    for (auto const& object : jsonDoc.GetArray()) {
        if (object.IsObject()) {
            fullHistory_.emplace_back(DeserializeJsonAction(object));
        }
    }
    return fullHistory_;
}

/// Not necessarily needed
void UcmDatabase::HelperPrintJsonDom(const rapidjson::Document Dom) const noexcept
{
    rapidjson::StringBuffer buffer;
    rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
    Dom.Accept(writer);
    log_.LogDebug() << buffer.GetString();
}

HistoryType UcmDatabase::DeserializeJsonAction(const rapidjson::Value& jsonAction) noexcept
{
    const auto time = jsonAction["time"].GetUint64();
    const auto name = jsonAction["name"].GetString();
    const auto version = jsonAction["version"].GetString();
    const auto actionStr = jsonAction["action"].GetString();
    const auto resolutionStr = jsonAction["resolution"].GetString();
    const auto failureError = jsonAction["failureError"].GetUint64();

    /// Deserialization of Action Type
    const auto action = [&actionStr]() {
        if (strcmp(actionStr, "kInstall") == 0)
            return ActionType::kInstall;
        else if (strcmp(actionStr, "kUpdate") == 0)
            return ActionType::kUpdate;
        else if (strcmp(actionStr, "kRemove") == 0)
            return ActionType::kRemove;
        else
            return ActionType::kInstall;
    }();

    /// Deserialization of Result Type
    const auto resolution = [&resolutionStr]() {
        if (strcmp(resolutionStr, "kActivated") == 0)
            return ResultType::kActivated;
        else if (strcmp(resolutionStr, "kVerificationFailed") == 0)
            return ResultType::kVerificationFailed;
        else
            return ResultType::kActivatedAndRolledBack;
    }();

    HistoryType actionSnapshot;
    actionSnapshot.time = time;
    actionSnapshot.name = name;
    actionSnapshot.version = version;
    actionSnapshot.action = action;
    actionSnapshot.resolution = resolution;
    actionSnapshot.failureError = failureError;
    return actionSnapshot;
}

rapidjson::Value UcmDatabase::SerializeAction(rapidjson::MemoryPoolAllocator<>& documentAllocator,
    const HistoryType& action) const noexcept
{
    /// representation of a UCM action with all its related information (val1 to val5 below)
    rapidjson::Value actionSnapshotDom(rapidjson::Type::kObjectType);

    rapidjson::Value nameValue{action.name.c_str(), documentAllocator};
    rapidjson::Value nameTag{json::kNameTag, documentAllocator};
    actionSnapshotDom.AddMember(nameTag, nameValue, documentAllocator);

    rapidjson::Value versionValue{action.version.c_str(), documentAllocator};
    rapidjson::Value versionTag{json::kVersionTag, documentAllocator};
    actionSnapshotDom.AddMember(versionTag, versionValue, documentAllocator);

    /// stringify the Action type to serialize it
    const auto actionTypeString = [](ActionType actType) {
        switch (actType) {
        case ActionType::kInstall:
            return "kInstall";
        case ActionType::kUpdate:
            return "kUpdate";
        case ActionType::kRemove:
            return "kRemove";
        default:
            return "Unknown action type";
        }
    }(action.action);
    rapidjson::Value actionValue{actionTypeString, documentAllocator};
    rapidjson::Value actionTag{json::kActionTag, documentAllocator};
    actionSnapshotDom.AddMember(actionTag, actionValue, documentAllocator);

    /// stringify the Resolution type to serialize it
    const auto resolutionTypeString = [](ResultType res) {
        switch (res) {
        case ResultType::kActivated:
            return "kActivated";
        case ResultType::kActivatedAndRolledBack:
            return "kActivatedAndRolledBack";
        case ResultType::kVerificationFailed:
            return "kVerificationFailed";
        default:
            return "Unknown resolution type";
        }
    }(action.resolution);
    rapidjson::Value resolutionValue{resolutionTypeString, documentAllocator};
    rapidjson::Value resolutionTag{json::kResolutionTag, documentAllocator};
    actionSnapshotDom.AddMember(resolutionTag, resolutionValue, documentAllocator);

    rapidjson::Value failureError;
    failureError.SetUint64(action.failureError);
    rapidjson::Value failureErrorTag{json::kFailureErrorTag, documentAllocator};
    actionSnapshotDom.AddMember(failureErrorTag, failureError, documentAllocator);

    std::stringstream ss;
    ss << "[Action: " << actionTypeString << "; FailureError: " << action.failureError << "; Name: " << action.name
       << "; Resolution: " << resolutionTypeString << "; Time: " << action.time << "; Version: " << action.version
       << "]";
    log_.LogDebug() << ss.str();
    return actionSnapshotDom;
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
