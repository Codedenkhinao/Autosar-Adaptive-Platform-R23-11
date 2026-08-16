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
#include "ara/log/logger.h"
#include "logging.h"

namespace
{

ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger{ara::log::CreateLogger("DPDU", "DPDU API Context", ara::log::LogLevel::kVerbose)};
    return logger;
}

}  // namespace

struct LogStreamImpl
{
    ara::log::LogStream backendLogStream;
};

// the standard prefers round brackets initialization for make_unique
// we have to use std::unique_ptr<LogStreamImpl>(new ...) since we're using C++17
// in C++20 pImpl_{std::make_unique<LogStreamImpl>(GetLogger().LogInfo())} will compile
// due to the new rule allowing initializing aggregates from a parenthesized list of values.
LogInfoStream::LogInfoStream()
    : pImpl_{new LogStreamImpl{GetLogger().LogInfo()}}
{ }

LogInfoStream::~LogInfoStream()
{ }

LogInfoStream& LogInfoStream::operator<<(const std::string_view value)
{
    ara::core::StringView acData(value.data(), value.size());
    pImpl_->backendLogStream << acData;
    return *this;
}

// the standard prefers round brackets initialization for make_unique
// we have to use std::unique_ptr<LogStreamImpl>(new ...) since we're using C++17
// in C++20 pImpl_{std::make_unique<LogStreamImpl>(GetLogger().LogInfo())} will compile
// due to the new rule allowing initializing aggregates from a parenthesized list of values.
LogErrorStream::LogErrorStream()
    : pImpl_{new LogStreamImpl{GetLogger().LogError()}}
{ }

LogErrorStream::~LogErrorStream()
{ }

LogErrorStream& LogErrorStream::operator<<(const std::string_view value)
{
    ara::core::StringView acData(value.data(), value.size());
    pImpl_->backendLogStream << acData;
    return *this;
}

LogInfoStream PduApiLogger::LogInfo()
{
    return LogInfoStream{};
}

LogErrorStream PduApiLogger::LogError()
{
    return LogErrorStream{};
}
