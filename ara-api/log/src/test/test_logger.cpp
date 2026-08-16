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
#include "ara/log/internal/logmanager.h"
#include "gtest/gtest.h"
#include "contextid_matcher.h"
#include "mocklib/dltmock.h"

using namespace ::testing;
using namespace ara::log;
using LogManager = ara::log::internal::LogManager;

namespace
{
static constexpr char ctxId[]{"CTX"};
static constexpr char ctxDescr[]{"test context"};
}  // namespace

struct LoggerTest : Test
{
    void SetUp() override
    {
        test::initDltMock(&dltMock);
    }
    void TearDown() override
    {
        test::cleanupDltMock();
    }
    void expectRegisterContextOk(LogLevel logLevel)
    {
        expectRegisterContext(logLevel, DLT_RETURN_OK);
    }
    void expectRegisterContextError(LogLevel logLevel)
    {
        expectRegisterContext(logLevel, DLT_RETURN_ERROR);
    }
    void expectSetResendTimeoutAtExit()
    {
        EXPECT_CALL(dltMock, dlt_set_resend_timeout_atexit(100));
    }
    void expectUnregisterContext()
    {
        EXPECT_CALL(dltMock, dlt_unregister_context(CtxtIdEqual(ctxId))).WillOnce(Return(DLT_RETURN_OK));
    }
    void expectRegisterContext(LogLevel logLevel, DltReturnValue status)
    {
        EXPECT_CALL(dltMock,
            dlt_register_context_ll_ts(
                NotNull(), StrEq(ctxId), StrEq(ctxDescr), static_cast<DltLogLevelType>(logLevel), DLT_TRACE_STATUS_OFF))
            .WillOnce(Return(status));
    }
    void resetLogManager()
    {
        EXPECT_CALL(dltMock, dlt_unregister_app());
        logManager.reset();
    }

    std::unique_ptr<LogManager> logManager{std::make_unique<LogManager>()};
    StrictMock<DltMock> dltMock;
};

TEST_F(LoggerTest, shouldUnregisterOnDesctructionWhenRegistrationOk)
{
    const auto logLevel = LogLevel::kOff;
    expectRegisterContextOk(logLevel);

    expectSetResendTimeoutAtExit();

    expectUnregisterContext();

    static_cast<void>(logManager->createLogContext(ctxId, ctxDescr, logLevel));
    resetLogManager();
}

TEST_F(LoggerTest, shouldNotUnregisterWhenRegistrationNotOk)
{
    const auto logLevel = LogLevel::kInfo;
    expectRegisterContextError(logLevel);

    expectSetResendTimeoutAtExit();

    EXPECT_CALL(dltMock, dlt_user_log_write_start(_, _, DLT_LOG_ERROR));
    static_cast<void>(logManager->createLogContext(ctxId, ctxDescr, logLevel));
    resetLogManager();
}

TEST_F(LoggerTest, withLevelShouldReturnNewLogStream)
{
    const auto logLevel = LogLevel::kVerbose;
    expectRegisterContextOk(logLevel);

    expectSetResendTimeoutAtExit();

    EXPECT_CALL(dltMock, dlt_user_log_write_start(_, _, _)).WillRepeatedly(Return(DLT_RETURN_TRUE));
    auto& logger = logManager->createLogContext(ctxId, ctxDescr, logLevel);

    expectUnregisterContext();
    {
        auto stream = logger.WithLevel(logLevel);

        EXPECT_CALL(dltMock, dlt_user_log_write_float64(_, 3.14)).WillOnce(Return(DLT_RETURN_TRUE));
        stream << 3.14;

        EXPECT_CALL(dltMock, dlt_user_log_write_finish(_));
    }
    resetLogManager();
}

struct LoggerParamTest : TestWithParam<LogLevel>
{
    void SetUp() override
    {
        test::initDltMock(&dltMock);
    }
    void TearDown() override
    {
        test::cleanupDltMock();
    }

    void expectDltUserLogWriteStart(LogLevel logLevel)
    {
        EXPECT_CALL(dltMock, dlt_user_log_write_start(NotNull(), NotNull(), static_cast<DltLogLevelType>(logLevel)))
            .WillOnce(Return(DLT_RETURN_TRUE));
    }

    LogManager logManager;
    NiceMock<DltMock> dltMock;
};

INSTANTIATE_TEST_CASE_P(AllLogLevelsExceptOff,
    LoggerParamTest,
    Values(LogLevel::kFatal, LogLevel::kError, LogLevel::kWarn, LogLevel::kInfo, LogLevel::kDebug, LogLevel::kVerbose));

TEST_P(LoggerParamTest, shouldNotBeEnabledForLogLevelOff)
{
    auto& logger = logManager.createLogContext(ctxId, ctxDescr, GetParam());

    EXPECT_FALSE(logger.IsEnabled(LogLevel::kOff));
}

TEST_P(LoggerParamTest, shouldBeEnabled)
{
    auto& logger = logManager.createLogContext(ctxId, ctxDescr, LogLevel::kVerbose);

    EXPECT_TRUE(logger.IsEnabled(GetParam()));
}

TEST_F(LoggerParamTest, shouldCreateLogStream)
{
    auto& logger = logManager.createLogContext(ctxId, ctxDescr, LogLevel::kVerbose);

    {
        expectDltUserLogWriteStart(LogLevel::kFatal);
        logger.LogFatal();
    }

    {
        expectDltUserLogWriteStart(LogLevel::kError);
        logger.LogError();
    }

    {
        expectDltUserLogWriteStart(LogLevel::kWarn);
        logger.LogWarn();
    }

    {
        expectDltUserLogWriteStart(LogLevel::kInfo);
        logger.LogInfo();
    }

    {
        expectDltUserLogWriteStart(LogLevel::kDebug);
        logger.LogDebug();
    }

    {
        expectDltUserLogWriteStart(LogLevel::kVerbose);
        logger.LogVerbose();
    }
}

TEST_F(LoggerParamTest, shouldCreateLogStreamWhenLogLevelMatches)
{
    auto& logger = logManager.createLogContext(ctxId, ctxDescr, LogLevel::kWarn);

    {
        expectDltUserLogWriteStart(LogLevel::kFatal);
        logger.LogFatal();
    }

    {
        expectDltUserLogWriteStart(LogLevel::kError);
        logger.LogError();
    }

    {
        expectDltUserLogWriteStart(LogLevel::kWarn);
        logger.LogWarn();
    }

    logger.LogInfo();
    logger.LogDebug();
    logger.LogVerbose();
}

namespace
{
struct ClienStateParams
{
    int inputLogState;
    ClientState expectedClientState;
};
}  // namespace

struct ClientStateTest
    : LoggerTest
    , WithParamInterface<ClienStateParams>
{ };

INSTANTIATE_TEST_CASE_P(ClientStateTest,
    ClientStateTest,
    Values(ClienStateParams{-1, ClientState::kUnknown},
        ClienStateParams{0, ClientState::kNotConnected},
        ClienStateParams{1, ClientState::kConnected},
        ClienStateParams{3, static_cast<ClientState>(3)}));

TEST_P(ClientStateTest, remoteClientStateShouldReturnExpectedValue)
{
    EXPECT_CALL(dltMock, dlt_get_log_state()).WillOnce(Return(GetParam().inputLogState));
    EXPECT_EQ(GetParam().expectedClientState, remoteClientState());
}
