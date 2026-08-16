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

using namespace ::testing;
using namespace ara::log;
using LogManager = ara::log::internal::LogManager;

namespace
{

struct LogModeConsole
{
    static constexpr const char* appId{"Cons"};
    static constexpr const char* appDescr{"Console logging mode"};
    static constexpr const char* dirPath{""};
    static LogMode logMode()
    {
        return LogMode::kConsole;
    }
};

struct LogModeFile
{
    static constexpr const char* appId{"File"};
    static constexpr const char* appDescr{"File logging mode"};
    static constexpr const char* dirPath{"."};
    static LogMode logMode()
    {
        return LogMode::kFile;
    }
};

struct LogModeRemote
{
    static constexpr const char* appId{"Remo"};
    static constexpr const char* appDescr{"Remote logging mode"};
    static constexpr const char* dirPath{""};
    static LogMode logMode()
    {
        return LogMode::kRemote;
    }
};

struct LogModeConsoleFile
{
    static constexpr const char* appId{"CoFi"};
    static constexpr const char* appDescr{"Console and file logging mode"};
    static constexpr const char* dirPath{"."};
    static LogMode logMode()
    {
        return LogMode::kConsole | LogMode::kFile;
    }
};

struct LogModeConsoleRemote
{
    static constexpr const char* appId{"CoRe"};
    static constexpr const char* appDescr{"Console and remote logging mode"};
    static constexpr const char* dirPath{""};
    static LogMode logMode()
    {
        return LogMode::kConsole | LogMode::kRemote;
    }
};

struct LogModeFileRemote
{
    static constexpr const char* appId{"FiRe"};
    static constexpr const char* appDescr{"File and remote logging mode"};
    static constexpr const char* dirPath{"."};
    static LogMode logMode()
    {
        return LogMode::kFile | LogMode::kRemote;
    }
};

struct LogModeAll
{
    static constexpr const char* appId{"All"};
    static constexpr const char* appDescr{"All logging modes"};
    static constexpr const char* dirPath{"."};
    static LogMode logMode()
    {
        return LogMode::kFile | LogMode::kConsole | LogMode::kRemote;
    }
};

}  // namespace

template <typename LogModeTrait>
struct LoggingModeTest : LoggingBaseTest
{
    static constexpr const char* appId{LogModeTrait::appId};
    static constexpr const char* appDescr{LogModeTrait::appDescr};
    static constexpr const char* dirPath{LogModeTrait::dirPath};
    const LogMode logMode{LogModeTrait::logMode()};

    void expectInitDltLib() override
    {
        expectInit();
    }

    void expectInit();
    const LogLevel logLevel{LogLevel::kDebug};
};

template <>
void LoggingModeTest<LogModeConsole>::expectInit()
{
    expectDltPrintWithAttributes();
    expectDltCheckLibVersion();
    expectDltInit();
    expectDevNullFileRedirection();
    expectDltRegisterApp(appId, appDescr);
    expectDltEnableLocalPrint();
    expectCreateInternalLogger();
    expectDltSetApplicationLimit(logLevel);
}

template <>
void LoggingModeTest<LogModeFile>::expectInit()
{
    expectDltPrintWithAttributes();
    expectDltCheckLibVersion();
    expectDltInit();
    expectDltFileInit(appId, dirPath);
    expectDltRegisterApp(appId, appDescr);
    expectDltSetApplicationLimit(logLevel);
    expectCreateInternalLogger();
}

template <>
void LoggingModeTest<LogModeRemote>::expectInit()
{
    expectDltPrintWithAttributes();
    expectDltCheckLibVersion();
    expectDltInit();
    expectDltRegisterApp(appId, appDescr);
    expectDltSetApplicationLimit(logLevel);
    expectCreateInternalLogger();
}

template <>
void LoggingModeTest<LogModeConsoleFile>::expectInit()
{
    expectDltPrintWithAttributes();
    expectDltCheckLibVersion();
    expectDltInit();
    expectDltFileInit(appId, dirPath);
    expectDltRegisterApp(appId, appDescr);
    expectDltEnableLocalPrint();
    expectCreateInternalLogger();
    expectDltSetApplicationLimit(logLevel);
}

template <>
void LoggingModeTest<LogModeConsoleRemote>::expectInit()
{
    expectDltPrintWithAttributes();
    expectDltCheckLibVersion();
    expectDltInit();
    expectDltRegisterApp(appId, appDescr);
    expectDltEnableLocalPrint();
    expectCreateInternalLogger();
    expectDltSetApplicationLimit(logLevel);
}

template <>
void LoggingModeTest<LogModeFileRemote>::expectInit()
{
    expectDltPrintWithAttributes();
    expectDltCheckLibVersion();
    expectDltInit();
    expectDltFileInit(appId, dirPath);
    expectDltRegisterApp(appId, appDescr);
    expectDltSetApplicationLimit(logLevel);
    expectCreateInternalLogger();
}

template <>
void LoggingModeTest<LogModeAll>::expectInit()
{
    expectDltPrintWithAttributes();
    expectDltCheckLibVersion();
    expectDltInit();
    expectDltFileInit(appId, dirPath);
    expectDltRegisterApp(appId, appDescr);
    expectDltEnableLocalPrint();
    expectCreateInternalLogger();
    expectDltSetApplicationLimit(logLevel);
}

using TestTypes = Types<LogModeConsole,
    LogModeFile,
    LogModeRemote,
    LogModeConsoleFile,
    LogModeConsoleRemote,
    LogModeFileRemote,
    LogModeAll>;

TYPED_TEST_CASE(LoggingModeTest, TestTypes);

TYPED_TEST(LoggingModeTest, shouldBeInitialized)
{
    LogManager logManager;

    InSequence seq;
    this->expectInitDltLib();
    logManager.initialize(this->appId, this->appDescr, this->logLevel, this->logMode, this->dirPath);
    this->expectCleanupDltLib();
}
