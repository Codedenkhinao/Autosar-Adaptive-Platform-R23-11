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

#ifndef ARA_EXEC_INTERNAL_MODELLED_PROCESS_H_
#define ARA_EXEC_INTERNAL_MODELLED_PROCESS_H_

#include "ara/exec/internal/process.h"
#include "ara/exec/internal/posix_interface.h"

#include "ara/core/vector.h"

#include <set>

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief Takes over the task of communication with POSIX processes.
class ProcessCommunicator final
{
public:
    explicit ProcessCommunicator(std::set<std::shared_ptr<Process>>& executedProcesses,
        ara::core::Vector<int>& systemComponentsPids,
        std::shared_ptr<POSIXInterface> posix = std::make_shared<POSIXInterface>());

    /// @brief Checks if there are new reports from the ExecutionClients associated with the executed Processes and
    /// handles them.
    void ProcessExecutionStateReports();

    /// @brief Checks if there are new requests from the StateClients associated with the executed Processes.
    ///
    /// @returns Pairs of the StateClient message and issuing Process.
    ara::core::Vector<std::pair<PipeMessage, std::shared_ptr<Process>>> PollForStateClientRequests();

    /// @brief Poll Operating System for terminated child processes
    ///
    /// @return number of terminated child processes
    std::size_t CheckForTerminatedProcesses();

private:
    void CheckReportsFromProcesses();

    /// @brief All executed processes. The ExecutionManager instance has the ownership of the set.
    std::set<std::shared_ptr<Process>>& executedProcesses_;

    /// @brief POSIXInterface pointer to invoke system calls.
    std::shared_ptr<POSIXInterface> posix_;

    /// @brief The pids of the system component applications. EM instance has ownership of the vector.
    ara::core::Vector<int>& systemComponentsPids_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_MODELLED_PROCESS_H_
