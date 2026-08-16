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

/**
 * \file
 * \brief Main entry point of the diagnostic manager (that is dcm and dem functionality).
 */

#include "ara/log/logger.h"
#include "ara/log/ifc/logging.h"
#include "runtime_dm.h"

using namespace ara::log;

/**
 * \brief Main entry point of the diagnostic Manager.
 *
 * This function forwards all operation to the lifecycle methods of ara::diag::Runtime.
 */
int main()
{
    ifc::InitLogging("DIAG", "DiagnosticManager", LogLevel::kVerbose, LogMode::kConsole | LogMode::kRemote);
    auto& log = CreateLogger("MAIN", "MAIN context", LogLevel::kVerbose);

    log.LogInfo() << "Adaptive DiagnosticManager starting.";

    ara::diag::RuntimeDM& runtime(ara::diag::RuntimeDM::GetInstance());

    runtime.Initialize();
    runtime.Run();
    runtime.WaitUntilTermination();
    runtime.Shutdown();

    log.LogInfo() << "Adaptive DiagnosticManager exiting.";
    return (0);
}
