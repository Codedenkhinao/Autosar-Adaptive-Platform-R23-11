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

#include "ara/phm/local_supervision.h"

#include <fstream>
#include "ara/core/string.h"

namespace ara
{
namespace phm
{

namespace
{

/// @brief strips the path part of the string
/// @param path
/// @return the last entry of the path or an empty string if it could not be extracted
ara::core::String StripPathPart(const ara::core::String& path)
{
    const size_t found_index = path.find_last_of("/");
    if (found_index == std::string::npos) {
        return path;
    } else {
        return path.substr(found_index + 1);
    }
}

/// @brief Retrieve the process name of the process with pid pid from the OS
/// @param pid the pid of the process to be retrieved
/// @param logger a logger to allow the function to log errors
/// @return the process name if it can be retrieved. An empty string otherwise
ara::core::String GetProcessName(const ProcessId pid, ara::log::Logger& logger)
{
    const std::string processPath = "/proc/" + std::to_string(pid) + "/cmdline";
    std::ifstream processPathFs(processPath);
    if (processPathFs.is_open()) {
        std::string processFullName;
        processPathFs >> processFullName;  // name information from OS

        // strip the OS process name to get the process name from the path
        const ara::core::String runTimeProcessNameWithArguments = StripPathPart(processFullName);

        // the command line arguments are still part of this result. They are separated by 0-Bytes.
        // we are only interested in the process name which is the first value
        const size_t split = runTimeProcessNameWithArguments.find('\0');
        if (split != std::string::npos) {
            return runTimeProcessNameWithArguments.substr(0, split);
        } else {
            return runTimeProcessNameWithArguments;
        }
    } else {
        logger.LogError() << "Could not access OS process information at path: " << processPath;
        return "";
    }
}

bool ProcessNameIsAsModeledImpl(const InterfaceType& modeledProcessFullName,
    const ProcessId pid,
    ara::log::Logger& logger)
{
    // compare modeled process name from the Checkpoint to actual process name retrieved from OS

    const ara::core::String runTimeProcessName = GetProcessName(pid, logger);
    if (runTimeProcessName.empty()) {
        // could not retrieve process name from OS
        return false;
    }

    // modeled process name has to have the path part removed if it is present
    const ara::core::String modeledProcessName = StripPathPart(modeledProcessFullName);
    if (modeledProcessName.empty()) {
        // could not retrieve process name from modeled process string
        return false;
    }

    // Compare the two names. They have to be identical.
    if (modeledProcessName == runTimeProcessName) {
        return true;
    } else {
        logger.LogInfo() << "New invalid association between the reporting process and checkpoint: "
                         << "modeled: " << modeledProcessName << " retrieved process name for PID " << pid << " : "
                         << runTimeProcessName;
        return false;
    }
}

}  // namespace

bool LocalSupervision::ProcessNameIsAsModeled(const InterfaceType& modeledProcessFullName, const ProcessId pid)
{
    // save results to prevent recalculation for every request

    bool isAsModeled = false;
    // try to retrieve previous calculation
    auto associationItr = associatedProcesses_.find(std::make_pair(pid, modeledProcessFullName));
    if (associationItr != associatedProcesses_.end()) {
        isAsModeled = associationItr->second;
    } else {
        // calculate and save in map for future reuse
        isAsModeled = ProcessNameIsAsModeledImpl(modeledProcessFullName, pid, logger_);
        associatedProcesses_.emplace(std::make_pair(pid, modeledProcessFullName), isAsModeled);
    }

    if (!isAsModeled) {
        logger_.LogInfo() << "inValid association between the reporting process and checkpoint";
    }
    return isAsModeled;
}

}  // namespace phm
}  // namespace ara
