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

#include "ara/exec/internal/system_components.h"
#include "ara/exec/internal/logger.h"
#include "ara/exec/exec_error_domain.h"
#include "ara/exec/internal/redirect_process_output.h"
#include "ara/exec/internal/filesystem.h"

#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <thread>
#include <chrono>

namespace
{
const char* const kNetworkInitScriptPath = "usr/sbin/network_up";

const char* const kDltDaemonPath = "usr/bin/dlt-daemon";

const char* const kVSomeipDaemonPath = "usr/bin/routingmanagerd";

const char* const kWrSomeipDaemonPath = "usr/bin/someipDaemon";

const char* const kVSomeipFile = "tmp/vsomeip.lck";

const std::pair<ara::core::String, ara::core::String> kVSomeipEnvironmentVariable
    = std::make_pair("VSOMEIP_CONFIGURATION", "/etc/machine_artifacts/vsomeip.json");

const std::pair<ara::core::String, ara::core::String> kWrSomeipEnvironmentVariable
    = std::make_pair("WRSOMEIP_CONFIG_PATH", "/etc/wrsomeip.json");

ara::log::Logger& GetLogger() noexcept
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("EMSC", "EM System Components", ara::exec::internal::kLogLevel);
    return logger;
}

}  // namespace

namespace ara
{
namespace exec
{
namespace internal
{
SystemComponents::SystemComponents(const char* rootPath, std::shared_ptr<POSIXInterface> posixInterface)
    : rootPath_(rootPath)
    , posixInterface_(posixInterface)
{ }

ara::core::Result<void> SystemComponents::RunNetworkInitialization() noexcept
{
    ara::core::Result<void> result{};

    ara::core::String networkInitFilePath = rootPath_ + kNetworkInitScriptPath;
    if (Filesystem::FileExists(networkInitFilePath)) {
        GetLogger().LogInfo() << "Running network initialization script.";

        ara::core::Result<int> networkInitPidResult = StartProcess(networkInitFilePath.c_str(), {});

        if (!networkInitPidResult) {
            result.EmplaceError(networkInitPidResult.Error());
        } else {

            // check termination of the child process in the parent process.
            int status = 0;
            if (posixInterface_->waitpid(networkInitPidResult.Value(), &status, 0) > 0) {
                if (WIFEXITED(status) && !WEXITSTATUS(status)) {
                    GetLogger().LogInfo() << "Network initialization script terminated successfully.";
                } else {
                    GetLogger().LogError() << "Network initialization script exited unsuccessfully.";
                    result.EmplaceError(ExecErrc::kGeneralError);
                }
            } else {
                GetLogger().LogError() << "waitpid failed for network initialization script.";
                result.EmplaceError(ExecErrc::kGeneralError);
            }
        }

    } else {
        GetLogger().LogInfo() << "Could not find the network_up script under" << networkInitFilePath;
    }

    return result;
}

ara::core::Result<void> SystemComponents::StartDaemons() noexcept
{
    GetLogger().LogInfo() << "Starting the system component daemons.";

    ara::core::Result<void> result{};
    const ara::core::String dltDaemonFilePath = rootPath_ + kDltDaemonPath;
    if (Filesystem::FileExists(dltDaemonFilePath)) {
        ara::core::Result<int> dltPidResult = StartProcess(dltDaemonFilePath.c_str());
        if (dltPidResult) {
            listOfPids_.push_back(dltPidResult.Value());
            GetLogger().LogDebug() << "DltDaemon running with pid" << dltPidResult.Value();
        } else {
            result.EmplaceError(dltPidResult.Error());
            return result;
        }
    } else {
        GetLogger().LogInfo() << "No DLT daemon available under the specified path " << dltDaemonFilePath;
    }

    const ara::core::String vSomeipDaemonFilePath = rootPath_ + kVSomeipDaemonPath;
    const ara::core::String wrSomeipDaemonFilePath = rootPath_ + kWrSomeipDaemonPath;
    if (Filesystem::FileExists(wrSomeipDaemonFilePath)) {
        // wrsomeip daemon
        ara::core::Result<int> wrSomeIpDaemonPidResult
            = StartProcess(wrSomeipDaemonFilePath.c_str(), {kWrSomeipEnvironmentVariable});
        if (wrSomeIpDaemonPidResult) {
            listOfPids_.push_back(wrSomeIpDaemonPidResult.Value());
            GetLogger().LogDebug() << "wrsomeip daemon running with pid" << wrSomeIpDaemonPidResult.Value();
        } else {
            result.EmplaceError(wrSomeIpDaemonPidResult.Error());
        }
    } else if (Filesystem::FileExists(vSomeipDaemonFilePath)) {
        // vsomeip daemon
        ara::core::Result<int> vSomeIpDaemonPidResult
            = StartProcess(vSomeipDaemonFilePath.c_str(), {kVSomeipEnvironmentVariable});
        if (vSomeIpDaemonPidResult) {
            listOfPids_.push_back(vSomeIpDaemonPidResult.Value());
            GetLogger().LogDebug() << "vsomeip daemon running with pid" << vSomeIpDaemonPidResult.Value();

            int counter = 20;
            const ara::core::String kVsomeIpFileRoot = rootPath_ + kVSomeipFile;
            while (counter > 0) {
                if (Filesystem::FileExists(kVsomeIpFileRoot)) {
                    GetLogger().LogInfo() << "Found file" << kVsomeIpFileRoot << " and continuing with Startup.";
                    break;
                }
                --counter;
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        } else {
            result.EmplaceError(vSomeIpDaemonPidResult.Error());
        }
    } else {
        GetLogger().LogWarn() << "Failed to find a SomeIpDaemon.";
    }

    return result;
}

void SystemComponents::TerminateDaemons() noexcept
{
    GetLogger().LogInfo() << "Terminating system component applications.";

    auto it = listOfPids_.begin();
    while (it != listOfPids_.end()) {
        int terminateResult = posixInterface_->kill(*it, SIGTERM);
        if (terminateResult != 0) {
            GetLogger().LogInfo() << "Signal SIGTERM was ignored as the process does not exist anymore.";
            it = listOfPids_.erase(it);
        } else {
            GetLogger().LogInfo() << "Signal SIGTERM sent to process with pid" << *it;
            it++;
        }
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(250));

    while (true) {
        int status;
        int waitPid = posixInterface_->waitpid(-1, &status, WNOHANG);

        if (waitPid <= 0) {
            if (listOfPids_.size() > 0) {
                KillDaemons();
            }
            break;
        } else {
            auto iterator = std::find(listOfPids_.begin(), listOfPids_.end(), waitPid);
            if (iterator != listOfPids_.end()) {
                listOfPids_.erase(iterator);
            }
        }
    }

    GetLogger().LogInfo() << "System component applications terminated.";
}

ara::core::Vector<int> SystemComponents::GetSystemComponentPids() const noexcept
{
    return listOfPids_;
}

ara::core::Result<int> SystemComponents::StartProcess(const char* const path,
    const ara::core::Vector<std::pair<ara::core::String, ara::core::String>>& environmentVariables) noexcept
{
    ara::core::Result<int> result{0};
    GetLogger().LogInfo() << "Starting process" << path;
    const int pid = posixInterface_->fork();

    if (pid < 0) {
        GetLogger().LogFatal() << "Failed to start process" << path;
        result.EmplaceError(ExecErrc::kGeneralError);
    } else if (pid == 0) {
        // execute the child process.
        ara::core::Vector<const char*> args{path, nullptr};
        char* const* argList = const_cast<char* const*>(args.data());

        posixInterface_->clearenv();

        for (const auto& environmentVariable : environmentVariables) {
            posixInterface_->setenv(const_cast<char*>(environmentVariable.first.c_str()),
                const_cast<char*>(environmentVariable.second.c_str()),
                1);
        }

        // RedirectProcessOutput(Filesystem::ExtractFileName(ara::core::String(path)).c_str());

        posixInterface_->execv(path, argList);
    } else {
        // continue with execution of parent process.
        GetLogger().LogInfo() << "Forked system component process" << path;
        result.EmplaceValue(pid);
    }

    return result;
}

void SystemComponents::KillDaemons() noexcept
{
    GetLogger().LogInfo() << "Killing all running system component applications.";
    for (std::size_t i = 0; i < listOfPids_.size(); ++i) {
        posixInterface_->kill(listOfPids_[i], SIGKILL);
    }
    listOfPids_.clear();
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
