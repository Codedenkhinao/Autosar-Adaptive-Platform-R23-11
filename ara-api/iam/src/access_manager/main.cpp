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

#include <thread>
#include <csignal>
#include <memory>
#include <utility>
#include <chrono>
#include <future>
#include "ara/exec/execution_client.h"
#include "ara/log/logger.h"
#include "ara/log/ifc/logging.h"
#include "ara/core/string.h"
#include "ara/iam/ifc/ipc/ipc_server_adapter_impl.h"
#include "access_manager.h"

// Stringify macro
#define xstr(a) str(a)
#define str(a) #a

namespace
{
volatile std::sig_atomic_t terminateRequested = 0;  ///< Variable to indicate that a termination has been requested
std::unique_ptr<ara::iam::internal::AccessManager> accessManager;  ///< Instance of the AccessManager
constexpr std::chrono::milliseconds kTerminateRequestedCheckTime(25);  ///< Time to check if a SIGTERM has been received
}  // namespace

/// @brief Signalhander which passes the signal to the static accessManager instance
///
/// @param sigNum Signal
static void sighandler(const int sigNum)
{
    if (SIGTERM == sigNum) {
        terminateRequested = 1;
    }
}

/// @brief Sets up the main objects needed by the Access Manager and starts its event loop
///
/// @returns 0 if the program terminated in an orderly fashion.
int main()
{
    // Initialize Logging
    ara::log::ifc::InitLogging("AMMX",
        "Access Manager main context",
        ara::log::LogLevel::kDebug,
        (ara::log::LogMode::kRemote | ara::log::LogMode::kConsole));

    auto& logger = ara::log::CreateLogger("AMMX", "AccessManager main context", ara::log::LogLevel::kInfo);

    // Execution client
    std::unique_ptr<ara::exec::ExecutionClient> execStateClient = std::make_unique<ara::exec::ExecutionClient>();

    // Init the ipc server Socket
    logger.LogInfo() << "Setting up IPC server";
    std::unique_ptr<ara::iam::ifc::ipc::IPCServerAdapterImpl> server
        = std::make_unique<ara::iam::ifc::ipc::IPCServerAdapterImpl>();
    if (!ara::iam::internal::AccessManager::InitServerAdapter(*server, logger)) {
        logger.LogError() << "Unable to init server adapter.";
        return 1;
    }

    // Load the grants
    logger.LogInfo() << "Loading grants";
    const char* baseFolder = xstr(APD_APP_INSTALL_PREFIX);
    std::unique_ptr<ara::iam::internal::GrantStorage> grant_storage
        = std::make_unique<ara::iam::internal::GrantStorage>();
    if (!ara::iam::internal::AccessManager::InitGrantStorage(*grant_storage, baseFolder, logger)) {
        logger.LogError() << "Unable to load grants from base folder" << baseFolder << ".";
        return 1;
    }
    grant_storage->LogAllGrants(logger);

    // Initialize access manager
    logger.LogInfo() << "Initializing the AccessManager";
    accessManager = std::make_unique<ara::iam::internal::AccessManager>(
        std::move(server), std::move(grant_storage), std::move(execStateClient));

    // Update the signalhandlers
    logger.LogInfo() << "Setting up signal handlers";
    struct sigaction act;
    memset(&act, 0, sizeof(act));
    act.sa_handler = sighandler;

    // Handler for SIGPIPE required. Otherwise a broken
    // pipe will lead to the termination of the application.
    if (SIG_ERR == signal(SIGPIPE, SIG_IGN)) {
        logger.LogError() << "Unable update signal handler (SIGPIPE).";
        return 1;
    }

    if (0 != sigaction(SIGTERM, &act, 0)) {
        logger.LogError() << "Unable update signal handler (SIGTERM).";
        return 1;
    }

    // Create a packaged_task running the main loop (RunEventLoop)
    // of the Access Manager get get the corresponding future
    // instance
    std::packaged_task<void()> taskRunEventLoop([] { accessManager->RunEventLoop(); });
    auto futureRunEventLoop = taskRunEventLoop.get_future();

    // Run taskRunEventLoop in a new thread.
    std::thread accessManagerEventLoopThread(std::move(taskRunEventLoop));

    // Get thread status using wait_for as before.
    while (true) {
        if (0 != terminateRequested) {
            // Termination has been requested
            // Redirect the termination request to
            // the Access Manager
            logger.LogInfo() << "Termination requested";
            accessManager->EndEventLoop();
            break;
        }

        // No termination has been requested.
        // Wait some time...
        const std::future_status status = futureRunEventLoop.wait_for(kTerminateRequestedCheckTime);

        // ... and check if the future is ready.
        if (std::future_status::ready == status) {
            break;
        }
    }

    // Wait for the Event Loop Thread of the Access Manager
    // to be finished
    logger.LogInfo() << "Joining threads to terminate";
    accessManagerEventLoopThread.join();

    return 0;
}
