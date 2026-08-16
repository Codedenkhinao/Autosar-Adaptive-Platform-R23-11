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

/// @file LookupAppEntry provides the data structure which is given from the
///       outside of the find process api to initialize its internal data structures.

#ifndef ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_APP_ENTRY_H_
#define ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_APP_ENTRY_H_

#include "ara/exec/process_specifier.h"

#include "ara/core/string_view.h"

#include <sys/types.h>
#include <unistd.h>

namespace ara
{
namespace exec
{
namespace internal
{
namespace findprocess
{

/// @brief Class containing the data stored fo a single application.
class LookupAppEntry
{
public:
    static const pid_t kInvalidPid;  ///< Value of pid, if an application is not running

    LookupAppEntry() = delete;

    /// @brief Construct a new LookupAppEntry object.
    ///
    /// @param processSpecifier Process specifier
    /// @param isPlatformapplication True, if application marked as platform
    /// application
    /// @param pid PID of the process (if active) or kInvalidPid
    LookupAppEntry(ara::core::StringView processSpecifier, bool isPlatformapplication, pid_t pid = kInvalidPid)
        : processSpecifier_(processSpecifier)
        , isPlatformapplication_(isPlatformapplication)
        , pid_(pid)
    { }

    /// @brief Construct a new LookupAppEntry object.
    ///
    /// @param processSpecifier Process specifier
    /// @param isPlatformapplication True, if application marked as platform
    /// application
    /// @param pid PID of the process (if active) or kInvalidPid
    LookupAppEntry(const ara::exec::ProcessSpecifier& processSpecifier,
        bool isPlatformapplication,
        pid_t pid = kInvalidPid) noexcept
        : processSpecifier_(processSpecifier)
        , isPlatformapplication_(isPlatformapplication)
        , pid_(pid)
    { }

    /// @brief Get the current pid of the process.
    ///
    /// @returns PID or kInvalidPid
    inline pid_t GetPID() const noexcept
    {
        return pid_;
    }

    /// @brief Check if the application is running as platform application.
    ///
    /// @returns true if the application is marked as platform application
    inline bool IsPlatformApplication() const noexcept
    {
        return isPlatformapplication_;
    }

    /// @brief Get the Process Specifier.
    ///
    /// @returns Process specifier
    inline const ara::exec::ProcessSpecifier& GetProcessSpecifier() const noexcept
    {
        return processSpecifier_;
    }

private:
    ara::exec::ProcessSpecifier processSpecifier_;  ///< Process specifier
    bool isPlatformapplication_;  ///< true, if platform application
    pid_t pid_;  ///< Current pid of application or
                 ///< LookupAppEntry::kInvalidPid if the
                 ///< application is not running.
};

}  // namespace findprocess
}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_APP_ENTRY_H_
