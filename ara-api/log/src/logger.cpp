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

#include "ara/core/string_view.h"
#include "ara/core/string.h"
#include "ara/log/logger.h"
#include <dlt/dlt.h>
#include <atomic>

namespace ara
{
namespace log
{

using namespace ara::core;

class Logger::Impl
{
public:
    Impl(const Logger& logger,
        ara::core::StringView ctxId,
        ara::core::StringView ctxDescription,
        LogLevel ctxDefLogLevel)
        : logger_(logger)
    {
        String id{ctxId};
        String desc{ctxDescription};

        DltReturnValue ret = dlt_register_context_ll_ts(
            &dltContext_, id.c_str(), desc.c_str(), static_cast<DltLogLevelType>(ctxDefLogLevel), DLT_TRACE_STATUS_OFF);

        dlt_set_resend_timeout_atexit(100);

        if (ret < DltReturnValue::DLT_RETURN_OK) {
            String err_msg = "logging: unable to register context [" + id
                + "] to DLT back-end. Error-code: " + std::to_string(static_cast<int>(ret)).c_str();
            DLT_LOG(dltContext_, DLT_LOG_ERROR, DLT_STRING(err_msg.c_str()));
        } else {
            isRegistered_ = true;
        }
    };

    ~Impl()
    {
        deinitialize();
    }

    void deinitialize() noexcept
    {
        if (isRegistered_) {
            isRegistered_ = false;
            (void)dlt_unregister_context(&dltContext_);
        }
    }

    bool IsEnabled(LogLevel logLevel) const noexcept
    {
        return (
            dlt_user_is_logLevel_enabled(const_cast<DltContext*>(&dltContext_), static_cast<DltLogLevelType>(logLevel))
            == DLT_RETURN_TRUE);
    }

    LogStream LogFatal() const noexcept
    {
        return {LogLevel::kFatal, logger_};
    }

    LogStream LogError() const noexcept
    {
        return {LogLevel::kError, logger_};
    }

    LogStream LogWarn() const noexcept
    {
        return {LogLevel::kWarn, logger_};
    }

    LogStream LogInfo() const noexcept
    {
        return {LogLevel::kInfo, logger_};
    }

    LogStream LogDebug() const noexcept
    {
        return {LogLevel::kDebug, logger_};
    }

    LogStream LogVerbose() const noexcept
    {
        return {LogLevel::kVerbose, logger_};
    }

    LogStream WithLevel(LogLevel logLevel) const noexcept
    {
        return {logLevel, logger_};
    }

    void* getContext() noexcept
    {
        return &dltContext_;
    }

    const Logger& logger_;

    std::atomic<bool> isRegistered_{false};
    DltContext dltContext_{};
};

Logger::Logger(StringView ctxId, StringView ctxDescription, LogLevel ctxDefLogLevel)
    : pImpl{std::make_unique<Impl>(*this, ctxId, ctxDescription, ctxDefLogLevel)}
{ }

Logger::~Logger() = default;

LogStream Logger::LogFatal() const noexcept
{
    return pImpl->LogFatal();
}

LogStream Logger::LogError() const noexcept
{
    return pImpl->LogError();
}

LogStream Logger::LogWarn() const noexcept
{
    return pImpl->LogWarn();
}

LogStream Logger::LogInfo() const noexcept
{
    return pImpl->LogInfo();
}

LogStream Logger::LogDebug() const noexcept
{
    return pImpl->LogDebug();
}

LogStream Logger::LogVerbose() const noexcept
{
    return pImpl->LogVerbose();
}

LogStream Logger::WithLevel(LogLevel logLevel) const noexcept
{
    return pImpl->WithLevel(logLevel);
}

bool Logger::IsEnabled(LogLevel logLevel) const noexcept
{
    return pImpl->IsEnabled(logLevel);
}

void* Logger::getContext() const noexcept
{
    return pImpl->getContext();
}

void Logger::deinitialize() noexcept
{
    pImpl->deinitialize();
}

ClientState remoteClientState() noexcept
{
    return static_cast<ClientState>(dlt_get_log_state());
}

}  // namespace log
}  // namespace ara
