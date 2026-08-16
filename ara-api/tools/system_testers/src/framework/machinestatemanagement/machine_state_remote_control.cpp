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

/// @brief Implementation of class to facilitate control of the machine state of a remote ECU.
/// @note Project: Adaptive Platform Test Applications
/// @ingroup MachineStateManagement

#include "machinestatemanagement/machine_state_remote_control.h"

#include <string>

#include "tester_utils.h"

namespace
{
/** Routine ID of the RoutineService instance used for machine state management */
const uint16_t kRidMachineStateManagement = 0x0006u;
/** Offset before the request in RoutineService response. */
const int offSetToRequest = 4;
}  // namespace

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace MACHINESTATEMANAGEMENT
{

MachineStateRemoteControl::MachineStateRemoteControl(const std::string& ecuIpAddressArg)
    : ecuIpAddress(ecuIpAddressArg)
{ }

bool MachineStateRemoteControl::SetMachineState(const std::string& requestedMachineState)
{
    bool rv = false;
    std::vector<uint8_t> routineServiceResult;
    // Part of the UDS message after Sid, SubFunc and Rid, reserved for the machine state string.
    std::vector<uint8_t> request;

    if (false == diagTester.Connect(ecuIpAddress)) {
        T_UTILS_PRINT("Unable to connect diagnostic tester to " + ecuIpAddress);
    } else {
        request = std::vector<uint8_t>(requestedMachineState.begin(), requestedMachineState.end());

        if (false == diagTester.SessionControl(DIAGNOSTICS::SessionType::ExtendedDiagnostic)) {
            T_UTILS_PRINT("Request for extended diagnostic session failed.");
        } else {
            if (false
                == diagTester.RoutineService(DIAGNOSTICS::RoutineServiceSubFunction::StartRoutine,
                    kRidMachineStateManagement,
                    &request,
                    &routineServiceResult)) {
                T_UTILS_PRINT("Attempt to use service RoutineService ended with error.");
            } else {
                rv = true;
            }

            // back to default session before disconnect
            if (false == diagTester.SessionControl(DIAGNOSTICS::SessionType::Default)) {
                T_UTILS_PRINT("Request for default diagnostic session failed.");
            }
        }

        diagTester.Disconnect();
    }

    return rv;
}

bool MachineStateRemoteControl::GetMachineState(std::string* const receivedMachineState)
{
    bool rv = false;
    std::vector<uint8_t> routineServiceResult;
    // Part of the UDS message after Sid, SubFunc and Rid, left empty here.
    std::vector<uint8_t> request;

    if (nullptr == receivedMachineState) {
        T_UTILS_PRINT("Pointer for param[out] is a nullptr.");
    } else if (false == diagTester.Connect(ecuIpAddress)) {
        T_UTILS_PRINT("Unable to connect diagnostic tester to " + ecuIpAddress);
    } else {
        if (false == diagTester.SessionControl(DIAGNOSTICS::SessionType::ExtendedDiagnostic)) {
            T_UTILS_PRINT("Request for extended diagnostic session failed.");
        } else {
            if (false
                == diagTester.RoutineService(DIAGNOSTICS::RoutineServiceSubFunction::RequestRoutineResults,
                    kRidMachineStateManagement,
                    &request,
                    &routineServiceResult)) {
                T_UTILS_PRINT("Failed to use service RoutineService.");
            } else {
                rv = true;
            }

            // back to default session before disconnect
            if (false == diagTester.SessionControl(DIAGNOSTICS::SessionType::Default)) {
                T_UTILS_PRINT("Request for default diagnostic session failed.");
            }
        }

        diagTester.Disconnect();
        *receivedMachineState = std::string(routineServiceResult.begin() + offSetToRequest, routineServiceResult.end());
        T_UTILS_PRINT("Received current machine state: \"" + *receivedMachineState + "\".");
    }

    return rv;
}

} /* namespace MACHINESTATEMANAGEMENT */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */
