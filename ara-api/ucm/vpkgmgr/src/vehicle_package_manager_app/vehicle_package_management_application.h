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

#ifndef ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_MANAGER_APPLICATION_H_
#define ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_MANAGER_APPLICATION_H_

#include <atomic>
#include "ara/log/logger.h"
#include "extraction/filesystem.h"
namespace ara
{
namespace log
{
class Logger;
}
namespace vucm
{
namespace skeleton
{
class VehiclePackageManagementSkeleton;
class VehicleDriverApplicationInterfaceSkeleton;
class VehicleStateManagerInterfaceSkeleton;
}  // namespace skeleton
namespace vpkgmgr
{

/// @brief This class represents
/// Vehicle Package Management Application

class VehiclePackageManagementApplication
{

public:
    explicit VehiclePackageManagementApplication(bool itmMode);
    /// @brief A method represents the lifecycle of adaptive application.
    /// Shall be called from main() function (return app.Execute())
    ///
    /// @return Execution status
    ///(could be used as a return value from main() function)
    int Execute();

private:
    /// @brief Performs at initialize step actions.
    /// Calls OnInitialize() which could be reimplemented bu specific application
    ///
    /// @return Initialize success status (Was it successful or not)
    bool Initialize();

    /// @brief A method to be executed at initialize step.
    /// Default implementation simply returns true and does nothing
    /// Could be reimplemented for the specific application (if needed)
    ///
    /// @return Initialize success status (Was it successful or not)
    bool OnInitialize();

    /// @brief A method to be executed at runtime.
    /// Shall be reimplemented for the specific application
    ///
    /// @uptrace{SWS_VUCM_01005, 8beee3890fc93c8934091fb3459238acbd3f9131}
    /// @uptrace{SWS_VUCM_01019}
    bool Run() const;

    /// @brief Performs actions that are required during app termination
    /// Calls OnTerminate() which could be reimplemented by specific app
    bool Terminate() const;

    /// @brief Close pipe ends for selfpipe.
    void CloseSelfPipe() const;

    /// @brief Report to Execution Manager that the App reached its running state
    void ReportRunningState() const;

    /// @brief Loop to keep providing the service until SIGTERM signal is received
    void WaitUntilTermination() const;

    /// @brief Pointer to Vehicle Package Management service skeleton
    std::unique_ptr<ara::vucm::skeleton::VehiclePackageManagementSkeleton> VpmServiceProvided_;

    /// @brief Pointer to Vehicle Package Management service skeleton
    std::unique_ptr<ara::vucm::skeleton::VehicleDriverApplicationInterfaceSkeleton> VdaServiceProvided_;

    /// @brief Pointer to Vehicle State Manager Interface service skeleton
    std::unique_ptr<ara::vucm::skeleton::VehicleStateManagerInterfaceSkeleton> VsmServiceProvided_;

    /// @brief File descriptors for pipe ends (used by self pipe trick)
    static int selfpipe[2];

    /// @brief Stores execution mode command line argument
    const bool itmMode_;

    /// @brief A reference to log, which is used to log app lifetime info
    log::Logger& log_ = ara::log::CreateLogger("APP", "Application", ara::log::LogLevel::kVerbose);

    // indexes for reading and writing ends of the pipe
    // it is better to use an enum, but CPP Guidelines forbids using unscoped enums
    // and scoped enums could not be used as array indexes directly

    /// @brief Index for reading end of the self pipe
    static constexpr int pipeReadingEnd = 0;

    /// @brief Index for writing end of the self pipe
    static constexpr int pipeWritingEnd = 1;

    /// @brief An atomic<bool> flag, which is used for exiting after SIGTERM caught
    static std::atomic_bool exit_requested_;

    /// @brief SIGTERM signal handler
    /// This function is used to handle SIGTERM signals.
    ///
    /// @param sig the signal, which is sent to application
    static void SigTermHandler(int sig);

    const ara::ucm::libs::Filesystem fs_;
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_MANAGER_APPLICATION_H_
