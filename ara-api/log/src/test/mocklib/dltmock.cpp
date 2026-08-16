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

#include "dltmock.h"

namespace test
{
DltMock* g_dltMock = nullptr;

void initDltMock(DltMock* dltMock) noexcept
{
    g_dltMock = dltMock;
}

void cleanupDltMock() noexcept
{
    g_dltMock = nullptr;
}

}  // namespace test

namespace
{
DltMock& dltMock() noexcept
{
    return *test::g_dltMock;
}

bool isMockSet() noexcept
{
    return test::g_dltMock != nullptr;
}

void incrSize(DltContextData* context) noexcept
{
    ++context->size;
}

void resetBufferSize(DltContextData* context) noexcept
{
    context->size = 0;
}

}  // namespace

DltReturnValue dlt_check_library_version(const char* user_major_version, const char* user_minor_version)
{
    if (isMockSet()) {
        return dltMock().dlt_check_library_version(user_major_version, user_minor_version);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_register_app(const char* appid, const char* description)
{
    if (isMockSet()) {
        return dltMock().dlt_register_app(appid, description);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_unregister_app()
{
    if (isMockSet()) {
        return dltMock().dlt_unregister_app();
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_enable_local_print()
{
    if (isMockSet()) {
        return dltMock().dlt_enable_local_print();
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_register_context_ll_ts(DltContext* handle,
    const char* contextid,
    const char* description,
    int loglevel,
    int tracestatus)
{
    if (not isMockSet()) {
        return DLT_RETURN_ERROR;
    }

    if (contextid[0] != 0) {
        handle->contextID[0] = contextid[0];
    } else {
        return DLT_RETURN_WRONG_PARAMETER;
    }
    if (contextid[1] != 0) {
        handle->contextID[1] = contextid[1];
    } else {
        handle->contextID[1] = 0;
    }
    if (contextid[2] != 0) {
        handle->contextID[2] = contextid[2];
    } else {
        handle->contextID[2] = 0;
    }
    if (contextid[3] != 0) {
        handle->contextID[3] = contextid[3];
    } else {
        handle->contextID[3] = 0;
    }

    handle->log_level_ptr = new int8_t(static_cast<DltLogLevelType>(loglevel));
    return dltMock().dlt_register_context_ll_ts(handle, contextid, description, loglevel, tracestatus);
}

DltReturnValue dlt_unregister_context(DltContext* handle)
{
    auto retValue = DLT_RETURN_ERROR;

    if (isMockSet()) {
        retValue = dltMock().dlt_unregister_context(handle);
    }

    delete handle->log_level_ptr;
    handle->log_level_ptr = nullptr;

    return retValue;
}

DltReturnValue dlt_set_application_ll_ts_limit(DltLogLevelType loglevel, DltTraceStatusType tracestatus)
{
    if (isMockSet()) {
        return dltMock().dlt_set_application_ll_ts_limit(loglevel, tracestatus);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_start(DltContext* handle, DltContextData* log, DltLogLevelType loglevel)
{
    if (isMockSet()) {
        resetBufferSize(log);
        return dltMock().dlt_user_log_write_start(handle, log, loglevel);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_finish(DltContextData* log)
{
    if (isMockSet()) {
        resetBufferSize(log);
        return dltMock().dlt_user_log_write_finish(log);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_bool(DltContextData* log, uint8_t data)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_bool(log, data);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_bool_attr(DltContextData* log, uint8_t data, const char* name)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_bool_attr(log, data, name);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint8(DltContextData* log, uint8_t data)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint8(log, data);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint8_attr(DltContextData* log, uint8_t data, const char* name, const char* unit)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint8_attr(log, data, name, unit);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint16(DltContextData* log, uint16_t data)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint16(log, data);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint16_attr(DltContextData* log, uint16_t data, const char* name, const char* unit)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint16_attr(log, data, name, unit);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint32(DltContextData* log, uint32_t data)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint32(log, data);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint32_attr(DltContextData* log, uint32_t data, const char* name, const char* unit)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint32_attr(log, data, name, unit);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint64(DltContextData* log, uint64_t data)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint64(log, data);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint64_attr(DltContextData* log, uint64_t data, const char* name, const char* unit)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint64_attr(log, data, name, unit);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_int8(DltContextData* log, int8_t data)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_int8(log, data);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_int8_attr(DltContextData* log, int8_t data, const char* name, const char* unit)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_int8_attr(log, data, name, unit);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_int16(DltContextData* log, int16_t data)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_int16(log, data);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_int16_attr(DltContextData* log, int16_t data, const char* name, const char* unit)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_int16_attr(log, data, name, unit);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_int32(DltContextData* log, int32_t data)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_int32(log, data);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_int32_attr(DltContextData* log, int32_t data, const char* name, const char* unit)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_int32_attr(log, data, name, unit);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_int64(DltContextData* log, int64_t data)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_int64(log, data);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_int64_attr(DltContextData* log, int64_t data, const char* name, const char* unit)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_int64_attr(log, data, name, unit);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_float32(DltContextData* log, float32_t data)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_float32(log, data);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_float32_attr(DltContextData* log, float32_t data, const char* name, const char* unit)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_float32_attr(log, data, name, unit);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_float64(DltContextData* log, double data)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_float64(log, data);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_float64_attr(DltContextData* log, float64_t data, const char* name, const char* unit)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_float64_attr(log, data, name, unit);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_utf8_string(DltContextData* log, const char* text)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_utf8_string(log, text);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_utf8_string_attr(DltContextData* log, const char* text, const char* name)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_utf8_string_attr(log, text, name);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_sized_utf8_string(DltContextData* log, const char* text, uint16_t length)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_sized_utf8_string(log, text, length);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_sized_utf8_string_attr(DltContextData* log,
    const char* text,
    uint16_t length,
    const char* name)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_sized_utf8_string_attr(log, text, length, name);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_string(DltContextData* log, const char* text)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_string(log, text);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_sized_constant_string_attr(DltContextData* log,
    const char* text,
    uint16_t length,
    const char* name)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_sized_constant_string_attr(log, text, length, name);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_raw(DltContextData* log, void* data, uint16_t length)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_raw(log, data, length);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_raw_attr(DltContextData* log, const void* data, uint16_t length, const char* name)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_raw_attr(log, data, length, name);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_raw_formatted(DltContextData* log, void* data, uint16_t length, DltFormatType type)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_raw_formatted(log, data, length, type);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint8_formatted(DltContextData* log, uint8_t data, DltFormatType type)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint8_formatted(log, data, type);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint16_formatted(DltContextData* log, uint16_t data, DltFormatType type)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint16_formatted(log, data, type);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint32_formatted(DltContextData* log, uint32_t data, DltFormatType type)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint32_formatted(log, data, type);
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_user_log_write_uint64_formatted(DltContextData* log, uint64_t data, DltFormatType type)
{
    if (isMockSet()) {
        incrSize(log);
        return dltMock().dlt_user_log_write_uint64_formatted(log, data, type);
    }
    return DLT_RETURN_ERROR;
}

int dlt_set_resend_timeout_atexit(uint32_t timeout_in_milliseconds)
{
    if (isMockSet()) {
        return dltMock().dlt_set_resend_timeout_atexit(timeout_in_milliseconds);
    }
    return DLT_RETURN_ERROR;
}

int dlt_get_log_state()
{
    if (isMockSet()) {
        return dltMock().dlt_get_log_state();
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_init()
{
    if (isMockSet()) {
        return dltMock().dlt_init();
    }
    return DLT_RETURN_ERROR;
}

DltReturnValue dlt_init_file(const char* name)
{
    if (isMockSet()) {
        return dltMock().dlt_init_file(name);
    }
    return DLT_RETURN_ERROR;
}

void dlt_print_with_attributes(bool state)
{
    if (isMockSet()) {
        return dltMock().dlt_print_with_attributes(state);
    }
}
