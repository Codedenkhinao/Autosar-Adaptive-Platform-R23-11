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
constexpr char appId[]{"APPL"};
constexpr char appDescr[]{"Init logging test"};
constexpr auto logLevel{LogLevel::kInfo};
constexpr auto appLogMode{LogMode::kRemote};

constexpr auto ctxLogLevel{LogLevel::kDebug};
constexpr auto otherCtxLogLevel{LogLevel::kError};
constexpr char ctxDescr[]{"Test context"};
}  // namespace

struct LoggingInitTest : LoggingBaseTest
{
    void expectInitDltLib() override
    {
        expectDltPrintWithAttributes();
        expectDltCheckLibVersion();
        expectDltInit();
        expectDltRegisterApp(appId, appDescr);
        expectDltSetApplicationLimit(logLevel);
        expectCreateInternalLogger();
    }
};

TEST_F(LoggingInitTest, shouldInitializeDltOnceWhenInitLoggingCalled)
{

    constexpr char kCtxId[]{"Ct2"};

    InSequence seq;
    expectInitDltLib();
    expectRegisterContext(kCtxId, otherCtxLogLevel);

    ifc::InitLogging(appId, appDescr, logLevel, appLogMode);
    static_cast<void>(CreateLogger(kCtxId, ctxDescr, otherCtxLogLevel));
}

TEST_F(LoggingInitTest, shouldNotInitializeDltOnCreateLogger)
{
    constexpr char ctxId[]{"Ctxt"};
    expectRegisterContext(ctxId, ctxLogLevel);

    static_cast<void>(CreateLogger(ctxId, ctxDescr, ctxLogLevel));
}

TEST_F(LoggingInitTest, shouldNotInitializeDltWhenCreateLoggerCalledRepeatedly)
{
    constexpr char ctxId[]{"Ctx1"};
    constexpr char otherCtxId[]{"Ctx2"};

    InSequence seq;
    expectRegisterContext(ctxId, ctxLogLevel);
    expectRegisterContext(otherCtxId, otherCtxLogLevel);

    static_cast<void>(CreateLogger(ctxId, ctxDescr, ctxLogLevel));
    static_cast<void>(CreateLogger(otherCtxId, ctxDescr, otherCtxLogLevel));
}
