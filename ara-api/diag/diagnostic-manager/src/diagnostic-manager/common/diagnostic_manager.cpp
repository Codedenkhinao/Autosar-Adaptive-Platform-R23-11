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

#include "common/diagnostic_manager.h"

#include <csignal>

#include "boost/property_tree/ptree_fwd.hpp"

namespace ara
{
namespace diag
{
namespace common
{

using namespace ara::log;

DiagnosticManager::DiagnosticManager(IDiagnosticManagerPluginFactory& plugin_factory,
    const boost::property_tree::ptree& config)
    : exit_requested_(false)
    , config_(config)
    , plugin_factory_(plugin_factory)
    , log_(CreateLogger("DM", "DM context", LogLevel::kVerbose))
{ }

void DiagnosticManager::Main()
{
    sigset_t signals;
    sigfillset(&signals);
    pthread_sigmask(SIG_SETMASK, &signals, NULL);

    // Setup the modules
    Initialize();

    // Run, if we weren't asked to quit in the meantime
    if (!exit_requested_) {
        Run();
    } else {
        log_.LogInfo() << "Skipping Run()";
    }

    // Wait until a shutdown is signaled
    {
        std::unique_lock<std::mutex> shutdown_lock{shutdown_mutex_};
        while (!exit_requested_) {
            shutdown_condvar_.wait(shutdown_lock);
        }
    }

    // Perform the shutdown
    Shutdown();
}

void DiagnosticManager::SignalShutdown()
{
    std::unique_lock<std::mutex> shutdown_lock{shutdown_mutex_};
    log_.LogInfo() << "Causing SignalShutdown()";
    exit_requested_ = true;
    shutdown_condvar_.notify_all();
}

} /* namespace common */
} /* namespace diag */
} /* namespace ara */
