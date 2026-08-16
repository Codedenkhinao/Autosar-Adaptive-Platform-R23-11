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

#include "ara/log/internal/logmanager.h"
#include "ara/log/logger.h"
#include <sys/stat.h>
#include <dlt/dlt.h>
#include <tuple>

namespace ara
{
namespace log
{
namespace internal
{
using namespace ara::core;

namespace
{
const StringView internalCtxId{"INTM"};
const StringView mappedInternalCtxId{"XXXX"};

bool failed(DltReturnValue status) noexcept
{
    return status < DltReturnValue::DLT_RETURN_OK;
}

bool isAccessible(const String& dirPath) noexcept
{
    struct stat st
    { };
    return stat(dirPath.c_str(), &st) == 0 and S_ISDIR(st.st_mode) and access(dirPath.c_str(), (F_OK | W_OK)) == 0;
}
}  // namespace

LogManager::LogManager()
{
    logContexts_.clear();
}

/**
 * The table below summarizes behavior of logging for all possible combinations of log modes:
 * log mode                   file   console  network    correct?
 * -------------------------------------------------------------
 * kFile                       YES      NO      NO         YES
 * kRemote                      NO      NO     YES         YES
 * kConsole                     NO     YES      NO         YES
 * kFile | kConsole            YES     YES      NO         YES
 * kFile | kRemote             YES      NO      NO          NO
 * kConsole | kRemote           NO     YES     YES         YES
 * kConsole | kRemote | kFile  YES     YES      NO          NO
 *
 * Two combinations have incorrect behavior.
 * Due to limitations in Genivi Dlt library, logging to file and remote logging cannot be active at the same time.
 * Switching on file mode automatically disables network logging. kFile and kRemote modes cannot coexist.
 * This cannot be fixed without changes in Genivi Dlt library.
 * Unintentional remote logging for kConsole log mode is disabled by file output redirection to /dev/null.
 * Reference: AR-103422
 */
void LogManager::initialize(StringView appId,
    StringView description,
    LogLevel logLevel,
    LogMode logMode,
    StringView directoryPath) noexcept
{
    const String id{appId.data(), appId.size()};
    const String desc{description.data(), description.size()};
    const String path{directoryPath.data(), directoryPath.size()};

    dlt_print_with_attributes(true);

    auto status = dlt_check_library_version(_DLT_PACKAGE_MAJOR_VERSION, _DLT_PACKAGE_MINOR_VERSION);
    if (failed(status)) {
        getInternalLogger().LogError() << "DLT back-end version mismatch" << Arg(id, "appId")
                                       << Arg(_DLT_PACKAGE_MAJOR_VERSION, "DLT major version")
                                       << Arg(_DLT_PACKAGE_MINOR_VERSION, "DLT minor version")
                                       << Arg(to_integral(status), "status");
    }

    // First call dlt_init() explicitly. As of libdlt 2.18.6, we need to call this exact function for ensuring that the
    // environment variables such as DLT_LOG_MODE are being considered. That is not being done when only calling
    // dlt_init_file().
    // We need DLT_LOG_MODE because it is the only way to tell libdlt that we want console output on stderr instead of
    // stdout.
    status = dlt_init();
    if (failed(status)) {
        getInternalLogger().LogError() << "DLT back-end init failure" << Arg(id, "appId")
                                       << Arg(to_integral(status), "status");
    }

    if (logMode & LogMode::kFile) {
        if (path.empty() or not isAccessible(path)) {
            getInternalLogger().LogError() << "Path not accessible failure" << Arg(id, "appId") << Arg(path, "path")
                                           << Arg(to_integral(status), "status");
        } else {
            const String fileName{path + "/" + id + ".dlt"};
            status = dlt_init_file(fileName.c_str());
            if (failed(status)) {
                getInternalLogger().LogError() << "File init failure" << Arg(id, "appId") << Arg(fileName, "file name")
                                               << Arg(to_integral(status), "status");
            }
        }
    }

    if (logMode == LogMode::kConsole) {
        disableNetworkByDevNullFileRedirection();
    }

    status = dlt_register_app(id.c_str(), desc.c_str());
    if (failed(status)) {
        getInternalLogger().LogError() << "App registration failure" << Arg(id, "appId") << Arg(desc, "description")
                                       << Arg(to_integral(status), "status");
    }

    if (logMode & LogMode::kConsole) {
        status = dlt_enable_local_print();
        if (failed(status)) {
            getInternalLogger().LogWarn()
                << "Console output setup failure" << Arg(id, "appId") << Arg(to_integral(status), "status");
        } else {
            getInternalLogger().LogInfo() << "Console output enabled" << Arg(id, "appId");
        }
    }

    // set application wide default log level for all already registered contexts
    status = dlt_set_application_ll_ts_limit(static_cast<DltLogLevelType>(logLevel), DLT_TRACE_STATUS_OFF);

    if (failed(status)) {
        getInternalLogger().LogError() << "DLT back-end init finalization failure" << Arg(id, "appId")
                                       << Arg(to_integral(logLevel), "log level") << Arg(to_integral(status), "status");
    } else {
        getInternalLogger().LogInfo() << "DLT back-end init finished" << Arg(id, "appId") << Arg(desc, "description")
                                      << Arg(to_integral(logMode), "log mode")
                                      << Arg(to_integral(logLevel), "log level");
    }
    // save Log Level from ARXML (JSON)
    InternalLogLevel = logLevel;
}

LogManager::~LogManager()
{
    std::lock_guard<std::mutex> guard(logContextsMutex_);

    std::for_each(cbegin(logContexts_), cend(logContexts_), [](auto&& context) { context.second->deinitialize(); });

    if (internalLogger_) {
        internalLogger_->deinitialize();
    }

    (void)dlt_unregister_app();
}

Logger& LogManager::getInternalLogger() noexcept
{
    std::call_once(initInternalLogger_, [this]() {
        internalLogger_.reset(new Logger(internalCtxId, "logging API internal context", LogLevel::kVerbose));
    });
    return *internalLogger_;
}

Logger& LogManager::createLogContext(StringView ctxId, StringView ctxDescription, LogLevel ctxDefLogLevel) noexcept
{
    if (ctxId == internalCtxId) {
        getInternalLogger().LogWarn() << "Context id collision with internally reserved context"
                                      << Arg(ctxId, "contextId") << Arg(mappedInternalCtxId, "used contextId");
        ctxId = mappedInternalCtxId;
    }

    try {
        std::lock_guard<std::mutex> guard(logContextsMutex_);

        const std::string key{ctxId.data(), ctxId.size()};
        auto ctxIter = logContexts_.find(key);

        if (ctxIter == logContexts_.cend()) {
            LoggerPtr ctxPtr{new Logger(ctxId, ctxDescription, ctxDefLogLevel), Deleter()};
            std::tie(ctxIter, std::ignore) = logContexts_.emplace(key, std::move(ctxPtr));
        } else {
            getInternalLogger().LogDebug() << "Context id already registered" << Arg(ctxId, "contextId");
        }
        return *ctxIter->second.get();
    } catch (const std::system_error& e) {
        getInternalLogger().LogError() << "System error exception" << e.what() << e.code().value()
                                       << Arg(ctxId, "contextId");
    } catch (const std::bad_alloc& e) {
        getInternalLogger().LogError() << "Bad alloc exception" << e.what() << Arg(ctxId, "contextId");
    } catch (...) {
        getInternalLogger().LogError() << "Unexpected exception" << Arg(ctxId, "contextId");
    }

    // We don't want the application to break, so we return the internal context as emergency fallback
    getInternalLogger().LogError() << "Logging context creation failure" << Arg(ctxId, "contextId")
                                   << Arg(internalCtxId, "emergency fallback contextId");

    return getInternalLogger();
}

void LogManager::disableNetworkByDevNullFileRedirection()
{
    auto status = dlt_init_file("/dev/null");
    if (failed(status)) {
        getInternalLogger().LogError() << "Redirection to /dev/null failed";
    }
}

void LogManager::Deleter::operator()(Logger* ptr) const
{
    delete ptr;
}

LogLevel LogManager::getDefLogLevel() noexcept {
    return InternalLogLevel;
}

}  // namespace internal
}  // namespace log
}  // namespace ara
