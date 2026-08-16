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

#include "constants.h"
#include "config/state_machine_parser.h"

#include "apd/manifestreader/manifest_reader.h"
#include "ara/log/logger.h"
#include "apd/crc/crc.h"

#include <fstream>

namespace apd
{
namespace sm
{
namespace config
{

namespace
{
ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger = ara::log::CreateLogger("SMP", "State Machine Parser");
    return logger;
}
}  // namespace

StateMachineParser::StateMachineParser(ara::core::StringView manifestPath)
{
    Log().LogInfo() << "Opening State Machine Data File: " << manifestPath;
    auto manifestRes = apd::manifestreader::OpenManifest(manifestPath);
    if (!manifestRes) {
        Log().LogError() << "StateMachineParser: error opening Manifest at " << manifestPath;
        return;
    }
    auto manifest = std::move(manifestRes).Value();

    ParseStateMachine(manifest);
    ParseActionList(manifest);
    ParseFunctionGroupStateActionItem(manifest);
    ParseStateMachineActionItem(manifest);
    ParseSyncActionItem(manifest);
}

void StateMachineParser::ParseStateMachine(std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto stateMachines = manifest->GetArray<StateMachine>("state_machines");

    if (!stateMachines) {
        Log().LogError() << "StateMachineParser: error reading StateMachine";
        return;
    }
    stateMachines_ = std::move(stateMachines).Value();
}

void StateMachineParser::ParseActionList(std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto actionLists = manifest->GetArray<ActionList>("action_lists");

    if (!actionLists) {
        Log().LogError() << "StateMachineParser: error reading ActionList";
        return;
    }
    actionLists_ = std::move(actionLists).Value();
}

void StateMachineParser::ParseFunctionGroupStateActionItem(std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto functionGroupStateActionItem
        = manifest->GetArray<FunctionGroupStateActionItem>("state_management_set_function_group_state_action_items");

    if (!functionGroupStateActionItem) {
        Log().LogError() << "StateMachineParser: error reading FunctionGroupStateActionItem";
        return;
    }

    functionGroupStateActionItems_ = std::move(functionGroupStateActionItem).Value();
}

void StateMachineParser::ParseStateMachineActionItem(std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto stateMachineActionItem
        = manifest->GetArray<StateMachineActionItem>("state_management_state_machine_action_items");

    if (!stateMachineActionItem) {
        Log().LogError() << "StateMachineParser: error reading StateMachineActionItem";
        return;
    }

    stateMachineActionItems_ = std::move(stateMachineActionItem).Value();
}

void StateMachineParser::ParseSyncActionItem(std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto syncActionItem = manifest->GetArray<SyncActionItem>("state_management_sync_action_items");

    if (!syncActionItem) {
        Log().LogError() << "StateMachineParser: error reading SyncActionItem";
        return;
    }

    syncActionItems_ = std::move(syncActionItem).Value();
}

}  // namespace config
}  // namespace sm
}  // namespace apd
