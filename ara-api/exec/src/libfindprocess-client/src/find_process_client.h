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

/// @file FindProcessClient provides a wrapper to access an instance of LookupData.

#ifndef ARA_EXEC_INTERNAL_FINDPROCESS_FIND_PROCESS_CLIENT_H_
#define ARA_EXEC_INTERNAL_FINDPROCESS_FIND_PROCESS_CLIENT_H_

#include "ara/exec/internal/findprocess/lookup_data.h"

#include <memory>
#include <mutex>

namespace ara
{
namespace exec
{
namespace internal
{
namespace findprocess
{

class FindProcessClient
{
public:
    /// @brief Construct a new FindProcessClient object.
    FindProcessClient() = default;

    /// @brief Perform the lookup for the given PID.
    ///
    /// @param pid PID
    /// @param log pointer to log if desired
    /// @returns If the lookup is not possible (e.g. error or no shared data
    /// access) an error code (ara::exec::FindProcessErrc) is returned. If
    /// the lookup is possible but no data is found for the given pid nullopt is
    /// returned. Otherwise  the lookup data is returned
    ///
    /// @note The function is thread safe
    ara::core::Result<ara::core::Optional<FindProcessResult>> FindProcess(const pid_t pid,
        ara::log::Logger* const log = nullptr);

private:
    FindProcessClient(const FindProcessClient&) = delete;
    FindProcessClient(FindProcessClient&&) = delete;

    FindProcessClient& operator=(const FindProcessClient&) = delete;
    FindProcessClient& operator=(FindProcessClient&&) = delete;

    std::mutex lock_;  ///< Lock to initialize data_
    std::unique_ptr<LookupData> data_;  ///< Pointer to Instance of LookupData to access the lookup
};

}  // namespace findprocess
}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_FINDPROCESS_FIND_PROCESS_CLIENT_H_
