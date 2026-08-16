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

#ifndef SOURCE_COMMON_DIAGNOSTIC_MANAGER_H_
#define SOURCE_COMMON_DIAGNOSTIC_MANAGER_H_

#include <atomic>
#include <condition_variable>
#include <mutex>

#include "boost/property_tree/ptree.hpp"

#include "ara/log/logger.h"
#include "common/i_diagnostic_manager_plugin_factory.h"

namespace ara
{
namespace diag
{
namespace common
{

/**
 * \brief Base class for DEM and DCM, providing common lifecycle management methods.
 */
class DiagnosticManager
{
protected:
    /**
     * \brief Flag to indicate that this component was asked to terminate.
     */
    std::atomic_bool exit_requested_;

    /**
     * \brief contains the configuration data.
     */
    boost::property_tree::ptree config_;

    /**
     * \brief Mutex used for shutdown_condvar_.
     */
    std::mutex shutdown_mutex_;

    /**
     * \brief Condition Variable to notify the DiagnosticManager that a shutdown was requested.
     */
    std::condition_variable shutdown_condvar_;

public:
    /**
     * \brief Constructor of the DiagnosticManager.
     */
    DiagnosticManager(IDiagnosticManagerPluginFactory& plugin_factory, const boost::property_tree::ptree& config);

    /**
     * \brief Destructor of the DiagnosticManager.
     */
    virtual ~DiagnosticManager() = default;

    /**
     * \brief Entry point of the DiagnosticManager.
     *
     * Calls Initialize() and Run(), then waits until exit_requested_ == true && shutdown_condvar_ is signaled,
     * then calls Shutdown(). It is assumed that Main() will be used as the entry point of a new thread.
     */
    virtual void Main();

    /**
     * \brief Signal the DiagnosticManager that a shutdown was requested.
     *
     * Signals shutdown_condvar_ and sets exit_requested_ == true
     *
     */
    virtual void SignalShutdown();

    /**
     * \brief Perform initialization of the DiagnostigManager.
     */
    virtual void Initialize() = 0;

    /**
     * \brief Execute the workload of the DiagnostigManager.
     */
    virtual void Run() = 0;

    /**
     * \brief Shut the DiagnosticManager down.
     *
     * Ends all connections and waits for spawned threads to terminate.
     */
    virtual void Shutdown() = 0;

protected:
    /**
     * \brief Pointer to the PluginFactory to load Plugin Objects from.
     */
    IDiagnosticManagerPluginFactory& plugin_factory_;

    /*
     * \brief logging context instance
     */
    ara::log::Logger& log_;
};

} /* namespace common */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_COMMON_DIAGNOSTIC_MANAGER_H_
