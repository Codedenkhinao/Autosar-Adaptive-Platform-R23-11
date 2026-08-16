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

#ifndef LOGGING_BASE_TEST_H
#define LOGGING_BASE_TEST_H

#include "gtest/gtest.h"
#include "mocklib/dltmock.h"
#include "ara/log/common.h"

using namespace ::testing;

namespace ara
{
namespace log
{
class Logger;
}  // namespace log
}  // namespace ara

struct LoggingBaseTest : Test
{
    LoggingBaseTest()
    {
        test::initDltMock(&dltMock);

        EXPECT_CALL(dltMock, dlt_set_resend_timeout_atexit(100)).WillRepeatedly(Return(0));

        EXPECT_CALL(dltMock, dlt_user_log_write_start(_, _, _)).WillRepeatedly(Return(DLT_RETURN_TRUE));
        EXPECT_CALL(dltMock, dlt_user_log_write_finish(_)).WillRepeatedly(Return(DLT_RETURN_OK));
        EXPECT_CALL(dltMock, dlt_user_log_write_utf8_string(_, _)).WillRepeatedly(Return(DLT_RETURN_TRUE));
        EXPECT_CALL(dltMock, dlt_user_log_write_sized_utf8_string(_, _, _)).WillRepeatedly(Return(DLT_RETURN_TRUE));
        EXPECT_CALL(dltMock, dlt_user_log_write_int32(_, _)).WillRepeatedly(Return(DLT_RETURN_TRUE));
        EXPECT_CALL(dltMock, dlt_user_log_write_sized_utf8_string_attr(_, _, _, _))
            .WillRepeatedly(Return(DLT_RETURN_TRUE));
        EXPECT_CALL(dltMock, dlt_user_log_write_uint8_attr(_, _, _, _)).WillRepeatedly(Return(DLT_RETURN_TRUE));
    }

    virtual ~LoggingBaseTest()
    {
        test::cleanupDltMock();
    }

    virtual void expectInitDltLib() = 0;

    void expectDltCheckLibVersion()
    {
        EXPECT_CALL(
            dltMock, dlt_check_library_version(StrEq(_DLT_PACKAGE_MAJOR_VERSION), StrEq(_DLT_PACKAGE_MINOR_VERSION)))
            .WillOnce(Return(DLT_RETURN_OK));
    }

    void expectDltInit()
    {
        EXPECT_CALL(dltMock, dlt_init()).WillOnce(Return(DLT_RETURN_OK));
    }

    void expectDltRegisterApp(const char* appId, const char* appDescr)
    {
        EXPECT_CALL(dltMock, dlt_register_app(StrEq(appId), StrEq(appDescr))).WillOnce(Return(DLT_RETURN_OK));
    }

    void expectDltEnableLocalPrint()
    {
        EXPECT_CALL(dltMock, dlt_enable_local_print()).WillOnce(Return(DLT_RETURN_OK));
    }

    void expectDltSetApplicationLimit(ara::log::LogLevel logLevel)
    {
        EXPECT_CALL(
            dltMock, dlt_set_application_ll_ts_limit(static_cast<DltLogLevelType>(logLevel), DLT_TRACE_STATUS_OFF))
            .WillOnce(Return(DLT_RETURN_OK));
    }

    void expectCreateInternalLogger()
    {
        const auto expectedLogLevel{ara::log::LogLevel::kVerbose};
        expectRegisterContext(internalCtxId, expectedLogLevel);
    }

    void expectRegisterContext(const char* contextId, ara::log::LogLevel logLevel)
    {
        EXPECT_CALL(
            dltMock, dlt_register_context_ll_ts(_, StrEq(contextId), _, static_cast<DltLogLevelType>(logLevel), _))
            .WillOnce(Return(DLT_RETURN_OK));
    }

    void expectRegisterContext(const char* contextId, const char* contextDescr, ara::log::LogLevel logLevel)
    {
        EXPECT_CALL(dltMock,
            dlt_register_context_ll_ts(
                _, StrEq(contextId), StrEq(contextDescr), static_cast<DltLogLevelType>(logLevel), _))
            .WillOnce(Return(DLT_RETURN_OK));
    }

    void expectDltFileInit(const char* appId, const char* directoryPath)
    {
        const std::string expectedFileExt{".dlt"};
        const std::string expectedFile{std::string(directoryPath) + "/" + appId + expectedFileExt};
        EXPECT_CALL(dltMock, dlt_init_file(StrEq(expectedFile.c_str()))).WillOnce(Return(DLT_RETURN_OK));
    }

    void expectDltPrintWithAttributes()
    {
        EXPECT_CALL(dltMock, dlt_print_with_attributes(true));
    }

    void expectCleanupDltLib()
    {
        EXPECT_CALL(dltMock, dlt_unregister_context(_)).WillRepeatedly(Return(DLT_RETURN_OK));
        EXPECT_CALL(dltMock, dlt_unregister_app());
    }

    void expectDevNullFileRedirection()
    {
        EXPECT_CALL(dltMock, dlt_init_file(StrEq("/dev/null"))).WillOnce(Return(DLT_RETURN_OK));
    }

    void verifyLoggerContextId(ara::log::Logger& logger, const char* expectedContextId);

    const char* const internalCtxId{"INTM"};
    StrictMock<DltMock> dltMock;
};

#endif  // LOGGING_BASE_TEST_H
