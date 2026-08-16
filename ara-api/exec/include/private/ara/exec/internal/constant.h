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

#ifndef ARA_EXEC_INTERNAL_CONSTANT_H_
#define ARA_EXEC_INTERNAL_CONSTANT_H_

#include <cstdint>

namespace ara
{
namespace exec
{
namespace internal
{

/**
 * @brief kExecutionClientWriteFd defines a file descriptor that is used by
 *        Execution Client for sending messages to execution-manager
 *
 * @note Implementation detail
 */
extern const int kExecutionClientWriteFd;

/**
 * @brief kStateClientRequestWriteFd defines a file descriptor that is used by
 *        State Client for sending messages to execution-manager
 *
 * @note Implementation detail
 */
extern const int kStateClientRequestWriteFd;

/**
 * @brief kStateClientResponseReadFd defines a file descriptor that is used by
 *        State Client for receiving messages from execution-manager
 *
 * @note Implementation detail
 */
extern const int kStateClientResponseReadFd;

/**
 * @brief kStateClientIpcFilesPath - defines a path to directory for files for IPC
 *        communication between StateClient and ExecutionManager. The directory is
 *        not cleared on MachineFG states transitions.
 *
 * @note Implementation detail
 */
extern const char* kStateClientIpcFilesPath;

/**
 * @brief kExecutionClientReadFd defines a file descriptor that is used by
 *        Execution Client for receiving messages from execution-manager
 *
 * @note Implementation detail
 */
extern const int kExecutionClientReadFd;

extern const char* kMachineFunctionGroupName;

/// @brief State Management name for FunctionClusterAffiliation property.
extern const char* kStateManagementFunctionClusterAffiliation;

/// @brief Off state name for FunctionGroups
extern const char* kStateOff;

/// @brief File path to UCM's PROCESSES.json file.s
extern const char* ucmProcessesFilePath;

enum StateClientOperation : std::uint8_t
{
    kSetStateRequest = 1U,
    kSetStateResponse = 2U,
    kGetExecutionErrorRequest = 3U,
    kGetExecutionErrorResponse = 4U,
    kUpdateStateNotification = 5U,
    kRegisterForNotification = 6U,
    kUnregisterFromNotification = 7U,
    kUnknownResponse = 8U,
    kGetInitialMachineStateTransitionRequest = 9U,
    kGetInitialMachineStateTransitionResponse = 10U
};

enum ExecutionClientOperation : std::uint8_t
{
    kReportExecutionState = 1U,
    kReportExecutionStateReponse = 2U
};

constexpr int kInvalidFileDescriptor = -1;

constexpr auto kOutputDirectory = "/var/redirected";

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_CONSTANT_H_
