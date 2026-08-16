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

#include "test_logging_base.h"
#include "ara/log/internal/logmanager.h"
#include "ara/log/logger.h"
#include "contextid_matcher.h"

using namespace ::testing;
using namespace ara::log;
using LogManager = ara::log::internal::LogManager;

namespace
{
constexpr char mappedInternalCtxId[]{"XXXX"};
}  // namespace

struct LogManagerInitTest : LoggingBaseTest
{
    void expectInitDltLib() override
    {
        expectDltPrintWithAttributes();
        expectDltCheckLibVersion();
        expectDltInit();
        expectDltRegisterApp(appId, description);
        expectDltSetApplicationLimit(logLevel);
        expectCreateInternalLogger();
    }

    const char* const appId{"TEST"};
    const char* const description{"Unit test app"};
    const LogLevel logLevel{LogLevel::kDebug};
    const LogMode logMode{LogMode::kRemote};
};

TEST_F(LogManagerInitTest, defaultCtorShouldDoNothing)
{
    LogManager logManager;

    expectCleanupDltLib();
}

TEST_F(LogManagerInitTest, shouldInitializeDlt)
{
    LogManager logManager;

    expectInitDltLib();
    logManager.initialize(appId, description, logLevel, logMode, "");

    expectCleanupDltLib();
}

struct LogManagerBaseTest : LoggingBaseTest
{
    void expectInitDltLib() override
    { }

    LogManager logManager;
};

TEST_F(LogManagerBaseTest, createLogContextShouldReturnContextWithRequestedId)
{
    const auto ctxId{"CTXT"};
    const auto ctxDescr{"Logger"};
    const auto ctxLogLevel{LogLevel::kVerbose};

    expectRegisterContext(ctxId, ctxDescr, ctxLogLevel);

    auto& logger = logManager.createLogContext(ctxId, ctxDescr, ctxLogLevel);
    verifyLoggerContextId(logger, ctxId);

    expectCleanupDltLib();
}

TEST_F(LogManagerBaseTest, shouldCreateLogContextWithIdAboveFourCharacters)
{
    const auto ctxId{"ABCDEFGHIJK"};
    const auto ctxDescr{"Logger with long id"};
    const auto ctxLogLevel{LogLevel::kDebug};

    expectRegisterContext(ctxId, ctxDescr, ctxLogLevel);

    auto& logger = logManager.createLogContext(ctxId, ctxDescr, ctxLogLevel);
    verifyLoggerContextId(logger, "ABCD");

    expectCleanupDltLib();
}

struct LogManagerCreateContextTest : LogManagerBaseTest
{
    LogManagerCreateContextTest()
    {
        expectCreateInternalLogger();
    }

    ~LogManagerCreateContextTest()
    {
        expectCleanupDltLib();
    }

    template <typename TExc>
    void expectRegisterContextThrows(const char* contextId, ara::log::LogLevel ctxtLogLevel, const TExc& exc)
    {
        EXPECT_CALL(
            dltMock, dlt_register_context_ll_ts(_, StrEq(contextId), _, static_cast<DltLogLevelType>(ctxtLogLevel), _))
            .WillOnce(Throw(exc));
    }
};

TEST_F(LogManagerCreateContextTest, shouldReturnContextXXXX_whenIdEqualToInternalContextId)
{
    const auto ctxLogLevel{LogLevel::kDebug};

    expectRegisterContext(mappedInternalCtxId, ctxLogLevel);

    auto& logger = logManager.createLogContext(internalCtxId, "Logger with reserved internal id", ctxLogLevel);
    verifyLoggerContextId(logger, mappedInternalCtxId);
}

TEST_F(LogManagerCreateContextTest, shouldNotCreateDuplicationWithSameContextId)
{
    const auto ctxId{"ABCD"};
    const auto ctxLogLevel{LogLevel::kDebug};
    const auto otherCtxtLogLevel{LogLevel::kError};

    expectRegisterContext(ctxId, ctxLogLevel);

    auto& logger = logManager.createLogContext(ctxId, "ABCD logger", ctxLogLevel);
    auto& otherLogger = logManager.createLogContext(ctxId, "ABCD logger duplicated", otherCtxtLogLevel);
    verifyLoggerContextId(otherLogger, ctxId);
    ASSERT_EQ(&logger, &otherLogger);
}

TEST_F(LogManagerCreateContextTest, shouldNotCreateDuplicationWithSameContextIdAboveFourCharactersLong)
{
    const auto ctxId{"ABCDEFGHIJKLMNOPQ"};
    const auto ctxLogLevel{LogLevel::kDebug};

    expectRegisterContext(ctxId, ctxLogLevel);

    auto& logger = logManager.createLogContext(ctxId, "Logger with long id", ctxLogLevel);
    auto& otherLogger = logManager.createLogContext(ctxId, "Logger with long id duplicated", ctxLogLevel);
    verifyLoggerContextId(otherLogger, "ABCD");
    ASSERT_EQ(&logger, &otherLogger);
}

