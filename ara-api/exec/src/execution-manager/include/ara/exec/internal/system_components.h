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

#include "ara/exec/internal/posix_interface.h"

#include "ara/core/vector.h"
#include "ara/core/result.h"
#include "ara/core/string.h"

namespace ara
{
namespace exec
{
namespace internal
{
/// @brief Class to cover the execution of system components such as dlt-daemon or someip daemon.
class SystemComponents final
{
public:
    /// @brief Constructor.
    /// @param[in] rootPath The root path of EM.
    /// @param[in] posixInterface A PosixInterface to abstract system calls.
    explicit SystemComponents(const char* rootPath,
        std::shared_ptr<POSIXInterface> posixInterface = std::make_shared<POSIXInterface>());

    /// @brief Deleted Copy Constructor.
    SystemComponents(const SystemComponents&) = delete;

    /// @brief Deleted copy assignment operator.
    SystemComponents& operator=(const SystemComponents&) = delete;

    /// @brief Deleted Move Constructor.
    SystemComponents(SystemComponents&&) = delete;

    /// @brief Deleted move assignment operator.
    SystemComponents& operator=(SystemComponents&&) = delete;

    /// @brief Default destructor.
    ~SystemComponents() noexcept = default;

    /// @brief Execute the network_init script and wait until it has finished.
    /// @return Empty Result.
    ara::core::Result<void> RunNetworkInitialization() noexcept;

    /// @brief Start the system component daemons.
    /// @return Empty Result.
    ara::core::Result<void> StartDaemons() noexcept;

    /// @brief Terminate the system component daemons.
    void TerminateDaemons() noexcept;

    /// @brief Obtain the list of pids of the system component apps.
    /// @return List of all pids.
    ara::core::Vector<int> GetSystemComponentPids() const noexcept;

private:
    /// @brief Start an executable located under path.
    /// @param path The path where the executable is located.
    /// @param environmentVariables List of environment variables to be set at process start.
    /// @return Result with the pid of the process.
    ara::core::Result<int> StartProcess(const char* const path,
        const ara::core::Vector<std::pair<ara::core::String, ara::core::String>>& environmentVariables = {}) noexcept;

    /// @brief Kill the running daemon processes.
    void KillDaemons() noexcept;

    /// @brief List of pids of the system component daemons.
    ara::core::Vector<int> listOfPids_;

    /// @brief root path of EM.
    ara::core::String rootPath_;

    /// @brief Shared pointer of Posix Interface to abstract system calls.
    std::shared_ptr<POSIXInterface> posixInterface_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara
