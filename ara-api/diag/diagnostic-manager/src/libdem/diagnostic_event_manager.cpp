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

#include "dem/diagnostic_event_manager.h"
#include <iostream>
#include <memory>

#include "boost/property_tree/ptree.hpp"

#include "common/i_diagnostic_manager_plugin_factory.h"
using ara::diag::common::IDiagnosticManagerPluginFactory;
#include "dcm/diagnostic_communication_manager.h"
#include "dem/service_skeleton/clear_dtc_impl.h"

using namespace ara::log;

namespace ara
{
namespace diag
{
namespace dem
{

DEM::DEM(IDiagnosticManagerPluginFactory& plugin_factory, const boost::property_tree::ptree& config)
    : DiagnosticManager(plugin_factory, config)
    , dem_runtime_context_(config)
    , demDtcFilter_(dem_runtime_context_)
    , dem_dtc_manager_(dem_runtime_context_)
    , log_(CreateLogger("DEM", "DEM instance context", LogLevel::kVerbose))
{ }

void DEM::Initialize()
{
    log_.LogInfo() << "DEM initializing";

    dem_runtime_context_.OfferServices();
    dem_runtime_context_.InitProxies();
}

void DEM::Run()
{
    log_.LogInfo() << "DEM running";
}

void DEM::Shutdown()
{
    log_.LogInfo() << "DEM shutting down";
    dem_runtime_context_.StopOfferServices();
}

ClearDtcErrorCode DEM::ClearDTC(uint32_t groupOfDtc)
{
    return dem_dtc_manager_.ClearDTC(groupOfDtc);
}

ara::core::Vector<std::shared_ptr<event::DemDtc>> DEM::GetDTCsFilteredBy(uint8_t dtcStatusMask,
    uint8_t dtcStatusAvailabilityMask)
{
    return demDtcFilter_.GetDTCsFilteredBy(dtcStatusMask, dtcStatusAvailabilityMask);
}

const ara::core::Optional<std::shared_ptr<event::DemDtc>> DEM::GetDTCBy(uint32_t dtcValue)
{
    return demDtcFilter_.GetDTCBy(dtcValue);
}

} /* namespace dem */
} /* namespace diag */
} /* namespace ara */
