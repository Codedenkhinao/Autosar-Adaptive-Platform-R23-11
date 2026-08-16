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

#include <dlt/dlt.h>
#include "ara/log/ifc/logging.h"
#include "ara/log/internal/logmanager.h"
#include "ara/log/common.h"
#include <mutex>
#include <iostream>
namespace ara
{
namespace log
{

namespace
{
std::once_flag gCheckLoggingInit;
internal::LogManager& logManager()
{
    static auto logManager = new internal::LogManager();
    return *logManager;
}
}  // namespace

namespace ifc
{

void InitLogging(std::string appId,
    std::string appDescription,
    LogLevel appDefLogLevel,
    LogMode logMode,
    std::string directoryPath) noexcept
{

    std::call_once(gCheckLoggingInit, [&]() {
        logManager().initialize(ara::core::StringView{appId.c_str(), appId.size()},
            ara::core::StringView{appDescription.c_str(), appDescription.size()},
            appDefLogLevel,
            logMode,
            ara::core::StringView{directoryPath.c_str(), directoryPath.size()});
    });
}

}  // namespace ifc

Logger& CreateLogger(ara::core::StringView ctxId,
    ara::core::StringView ctxDescription,
    LogLevel ctxDefLogLevel) noexcept
{
    std::call_once(gCheckLoggingInit, []() { std::cerr << "ara::core::Initialization missing" << std::endl; });
    auto appliedDefLogLevel = (LogLevel::kUnspecified == ctxDefLogLevel) ? logManager().getDefLogLevel() : ctxDefLogLevel;
    return logManager().createLogContext(ctxId, ctxDescription, appliedDefLogLevel);
}

static_assert(static_cast<DltLogLevelType>(LogLevel::kOff) == DLT_LOG_OFF,
    "LogLevel::kOff does not match DltLogLevelType::DLT_LOG_OFF");
static_assert(static_cast<DltLogLevelType>(LogLevel::kFatal) == DLT_LOG_FATAL,
    "LogLevel::kFatal does not match DltLogLevelType::DLT_LOG_FATAL");
static_assert(static_cast<DltLogLevelType>(LogLevel::kError) == DLT_LOG_ERROR,
    "LogLevel::kError does not match DltLogLevelType::DLT_LOG_ERROR");
static_assert(static_cast<DltLogLevelType>(LogLevel::kWarn) == DLT_LOG_WARN,
    "LogLevel::kWarn does not match DltLogLevelType::DLT_LOG_WARN");
static_assert(static_cast<DltLogLevelType>(LogLevel::kInfo) == DLT_LOG_INFO,
    "LogLevel::kInfo does not match DltLogLevelType::DLT_LOG_INFO");
static_assert(static_cast<DltLogLevelType>(LogLevel::kDebug) == DLT_LOG_DEBUG,
    "LogLevel::kDebug does not match DltLogLevelType::DLT_LOG_DEBUG");
static_assert(static_cast<DltLogLevelType>(LogLevel::kVerbose) == DLT_LOG_VERBOSE,
    "LogLevel::kVerbose does not match DltLogLevelType::DLT_LOG_VERBOSE");

static_assert(
    static_cast<DltReturnValue>(internal::LogReturnValue::kReturnLoggingDisabled) == DLT_RETURN_LOGGING_DISABLED,
    "internal::LogReturnValue::kReturnLoggingDisabled does not match DltReturnValue::DLT_RETURN_LOGGING_DISABLED");
static_assert(
    static_cast<DltReturnValue>(internal::LogReturnValue::kReturnUserBufferFull) == DLT_RETURN_USER_BUFFER_FULL,
    "internal::LogReturnValue::kReturnUserBufferFull does not match DltReturnValue::DLT_RETURN_USER_BUFFER_FULL");
static_assert(
    static_cast<DltReturnValue>(internal::LogReturnValue::kReturnWrongParameter) == DLT_RETURN_WRONG_PARAMETER,
    "internal::LogReturnValue::kReturnWrongParameter does not match DltReturnValue::DLT_RETURN_WRONG_PARAMETER");
static_assert(static_cast<DltReturnValue>(internal::LogReturnValue::kReturnBufferFull) == DLT_RETURN_BUFFER_FULL,
    "internal::LogReturnValue::kReturnBufferFull does not match DltReturnValue::DLT_RETURN_BUFFER_FULL");
static_assert(static_cast<DltReturnValue>(internal::LogReturnValue::kReturnPipeFull) == DLT_RETURN_PIPE_FULL,
    "internal::LogReturnValue::kReturnPipeFUll does not match DltReturnValue::DLT_RETURN_PIPE_FULL");
static_assert(static_cast<DltReturnValue>(internal::LogReturnValue::kReturnPipeError) == DLT_RETURN_PIPE_ERROR,
    "internal::LogReturnValue::kReturnPipeError does not match DltReturnValue::DLT_RETURN_PIPE_ERROR");
static_assert(static_cast<DltReturnValue>(internal::LogReturnValue::kReturnError) == DLT_RETURN_ERROR,
    "internal::LogReturnValue::kReturnError does not match DltReturnValue::DLT_RETURN_ERROR");
static_assert(static_cast<DltReturnValue>(internal::LogReturnValue::kReturnOk) == DLT_RETURN_OK,
    "internal::LogReturnValue::kReturnOk does not match DltReturnValue::DLT_RETURN_OK");
static_assert(static_cast<DltReturnValue>(internal::LogReturnValue::kReturnTrue) == DLT_RETURN_TRUE,
    "internal::LogReturnValue::kReturnTrue does not match DltReturnValue::DLT_RETURN_TRUE");

}  // namespace log
}  // namespace ara