TEST_F(LogManagerCreateContextTest, shouldNotCreateDuplication_whenIdEqualToInternalContextId)
{
    const auto ctxLogLevel{LogLevel::kDebug};

    expectRegisterContext(mappedInternalCtxId, ctxLogLevel);
    auto& logger = logManager.createLogContext(internalCtxId, "Logger with reserved internal id", ctxLogLevel);

    auto& otherLogger = logManager.createLogContext(internalCtxId, "Logger duplicated", ctxLogLevel);
    ASSERT_EQ(&logger, &otherLogger);
}

TEST_F(LogManagerCreateContextTest, shouldReturnInternalContext_whenSystemErrorExceptionThrown)
{
    const auto ctxId{"A"};
    const auto ctxLogLevel{LogLevel::kDebug};

    expectRegisterContextThrows(ctxId, ctxLogLevel, std::system_error{});

    auto& logger = logManager.createLogContext(ctxId, "Logger creation failure", ctxLogLevel);
    verifyLoggerContextId(logger, internalCtxId);
}

TEST_F(LogManagerCreateContextTest, shouldReturnInternalContext_whenBadAllocExceptionThrown)
{
    const auto ctxId{"AB"};
    const auto ctxLogLevel{LogLevel::kInfo};

    expectRegisterContextThrows(ctxId, ctxLogLevel, std::bad_alloc{});

    auto& logger = logManager.createLogContext(ctxId, "Logger creation failure", ctxLogLevel);
    verifyLoggerContextId(logger, internalCtxId);
}

TEST_F(LogManagerCreateContextTest, shouldReturnInternalContext_whenSomeExceptionThrown)
{
    const auto ctxId{"ABC"};
    const auto ctxLogLevel{LogLevel::kWarn};

    expectRegisterContextThrows(ctxId, ctxLogLevel, 42);

    auto& logger = logManager.createLogContext(ctxId, "Logger creation failure", ctxLogLevel);
    verifyLoggerContextId(logger, internalCtxId);
}

struct LogManagerDtorTest : LogManagerBaseTest
{
    LogManagerDtorTest()
    {
        expectCreateInternalLogger();
    }
};

TEST_F(LogManagerDtorTest, allRegisteredLogContextsShouldBeUnregistered)
{
    const auto ctxIdOne{"CTX1"};
    const auto ctxIdTwo{"CTX2"};
    const auto ctxIdThree{"CTX3"};
    const auto ctxLogLevel{LogLevel::kInfo};

    expectRegisterContext(ctxIdOne, ctxLogLevel);
    static_cast<void>(logManager.createLogContext(ctxIdOne, "Logger One", ctxLogLevel));

    expectRegisterContext(ctxIdTwo, ctxLogLevel);
    static_cast<void>(logManager.createLogContext(ctxIdTwo, "Logger Two", ctxLogLevel));

    expectRegisterContext(ctxIdThree, ctxLogLevel);
    static_cast<void>(logManager.createLogContext(ctxIdThree, "Logger Three", ctxLogLevel));

    expectRegisterContext(mappedInternalCtxId, ctxLogLevel);
    static_cast<void>(logManager.createLogContext(internalCtxId, "Logger with internal id", ctxLogLevel));

    ExpectationSet cleanupLoggers;
    const auto ctxIds = {internalCtxId, ctxIdOne, ctxIdTwo, ctxIdThree, mappedInternalCtxId};
    for (const auto ctxId : ctxIds) {
        cleanupLoggers
            += EXPECT_CALL(dltMock, dlt_unregister_context(CtxtIdEqual(ctxId))).WillOnce(Return(DLT_RETURN_OK));
    }
    EXPECT_CALL(dltMock, dlt_unregister_app()).After(cleanupLoggers);
}

struct FileInitFailureTest
    : LoggingBaseTest
    , WithParamInterface<ara::core::StringView>
{
    FileInitFailureTest()
    {
        EXPECT_CALL(dltMock, dlt_user_log_write_int32_attr(_, _, _, _)).WillRepeatedly(Return(DLT_RETURN_TRUE));
    }

    void expectInitDltLib() override
    {
        expectDltPrintWithAttributes();
        expectDltCheckLibVersion();
        expectDltInit();
        expectCreateInternalLogger();
        expectDltRegisterApp(appId, description);
        expectDltSetApplicationLimit(logLevel);
    }

    const char* const appId{"File"};
    const char* const description{"File init failure test app"};
    const LogLevel logLevel{LogLevel::kInfo};
    const LogMode logMode{LogMode::kFile};
};

INSTANTIATE_TEST_CASE_P(DirNotAccessible, FileInitFailureTest, Values("", "./non/existing/path"));

TEST_P(FileInitFailureTest, shouldInitializeDltWithoutFileInit)
{
    LogManager logManager;

    expectInitDltLib();
    logManager.initialize(appId, description, logLevel, logMode, GetParam());

    expectCleanupDltLib();
}
