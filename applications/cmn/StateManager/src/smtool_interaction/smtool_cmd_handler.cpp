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

#include "smtool_interaction/smtool_cmd_handler.h"
#include "smtool_interaction/smtool_definitions.h"
#include "constants.h"
#include "ara/log/logger.h"

#include <cstdint>
#include <exception>

namespace apd
{
namespace sm
{

namespace
{
ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger = ara::log::CreateLogger("STCH", "SmtoolCommandHandler");
    return logger;
}
}  // namespace

ara::core::StringView SmtoolCommandHandler::GetNextString(const ara::core::String& messageReceived,
    size_t startPosition)
{
    const size_t endPosition = messageReceived.find(kSmtoolMessageDelimiter, startPosition);
    if (endPosition == ara::core::String::npos) {
        return "";
    }

    ara::core::StringView nextStringView((messageReceived.data() + startPosition), (endPosition - startPosition));

    return nextStringView;
}

ara::core::String SmtoolCommandHandler::HandleCommand(const ara::core::String& messageReceived)
{
    if (messageReceived.empty()) {
        return "";
    }

    ara::core::String result;
    std::uint32_t command = static_cast<std::uint32_t>(SmtoolCommand::kInvalid);
    size_t dataOffset = 0u;

    try {
        command = std::stoi(messageReceived.c_str(), &dataOffset);
        dataOffset += sizeof(kSmtoolMessageDelimiter);
    } catch (const std::exception& e) {
        Log().LogError() << "Received malformed message, incorrect command value";
        return "";
    }

    switch (command) {
    case static_cast<std::uint32_t>(SmtoolCommand::kGetState):
        Log().LogDebug() << "Received GetState command";
        result = GetState(messageReceived, dataOffset);
        break;

    case static_cast<std::uint32_t>(SmtoolCommand::kGetFunctionGroups):
        Log().LogDebug() << "Received GetFunctionGroups command";
        result = GetFunctionGroups();
        break;

    case static_cast<std::uint32_t>(SmtoolCommand::kGetFgsStates):
        Log().LogDebug() << "Received GetFunctionGroups with states command";
        result = GetFgsStates();
        break;

    default:
        Log().LogError() << "Received unsupported command";
        break;
    }

    return result;
}

ara::core::String SmtoolCommandHandler::GetState(const ara::core::String& messageReceived, size_t dataOffset)
{
    ara::core::StringView functionGroupName = GetNextString(messageReceived, dataOffset);
    if (functionGroupName.empty()) {
        Log().LogError() << "Malformed GetState command received, function group name is missing";
        return "";
    }

    ara::core::String currentState = emFacade_.GetState(functionGroupName);
    if (currentState.empty()) {
        Log().LogError() << "Cannot obtain information about current state of function group:" << functionGroupName;
    }

    return currentState;
}

ara::core::String SmtoolCommandHandler::GetFunctionGroups()
{
    // TODO: add missing implementation
    return "";
}

ara::core::String SmtoolCommandHandler::GetFgsStates()
{
    // TODO: add missing implementation
    return "";
}

}  // namespace sm
}  // namespace apd
