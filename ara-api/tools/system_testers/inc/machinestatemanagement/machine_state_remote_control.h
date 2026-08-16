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

/// @brief Class to facilitate control of the machine state of a remote ECU.
/// @note Project: Adaptive Platform Test Applications
/// @ingroup MachineStateManagement

#ifndef INC_MACHINESTATEMANAGEMENT_MACHINESTATEREMOTECONTROL_H_
#define INC_MACHINESTATEMANAGEMENT_MACHINESTATEREMOTECONTROL_H_

#include <string>

#include "diag/diagnostic_tester.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace MACHINESTATEMANAGEMENT
{

/** Class to facilitate control of the machine state of a remote ECU.
 *
 * Usage:
 * - Pass IP address of the ECU on which you want to control the machine state to the constructor.
 * - Use SetMachineState() to request to change the machine state of the ECU.
 * - Use GetMachineState() to obtain the current machine state of the ECU.
 *
 */
class MachineStateRemoteControl
{
private:
    /** Class used for diagnostics communication with remote ECU */
    DIAGNOSTICS::DiagnosticTester diagTester;
    /** IP address of the ECU, on which we want to control the machine state. */
    std::string ecuIpAddress;

public:
    /** Constructor
     *
     * \param[in]   ecuIpAddressArg          IP address of the ECU, on which we want to control the machine state.
     */
    MachineStateRemoteControl(const std::string& ecuIpAddressArg);

    /** Request change of ECU machine state.
     *
     * \param[in]   requestedMachineState   Requested machine state.
     *
     * \return          boolean
     * \retval          TRUE:             successful
     * \retval          FALSE:            error occurred
     */
    bool SetMachineState(const std::string& requestedMachineState);

    /** Query current machine state of ECU.
     *
     * \param[out]  receivedMachineState   Machine state received from ECU.
     *
     * \return          boolean
     * \retval          TRUE:             successful
     * \retval          FALSE:            error occurred
     */
    bool GetMachineState(std::string* const receivedMachineState);
};

} /* namespace MACHINESTATEMANAGEMENT */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */

#endif /* INC_MACHINESTATEMANAGEMENT_MACHINESTATEREMOTECONTROL_H_ */
