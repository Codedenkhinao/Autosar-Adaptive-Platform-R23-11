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
#include "ara/log/ifc/logging.h"

using namespace ::testing;
using namespace ara::log;

namespace
{
constexpr char appId[]{"APP"};
constexpr char appDescr[]{"Test application with remote and console logging"};
}  // namespace

struct LoggingTest : LoggingBaseTest
{
    void expectInitDltLib() override
    {
        expectDltPrintWithAttributes();
        expectDltCheckLibVersion();
        expectDltInit();
        expectDltRegisterApp(appId, appDescr);
        expectDltEnableLocalPrint();
        expectCreateInternalLogger();
        expectDltSetApplicationLimit(logLevel);
    }

    const LogLevel logLevel{LogLevel::kVerbose};
    const LogMode appLogMode{LogMode::kRemote | LogMode::kConsole};
};

TEST_F(LoggingTest, shouldInitializeDltOnlyOnce)
{
    {
        InSequence seq;
        expectInitDltLib();
        ifc::InitLogging(appId, appDescr, logLevel, appLogMode);
    }
    ifc::InitLogging(appId, appDescr, logLevel, appLogMode);
    ifc::InitLogging("RPT", "Other attempt with new appId", LogLevel::kInfo, LogMode::kFile);
}

TEST_F(LoggingTest, loggerShouldBeCreatedWithWarnLogLevelByDefault)
{
    constexpr char ctxId[]{"CTX0"};
    constexpr auto expectedLogLevel{LogLevel::kWarn};

    expectRegisterContext(ctxId, expectedLogLevel);

    auto& logger = CreateLogger(ctxId, "Test context");

    EXPECT_FALSE(logger.IsEnabled(LogLevel::kVerbose));
    EXPECT_FALSE(logger.IsEnabled(LogLevel::kDebug));
    EXPECT_FALSE(logger.IsEnabled(LogLevel::kInfo));
    EXPECT_TRUE(logger.IsEnabled(LogLevel::kWarn));
    EXPECT_TRUE(logger.IsEnabled(LogLevel::kError));
    EXPECT_TRUE(logger.IsEnabled(LogLevel::kFatal));
}

TEST_F(LoggingTest, shouldCreateIndependentLoggers)
{
    constexpr char ctxId[]{"CTX1"};
    constexpr char otherCtxId[]{"CTX2"};

    constexpr char ctxDescr[]{"Test context"};
    constexpr char otherCtxDescr[]{"Other test context"};

    constexpr auto ctxLogLevel{LogLevel::kInfo};
    constexpr auto otherCtxLogLevel{LogLevel::kError};

    InSequence seq;
    expectRegisterContext(ctxId, ctxDescr, ctxLogLevel);
    expectRegisterContext(otherCtxId, otherCtxDescr, otherCtxLogLevel);

    auto& logger = CreateLogger(ctxId, ctxDescr, ctxLogLevel);
    auto& otherLogger = CreateLogger(otherCtxId, otherCtxDescr, otherCtxLogLevel);

    EXPECT_NE(&logger, &otherLogger);
    verifyLoggerContextId(logger, ctxId);
    verifyLoggerContextId(otherLogger, otherCtxId);
}
