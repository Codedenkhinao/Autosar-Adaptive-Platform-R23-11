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

#include "ara/tsync/ptp/ptp.h"
#include "ara/tsync/ptp/ptp_config.h"
#include "ara/core/initialization.h"
#include "ara/core/string.h"
#include "ara/log/logger.h"
#include "ara/exec/execution_client.h"
#include "apd/manifestreader/manifest_reader.h"
#include <thread>
#include <chrono>
#include <string>
#include <memory>
#include <csignal>
#include <atomic>
#include <cstdlib>

using namespace ara::tsync::ptp;

namespace
{
// Atomic flag for exit after SIGTERM caught
std::atomic_bool continueExecution{true};

void SigTermHandler(int signal)
{
    if (signal == SIGTERM) {
        // Set atomic exit flag
        continueExecution = false;
    }
}

bool RegisterSigTermHandler()
{
    struct sigaction sa;
    sa.sa_handler = SigTermHandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    // Register signal handler
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        // Could not register a SIGTERM signal handler
        return false;
    }
    return true;
}

/// @uptrace{SWS_TS_01100}
/// @uptrace{SWS_TS_01000}
const struct PtpConfiguration ReadConfiguration()
{
    // Configure the TSYNC_PTP based on TSYNC_PTP_configuration.json provided by the Time Master app
    auto openTSyncInterfaceRes = apd::manifestreader::OpenManifest(std::getenv("TSYNC_APP_INTERFACE"));
    if (!openTSyncInterfaceRes)
        throw std::runtime_error("TSYNC_PTP Error: Unable to open time_synchronization_interface.json file");

    auto tsyncInterfaceManifest = std::move(openTSyncInterfaceRes).Value();

    auto interfaceType
        = tsyncInterfaceManifest->GetValue<ara::core::String>("timeSynchronizationInterface.interfaceType");
    auto instanceSpecifier
        = tsyncInterfaceManifest->GetValue<ara::core::String>("timeSynchronizationInterface.instanceSpecifier");
    auto networkInterface = tsyncInterfaceManifest->GetValue<ara::core::String>("ptpConfiguration.networkInterface");
    auto txPeriod = tsyncInterfaceManifest->GetValue<double>("ptpConfiguration.globalTimeTxPeriod");
    auto pDelay = tsyncInterfaceManifest->GetValue<double>("ptpConfiguration.globalTimePropagationDelay");
    auto msgFormat = tsyncInterfaceManifest->GetValue<bool>("ptpConfiguration.messageCompliance");
    auto hwTimestamping = tsyncInterfaceManifest->GetValue<bool>("ptpConfiguration.hardwareTimestamping");
    auto timeMeasurement = tsyncInterfaceManifest->GetValue<bool>("ptpConfiguration.precisionMeasurement");

    struct PtpConfiguration ptpConfig;
    ptpConfig.networkInterface = networkInterface.Value();
    ptpConfig.globalTimeTxPeriod = txPeriod.Value();
    ptpConfig.globalTimePropagationDelay = pDelay.Value();
    ptpConfig.messageCompliance = msgFormat.Value();  // Set to true always since only IEEE Format is supported
    ptpConfig.hardwareTimestamping = hwTimestamping.Value();  // Set to true only if the NIC supports HW timestamping
    ptpConfig.precisionMeasurement = timeMeasurement.Value();

    if (interfaceType.Value() == "SynchronizedTimeBaseProvider")
        ptpConfig.ptpMaster = true;
    else if (interfaceType.Value() == "SynchronizedTimeBaseConsumer")
        ptpConfig.ptpMaster = false;

    ptpConfig.instanceSpecifier = instanceSpecifier.Value();

    return ptpConfig;
}

}  // namespace

/// @brief ara_tsync_daemon main function
///
/// Transmits and Receives the PTP SYNC/FOLLOW_UP Messages with a Sync period = GlobalTimeTxPeriod
///
/// @uptrace{PRS_TS_00050}
/// @uptrace{PRS_TS_00016}
int main()
{
    if (!ara::core::Initialize()) {
        // No interaction with ARA is possible here since initialization failed
        return EXIT_FAILURE;
    }

    ara::exec::ExecutionClient execClient;
    execClient.ReportExecutionState(ara::exec::ExecutionState::kRunning);

    ara::log::Logger& tsyncDaemonLogger{
        ara::log::CreateLogger("TSD1", "ara_tsync_daemon Log Context 1", ara::log::LogLevel::kVerbose)};

    if (!RegisterSigTermHandler()) {
        tsyncDaemonLogger.LogError() << "Unable to register signal handler";
    }

    // Specify the required PTP configuration
    const struct PtpConfiguration tsyncDaemonConfig = ReadConfiguration();

    // Initialize
    PTP tsyncDaemon(tsyncDaemonConfig);

    // Begin PTP message transmission/reception
    while (continueExecution) {

        if (tsyncDaemonConfig.ptpMaster) {
            tsyncDaemonLogger.LogInfo() << "ara_tsync_daemon master is alive";
            // Send the SYNC and FOLLOW_UP messages periodically with a period = GlobalTimeTxPeriod
            tsyncDaemon.WritePtpSyncMessage();
            tsyncDaemon.WritePtpFollowUpMessage();

            std::this_thread::sleep_for(
                std::chrono::milliseconds(static_cast<int>(tsyncDaemonConfig.globalTimeTxPeriod * 1000)));
        } else {
            tsyncDaemonLogger.LogInfo() << "ara_tsync_daemon slave is alive";
            // Read the PTP message from the socket and store the computed clock offset
            // TODO: SYNC/FOLLOW_UP reception timeout handling
            tsyncDaemon.ReadPtpSyncMessage();
            tsyncDaemon.ReadPtpFollowUpMessage();

            // Read the ptp offset and correct the Time Slave's clock
            std::chrono::nanoseconds ptpClockOffset = tsyncDaemon.GetPtpClockOffset();
            tsyncDaemon.PtpBusSetGlobalTime(ptpClockOffset);
        }
    }

    tsyncDaemonLogger.LogInfo() << "ara_tsync_daemon has exited its main loop, about to terminate";

    if (!ara::core::Deinitialize()) {
        // No interaction with ARA is possible here since some ARA resources can be destroyed already
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
