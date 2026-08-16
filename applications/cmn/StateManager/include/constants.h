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

#ifndef APD_SM_CONSTANTS_H_
#define APD_SM_CONSTANTS_H_

#include "ara/log/logger.h"

namespace apd
{
namespace sm
{

constexpr ara::log::LogLevel kLogLevel = ara::log::LogLevel::kInfo;

// FunctionGroups
constexpr auto kMachineFG = "MachineFG";

// FunctionGroupStates
constexpr auto kStartup = "Startup";
constexpr auto kRestart = "Restart";
constexpr auto kShutdown = "Shutdown";
constexpr auto kVerify = "Verify";
constexpr auto kOff = "Off";
constexpr auto kUndefined = "Undefined";
constexpr auto kDefaultInitialState = kOff;
constexpr auto kSafeMachineFGState = "Parking";
constexpr auto kDriving = "Driving";
constexpr auto kRunning = "Running";

// Sleep time
constexpr std::chrono::milliseconds kSleepTime{10};

// Instance Specifier
const ara::core::InstanceSpecifier RSportSpecifier{"state_manager_exe/state_manager_app/RoutineService_PPort"};
const ara::core::InstanceSpecifier URportSpecifier{"state_manager_exe/state_manager_app/UpdateRequest_PPort"};
const ara::core::InstanceSpecifier TIportSpecifier{"state_manager_exe/state_manager_app/TriggerIn_PPort"};
const ara::core::InstanceSpecifier TOportSpecifier{"state_manager_exe/state_manager_app/TriggerOut_PPort"};

constexpr std::uint8_t kUndefinedMachineFGStatePrio = 0;
constexpr std::uint8_t kUndefinedFGStatePrio = 20;
constexpr std::uint8_t kUndefinedFGStateRetries = 2;
constexpr int kAdditionalAttempts = 0;
constexpr std::uint8_t kInitialStateTransitionRetries = 3;
constexpr std::uint8_t kDefaultRetryAttempts = 0;
constexpr std::size_t kFgNameIndex = 0;
constexpr std::size_t kFgStateIndex = 1;
constexpr std::size_t kExpectedLength = 2;  // FunctionGroup and FunctionGroupState

constexpr const char* kInputPipePath = "/tmp/smtool_client_to_server_pipe";
constexpr const char* kOutputPipePath = "/tmp/smtool_client_to_server_pipe";

constexpr mode_t kDefaultPipeMode = 0666;
constexpr int kPollTimeoutMs = -1;  // infinity

typedef unsigned long int nfds_t;
constexpr nfds_t kFileDescriptorsCount = 1u;

constexpr size_t kBufferSize = 100u;
const char kHandlerCall[] = "SupervisionFailed";
constexpr std::chrono::milliseconds kSleepStep(100);
constexpr auto kTimeOut = std::chrono::seconds(30);

// For Configuration
constexpr auto kMachineManifestPath = "/sysroot/etc/system/machine_manifest.json";
constexpr auto kCalibrationDataPath = "/sysroot/etc/system/calibration_data.json";

constexpr auto kDeactivatedFunctionGroupsKey = "deactivated_function_groups";
constexpr auto kMachineStatesKey = "states";

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_CONSTANTS_H_
