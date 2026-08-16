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

#include "ara/log/logger.h"
#include "ara/log/log_stream.h"
#include "ara/log/internal/utility.h"
#include <dlt/dlt.h>
#include <algorithm>

namespace ara
{
namespace log
{

namespace
{

DltContextData* toContextData(void* context) noexcept
{
    return static_cast<DltContextData*>(context);
}

}  // namespace

LogStream::LogStream(LogLevel logLevel, const Logger& logger) noexcept
{
    logLocalData_ = static_cast<void*>(new DltContextData);
    if (logger.IsEnabled(logLevel)) {
        logRet_ = static_cast<internal::LogReturnValue>(
            dlt_user_log_write_start(static_cast<DltContext*>(logger.getContext()),
                toContextData(logLocalData_),
                static_cast<DltLogLevelType>(logLevel)));
    } else {
        logRet_ = internal::LogReturnValue::kReturnLoggingDisabled;
    }
}

LogStream::~LogStream()
{
    if (isInitialized() && getBufSize() > 0) {
        (void)dlt_user_log_write_finish(toContextData(logLocalData_));
    }

    delete toContextData(logLocalData_);
}

void LogStream::Flush() noexcept
{
    if (isInitialized() && getBufSize() > 0) {
        (void)dlt_user_log_write_finish(toContextData(logLocalData_));
        logRet_ = static_cast<internal::LogReturnValue>(dlt_user_log_write_start(toContextData(logLocalData_)->handle,
            toContextData(logLocalData_),
            static_cast<DltLogLevelType>(toContextData(logLocalData_)->log_level)));
    }
}

LogStream& LogStream::operator<<(bool value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_bool(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& LogStream::operator<<(uint8_t value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint8(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& LogStream::operator<<(uint16_t value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint16(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& LogStream::operator<<(uint32_t value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint32(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& LogStream::operator<<(uint64_t value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint64(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& LogStream::operator<<(int8_t value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_int8(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& LogStream::operator<<(int16_t value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_int16(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& LogStream::operator<<(int32_t value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_int32(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& LogStream::operator<<(int64_t value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_int64(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& LogStream::operator<<(float value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_float32(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& LogStream::operator<<(double value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_float64(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& LogStream::operator<<(const LogHex8& value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint8_formatted(toContextData(logLocalData_), value.value, DLT_FORMAT_HEX8);
    }
    return *this;
}

LogStream& LogStream::operator<<(const LogHex16& value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint16_formatted(toContextData(logLocalData_), value.value, DLT_FORMAT_HEX16);
    }
    return *this;
}

LogStream& LogStream::operator<<(const LogHex32& value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint32_formatted(toContextData(logLocalData_), value.value, DLT_FORMAT_HEX32);
    }
    return *this;
}

LogStream& LogStream::operator<<(const LogHex64& value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint64_formatted(toContextData(logLocalData_), value.value, DLT_FORMAT_HEX64);
    }
    return *this;
}

LogStream& LogStream::operator<<(const LogBin8& value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint8_formatted(toContextData(logLocalData_), value.value, DLT_FORMAT_BIN8);
    }
    return *this;
}

LogStream& LogStream::operator<<(const LogBin16& value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint16_formatted(toContextData(logLocalData_), value.value, DLT_FORMAT_BIN16);
    }
    return *this;
}

LogStream& LogStream::operator<<(const LogBin32& value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint32_formatted(toContextData(logLocalData_), value.value, DLT_FORMAT_DEFAULT);
    }
    return *this;
}

LogStream& LogStream::operator<<(const LogBin64& value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_uint64_formatted(toContextData(logLocalData_), value.value, DLT_FORMAT_DEFAULT);
    }
    return *this;
}

LogStream& LogStream::operator<<(const ara::core::StringView value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_sized_utf8_string(toContextData(logLocalData_), value.data(), value.size());
    }

    return *this;
}

LogStream& LogStream::operator<<(const char* const value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_utf8_string(toContextData(logLocalData_), value);
    }
    return *this;
}

LogStream& operator<<(LogStream& out, const ara::core::ErrorCode& value) noexcept
{
    if (out.isInitialized()) {
        constexpr size_t BUFSIZE = 1024;
        char buf[BUFSIZE];
        int const len = snprintf(buf, BUFSIZE, "%s:%d:", value.Domain().Name(), value.Value());
        if (len > 0 && static_cast<std::size_t>(len) < BUFSIZE) {
            size_t const maxMessageLen = std::min(value.Message().size(), BUFSIZE - len);
            snprintf(buf + len, BUFSIZE - len, "%.*s", static_cast<int>(maxMessageLen), value.Message().data());

            (void)dlt_user_log_write_utf8_string(toContextData(out.logLocalData_), buf);
        }
    }

    return out;
}

LogStream& LogStream::operator<<(ara::core::Span<const ara::core::Byte> value) noexcept
{
    if (isInitialized()) {
        (void)dlt_user_log_write_raw(
            toContextData(logLocalData_), static_cast<void*>(const_cast<ara::core::Byte*>(value.data())), value.size());
    }
    return *this;
}

LogStream& LogStream::WithLocation(ara::core::StringView file, int line) noexcept
{
    if (isInitialized() && getBufSize() == 0) {
        (void)dlt_user_log_write_sized_utf8_string(toContextData(logLocalData_), file.data(), file.size());
        (void)dlt_user_log_write_int32(toContextData(logLocalData_), line);
    }
    return *this;
}

/* Support for extra types that transforms into native types */
LogStream& operator<<(LogStream& out, LogLevel value) noexcept
{
    return (out << internal::to_string(value));
}

LogStream& operator<<(LogStream& out, const ara::core::InstanceSpecifier& value) noexcept
{
    out << value.ToString().data();
    return out;
}

void LogStream::putValue(bool value, const char* name, const char* /*ignore*/, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_bool_attr(toContextData(logLocalData_), value, name);
}

void LogStream::putValue(uint8_t value, const char* name, const char* unit, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_uint8_attr(toContextData(logLocalData_), value, name, unit);
}

void LogStream::putValue(uint16_t value, const char* name, const char* unit, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_uint16_attr(toContextData(logLocalData_), value, name, unit);
}

void LogStream::putValue(uint32_t value, const char* name, const char* unit, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_uint32_attr(toContextData(logLocalData_), value, name, unit);
}

void LogStream::putValue(uint64_t value, const char* name, const char* unit, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_uint64_attr(toContextData(logLocalData_), value, name, unit);
}

void LogStream::putValue(int8_t value, const char* name, const char* unit, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_int8_attr(toContextData(logLocalData_), value, name, unit);
}

void LogStream::putValue(int16_t value, const char* name, const char* unit, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_int16_attr(toContextData(logLocalData_), value, name, unit);
}

void LogStream::putValue(int32_t value, const char* name, const char* unit, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_int32_attr(toContextData(logLocalData_), value, name, unit);
}

void LogStream::putValue(int64_t value, const char* name, const char* unit, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_int64_attr(toContextData(logLocalData_), value, name, unit);
}

void LogStream::putValue(float value, const char* name, const char* unit, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_float32_attr(toContextData(logLocalData_), value, name, unit);
}

void LogStream::putValue(double value, const char* name, const char* unit, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_float64_attr(toContextData(logLocalData_), value, name, unit);
}

void LogStream::putValue(const ara::core::StringView& value,
    const char* name,
    const char* /*ignore*/,
    Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_sized_utf8_string_attr(toContextData(logLocalData_), value.data(), value.size(), name);
}

void LogStream::putValue(const char* value, const char* name, const char* /*ignore*/, Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_utf8_string_attr(toContextData(logLocalData_), value, name);
}

void LogStream::putValue(const ara::core::Span<const ara::core::Byte>& value,
    const char* name,
    const char* /*ignore*/,
    Format const& fmt) noexcept
{
    static_cast<void>(fmt);  // libdlt does not support this yet
    (void)dlt_user_log_write_raw_attr(toContextData(logLocalData_), value.data(), value.size(), name);
}

bool LogStream::isInitialized() const noexcept
{
    return logRet_ > internal::LogReturnValue::kReturnOk;
}

std::size_t LogStream::getBufSize() const noexcept
{
    return toContextData(logLocalData_)->size;
}

}  // namespace log
}  // namespace ara
