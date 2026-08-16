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

#include "runtime_dm.h"

#include <csignal>

#include "boost/property_tree/json_parser.hpp"
#include "boost/property_tree/ptree.hpp"
#include "common/wrapped_diagnostic_manager_plugin_factory.h"
#include "dcm/diagnostic_communication_manager.h"
#include "dem/diagnostic_event_manager.h"
#include "dem/service_skeleton/clear_dtc_impl.h"
#include "dem/service_skeleton/diagnostic_event_impl.h"
#include "common/exception/errno_exception.h"

#ifdef HAS_VSOMEIP_BINDING
#    include "ara/com/internal/vsomeip/vsomeip_connection.h"
#endif  // HAS_VSOMEIP_BINDING

#ifdef HAS_WRSOMEIP_BINDING
#    include "ara/com/internal/wrsomeip/wrsomeip_connection.h"
#endif  // HAS_WRSOMEIP_BINDING

using ara::diag::common::WrappedDiagnosticManagerPluginFactory;
using ara::diag::exception::ErrnoException;
using ara::diag::dcm::DCM;
using ara::diag::dem::DEM;

#ifdef USE_ARA
#    include "ara/exec/execution_client.h"
#endif

namespace ara
{
namespace diag
{

static const char kPathToConfigFile[] = "etc/dm_config.json";

/**
 * \brief definition of count of DEM threads
 */
static const uint8_t kDemThreadCount = 1;

/**
 * \brief definition of count of DCM threads
 */
static const uint8_t kDcmThreadCount = 1;

RuntimeDM::RuntimeDM(const boost::property_tree::ptree& config)
    : plugin_factory_(std::make_unique<WrappedDiagnosticManagerPluginFactory>(config))
    , dem_(std::make_unique<DEM>(*plugin_factory_, config))
    , dcm_(std::make_unique<DCM>(*plugin_factory_, config))
{ }

void RuntimeDM::MakeInstance()
{
    std::unique_lock<std::mutex> instance_lock(instance_mutex_);
    if (instance_ != nullptr) {
        // Another thread was quicker, Instance already exists.
        return;
    }
    // load the configuration
    boost::property_tree::ptree config;
    boost::property_tree::read_json(kPathToConfigFile, config, std::locale());
    // create a new instance
    RuntimeDM::instance_ = std::unique_ptr<RuntimeDM>{new RuntimeDM{config}};

    // Verify whether signal handler was registered successfully. Otherwise, abort
    // the application with an error.
    if (SIG_ERR == signal(SIGTERM, Runtime::SignalHandler)) {
        throw ErrnoException(errno);
    }
}

RuntimeDM& RuntimeDM::GetInstance()
{
    if (instance_ == nullptr) {
        RuntimeDM::MakeInstance();
    }
    return *dynamic_cast<RuntimeDM*>(instance_.get());
}

void RuntimeDM::Initialize()
{
    if (!initialized_) {
        pthread_setname_np(pthread_self(), "DM Main");

        signal(SIGTERM, SignalHandler);
        initialized_ = true;
    }
}

void RuntimeDM::Run()
{
    // Start Threads for DEM and DCM
    threads_.reserve(kDemThreadCount + kDcmThreadCount);
    threads_.emplace_back(&ara::diag::dem::DEM::Main, static_cast<DEM*>(dem_.get()));
    pthread_setname_np(threads_[0].native_handle(), "DEM Main");
    threads_.emplace_back(&ara::diag::dcm::DCM::Main, static_cast<DCM*>(dcm_.get()));
    pthread_setname_np(threads_[1].native_handle(), "DCM Main");

#ifdef USE_ARA
    ara::exec::ExecutionClient exec_client;
    exec_client.ReportExecutionState(ara::exec::ExecutionState::kRunning);
#endif
}

void RuntimeDM::Shutdown()
{
    static_cast<DEM*>(dem_.get())->SignalShutdown();
    static_cast<DCM*>(dcm_.get())->SignalShutdown();

    for (std::thread& thread : threads_) {
        thread.join();
    }
}

}  // namespace diag
}  // namespace ara
