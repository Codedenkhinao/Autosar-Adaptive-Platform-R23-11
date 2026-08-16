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

#ifndef DLTMOCK_H
#define DLTMOCK_H

#include "gmock/gmock.h"
#include <dlt/dlt.h>

class DltMock
{
public:
    MOCK_METHOD2(dlt_check_library_version,
        DltReturnValue(const char* user_major_version, const char* user_minor_version));

    MOCK_METHOD2(dlt_register_app, DltReturnValue(const char* appid, const char* description));
    MOCK_METHOD0(dlt_unregister_app, DltReturnValue());

    MOCK_METHOD0(dlt_enable_local_print, DltReturnValue());

    MOCK_METHOD5(dlt_register_context_ll_ts,
        DltReturnValue(DltContext* handle,
            const char* contextid,
            const char* description,
            int loglevel,
            int tracestatus));
    MOCK_METHOD1(dlt_unregister_context, DltReturnValue(DltContext* handle));

    MOCK_METHOD2(dlt_set_application_ll_ts_limit,
        DltReturnValue(DltLogLevelType loglevel, DltTraceStatusType tracestatus));

    MOCK_METHOD3(dlt_user_log_write_start,
        DltReturnValue(DltContext* handle, DltContextData* log, DltLogLevelType loglevel));
    MOCK_METHOD1(dlt_user_log_write_finish, DltReturnValue(DltContextData* log));

    MOCK_METHOD2(dlt_user_log_write_bool, DltReturnValue(DltContextData* log, uint8_t data));
    MOCK_METHOD3(dlt_user_log_write_bool_attr, DltReturnValue(DltContextData* log, uint8_t data, const char* name));

    MOCK_METHOD2(dlt_user_log_write_uint8, DltReturnValue(DltContextData* log, uint8_t data));
    MOCK_METHOD4(dlt_user_log_write_uint8_attr,
        DltReturnValue(DltContextData* log, uint8_t data, const char* name, const char* unit));
    MOCK_METHOD2(dlt_user_log_write_uint16, DltReturnValue(DltContextData* log, uint16_t data));
    MOCK_METHOD4(dlt_user_log_write_uint16_attr,
        DltReturnValue(DltContextData* log, uint16_t data, const char* name, const char* unit));
    MOCK_METHOD2(dlt_user_log_write_uint32, DltReturnValue(DltContextData* log, uint32_t data));
    MOCK_METHOD4(dlt_user_log_write_uint32_attr,
        DltReturnValue(DltContextData* log, uint32_t data, const char* name, const char* unit));
    MOCK_METHOD2(dlt_user_log_write_uint64, DltReturnValue(DltContextData* log, uint64_t data));
    MOCK_METHOD4(dlt_user_log_write_uint64_attr,
        DltReturnValue(DltContextData* log, uint64_t data, const char* name, const char* unit));

    MOCK_METHOD2(dlt_user_log_write_int8, DltReturnValue(DltContextData* log, int8_t data));
    MOCK_METHOD4(dlt_user_log_write_int8_attr,
        DltReturnValue(DltContextData* log, int8_t data, const char* name, const char* unit));
    MOCK_METHOD2(dlt_user_log_write_int16, DltReturnValue(DltContextData* log, int16_t data));
    MOCK_METHOD4(dlt_user_log_write_int16_attr,
        DltReturnValue(DltContextData* log, int16_t data, const char* name, const char* unit));
    MOCK_METHOD2(dlt_user_log_write_int32, DltReturnValue(DltContextData* log, int32_t data));
    MOCK_METHOD4(dlt_user_log_write_int32_attr,
        DltReturnValue(DltContextData* log, int32_t data, const char* name, const char* unit));
    MOCK_METHOD2(dlt_user_log_write_int64, DltReturnValue(DltContextData* log, int64_t data));
    MOCK_METHOD4(dlt_user_log_write_int64_attr,
        DltReturnValue(DltContextData* log, int64_t data, const char* name, const char* unit));

    MOCK_METHOD2(dlt_user_log_write_float32, DltReturnValue(DltContextData* log, float32_t data));
    MOCK_METHOD4(dlt_user_log_write_float32_attr,
        DltReturnValue(DltContextData* log, float32_t data, const char* name, const char* unit));
    MOCK_METHOD2(dlt_user_log_write_float64, DltReturnValue(DltContextData* log, double data));
    MOCK_METHOD4(dlt_user_log_write_float64_attr,
        DltReturnValue(DltContextData* log, float64_t data, const char* name, const char* unit));

    MOCK_METHOD2(dlt_user_log_write_utf8_string, DltReturnValue(DltContextData* log, const char* text));
    MOCK_METHOD3(dlt_user_log_write_utf8_string_attr,
        DltReturnValue(DltContextData* log, const char* text, const char* name));
    MOCK_METHOD3(dlt_user_log_write_sized_utf8_string,
        DltReturnValue(DltContextData* log, const char* text, uint16_t length));
    MOCK_METHOD4(dlt_user_log_write_sized_utf8_string_attr,
        DltReturnValue(DltContextData* log, const char* text, uint16_t length, const char* name));
    MOCK_METHOD2(dlt_user_log_write_string, DltReturnValue(DltContextData* log, const char* text));
    MOCK_METHOD4(dlt_user_log_write_sized_constant_string_attr,
        DltReturnValue(DltContextData* log, const char* text, uint16_t length, const char* name));
    MOCK_METHOD3(dlt_user_log_write_raw, DltReturnValue(DltContextData* log, void* data, uint16_t length));
    MOCK_METHOD4(dlt_user_log_write_raw_attr,
        DltReturnValue(DltContextData* log, const void* data, uint16_t length, const char* name));
    MOCK_METHOD4(dlt_user_log_write_raw_formatted,
        DltReturnValue(DltContextData* log, void* data, uint16_t length, DltFormatType type));

    MOCK_METHOD3(dlt_user_log_write_uint8_formatted,
        DltReturnValue(DltContextData* log, uint8_t data, DltFormatType type));
    MOCK_METHOD3(dlt_user_log_write_uint16_formatted,
        DltReturnValue(DltContextData* log, uint16_t data, DltFormatType type));
    MOCK_METHOD3(dlt_user_log_write_uint32_formatted,
        DltReturnValue(DltContextData* log, uint32_t data, DltFormatType type));
    MOCK_METHOD3(dlt_user_log_write_uint64_formatted,
        DltReturnValue(DltContextData* log, uint64_t data, DltFormatType type));
    MOCK_METHOD1(dlt_set_resend_timeout_atexit, int(uint32_t timeout_in_milliseconds));

    MOCK_METHOD0(dlt_get_log_state, int());

    MOCK_METHOD0(dlt_init, DltReturnValue());
    MOCK_METHOD1(dlt_init_file, DltReturnValue(const char* name));
    MOCK_METHOD1(dlt_print_with_attributes, void(bool state));
};

namespace test
{

void initDltMock(DltMock* dltMock) noexcept;
void cleanupDltMock() noexcept;

}  // namespace test

#endif  // DLTMOCK_H
