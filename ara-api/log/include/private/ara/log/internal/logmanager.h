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

#ifndef LOGMANAGER_H
#define LOGMANAGER_H

#include "ara/core/string_view.h"
#include "ara/log/common.h"
#include <unordered_map>
#include <memory>
#include <mutex>

namespace ara
{
namespace log
{

class LogStream;
class Logger;

namespace internal
{

/**
 * Class holding the main logic of the logging API.
 * It handles the de-/registration of the application against the DLT back-end and is responsible
 * for the logger contexts object life time.
 */
class LogManager final
{
public:
    LogManager();

    /**
     * Sets the application ID, description, default log level and mode.
     * In case of an empty string for @param[in] appId, it will be set to "XXXX".
     *
     * @param[in] appId            The application ID of maximum four characters
     * @param[in] description      The application description
     * @param[in] logLevel         The default application reporting log level
     * @param[in] logMode          The application log mode
     * @param[in] directoryPath    The directory path for the file log mode
     *
     */
    void initialize(ara::core::StringView appId,
        ara::core::StringView description,
        LogLevel logLevel,
        LogMode logMode,
        ara::core::StringView directoryPath) noexcept;

    // Unregisters remaining log contexts and the application before shutting down.
    ~LogManager();

    // Disable copy and move operations
    LogManager(const LogManager&) = delete;
    LogManager(LogManager&&) = delete;
    LogManager& operator=(const LogManager&) = delete;
    LogManager& operator=(LogManager&&) = delete;

    /**
     * Creates a logger, representing a DLT context.
     *
     * Tracks internally all created contexts and cares for their deregistration.
     * It also checks whether requested ID isn't created yet, and if so it returns the already
     * available logger as reference.
     *
     * Implementation is multi-thread safe via serialization.
     *
     * @param[in] ctxId             The _up to four-character_ ID
     * @param[in] ctxDescription    Some description
     * @param[in] ctxDefLogLevel    The context's default log reporting level
     * @return                      Reference to the logger object
     */
    Logger& createLogContext(ara::core::StringView ctxId,
        ara::core::StringView ctxDescription,
        LogLevel ctxDefLogLevel) noexcept;

    struct Deleter
    {
        void operator()(Logger* ptr) const;
    };

    LogLevel getDefLogLevel() noexcept;

private:
    void disableNetworkByDevNullFileRedirection();

    Logger& getInternalLogger() noexcept;

    LogLevel InternalLogLevel;

    using LoggerPtr = std::unique_ptr<Logger, LogManager::Deleter>;

    LoggerPtr internalLogger_;
    std::unordered_map<std::string, LoggerPtr> logContexts_;

    std::mutex logContextsMutex_;
    std::once_flag initInternalLogger_;
};

}  // namespace internal
}  // namespace log
}  // namespace ara

#endif  // LOGMANAGER_H
