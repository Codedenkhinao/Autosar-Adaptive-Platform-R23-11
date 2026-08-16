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

#include "common/diagnostic_manager_plugin_factory_impl.h"

#include "ara/core/string.h"

#include "boost/property_tree/ptree.hpp"
#include "dcm/service/processors/did_handler.h"
#include "dcm/service/processors/routine_handler.h"
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;

namespace ara
{
namespace diag
{
namespace common
{

ServiceProcessor::Ptr DiagnosticManagerPluginFactoryImpl::CreateServiceProcessor(const uint8_t /*untyped_sid*/,
    const ara::core::String& /*class_name*/,
    const boost::property_tree::ptree& /*config*/,
    IDiagnosticManagerPluginFactory& /*root_factory*/)
{
    return ServiceProcessor::Ptr();
}

dcm::service::DidHandler::Ptr DiagnosticManagerPluginFactoryImpl::GetDidHandler(uint16_t /*did*/,
    const boost::property_tree::ptree& /*config*/)
{
    return dcm::service::DidHandler::Ptr();
}

dcm::service::RoutineHandler::Ptr DiagnosticManagerPluginFactoryImpl::GetRoutineHandler(uint16_t /*routine_id*/,
    const boost::property_tree::ptree& /*config*/)
{
    return dcm::service::RoutineHandler::Ptr();
}

dcm::service::ServiceValidation::Ptr DiagnosticManagerPluginFactoryImpl::GetServiceValidation(
    const ara::core::String& /*class_name*/,
    const boost::property_tree::ptree& /*config*/)
{
    return dcm::service::ServiceValidation::Ptr();
}

} /* namespace common */
} /* namespace diag */
} /* namespace ara */
