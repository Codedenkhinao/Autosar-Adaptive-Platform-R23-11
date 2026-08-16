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

/// @file EmFindProcessWrapper provides a wrapper for the functionality
///       needed by the find process API in the execution manager

#ifndef ARA_EXEC_INTERNAL_FIND_PROCESS_EM_FIND_PROCESS_WRAPPER_H_
#define ARA_EXEC_INTERNAL_FIND_PROCESS_EM_FIND_PROCESS_WRAPPER_H_

#include "ara/exec/internal/executable.h"
#include "ara/exec/internal/process.h"
#include "ara/exec/internal/findprocess/lookup_app_entry.h"

#include "ara/core/optional.h"
#include "ara/core/instance_specifier.h"

#include <memory>

namespace ara
{
namespace exec
{
namespace internal
{
namespace findprocess
{
// Forward declaration
class LookupData;

/// @brief Wrapper class for LookupData to be used with EM.
class EmFindProcessWrapper
{
public:
    /// @brief Construct a new Em Find Process Wrapper object.
    EmFindProcessWrapper();

    /// @brief Destroy the Em Find Process Wrapper object.
    ~EmFindProcessWrapper();

    /// @brief Initializes the find_process lookup and updates
    ///        the process_specifier in the given startup
    ///        configurations.
    ///
    /// @param executables Executables
    /// @returns false on error
    bool Initialize(ara::core::Vector<Executable>& executables);

    /// @brief Updates the pid lookup for this process and sets its pid to the given value.
    ///
    /// @param process_specifier Process specifier
    /// @param pid                pid
    /// @returns                  true, on success
    static bool UpdateProcessPIDLookup(const ara::exec::ProcessSpecifier& process_specifier, const pid_t pid);

    /// @brief Updates the pid lookup. Sets all occurrences with given pid to terminated.
    ///
    /// @param logger Logger for output
    /// @param pid    pid to remove
    static void ResetProcessPIDLookup(const pid_t pid);

private:
    std::unique_ptr<LookupData> lookup_;  ///< Find Process Lookup
};

}  // namespace findprocess
}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_FIND_PROCESS_EM_FIND_PROCESS_WRAPPER_H_
