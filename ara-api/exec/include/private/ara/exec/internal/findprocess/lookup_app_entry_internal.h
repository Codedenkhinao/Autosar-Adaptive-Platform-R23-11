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

/// @file LookupAppEntryInternal provides the underlying data structure for the
///       find process api which is stored in shared memory

#ifndef ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_APP_ENTRY_INTERNAL_H_
#define ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_APP_ENTRY_INTERNAL_H_

#include "lookup_app_entry.h"

#include "ara/core/string_view.h"

#include <sys/types.h>

namespace ara
{
namespace exec
{
namespace internal
{
namespace findprocess
{

/// @brief Structure containing the data for an application in shared memory.
///
/// @note The data structure may reside inside of shared memory. Therefore the
/// constructor is empty. To initialize use the Init function. The process
/// specifier is stored as an offset. The caller must provide the base address to
/// which the offset is added.
struct LookupAppEntryInternal
{
public:
    /// @brief Initialize the data.
    ///
    /// @param processSpecifierOffset Offset to store for the process specifier
    /// @param isPlatformapplication true, if platform application
    /// @param pid current pid
    void Init(std::size_t processSpecifierOffset,
        bool isPlatformapplication,
        pid_t pid = LookupAppEntry::kInvalidPid) noexcept;

    /// @brief Obtain the current pid
    ///
    /// @returns pid_t pid
    inline pid_t GetPID() const noexcept
    {
        return pid_;
    }

    /// @brief Check if the application is marked as platform application.
    ///
    /// @returns true, if platform application
    inline bool IsPlatformApplication() const noexcept
    {
        return isPlatformapplication_;
    }

    /// @brief Get the Process Specifier.
    ///
    /// @param basePtr Basepointer to which the stored offset is added
    /// @returns process specifier
    inline const ara::core::StringView::value_type* GetProcessSpecifier(const void* basePtr) const
    {
        return reinterpret_cast<const ara::core::StringView::value_type*>(
            (static_cast<const char*>(basePtr) + processSpecifierOffset_));
    }

    /// @brief Update the current pid.
    ///
    /// @param pid PID
    inline void SetPID(pid_t pid) noexcept
    {
        pid_ = pid;
    }

private:
    std::size_t processSpecifierOffset_;  ///< Offset in bytes for the process specifier.
                                          ///< To access the data the base address is
                                          ///< needed. This base address is not known
                                          ///< within this struct.
    bool isPlatformapplication_;  ///< true, if platform application
    pid_t pid_;  ///< Current pid of application or
                 ///< LookupAppEntry::processNotRunning if the
                 ///< application is not running.
};

}  // namespace findprocess
}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_FIND_PROCESS_LOOKUP_APP_ENTRY_INTERNAL_H_
