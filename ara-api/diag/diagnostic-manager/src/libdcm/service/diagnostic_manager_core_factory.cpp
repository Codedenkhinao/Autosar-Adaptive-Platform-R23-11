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

#include "dcm/service/diagnostic_manager_core_factory.h"

#include <memory>
#include "ara/core/string.h"

#include "boost/property_tree/ptree.hpp"

#include "common/exception/service_processor_not_found.h"

#include "dcm/service/application_lookup_table.h"
#include "processors/all_processors.h"
#include "dcm/service/processors/did_handler.h"
#include "dcm/service/processors/routine_handler.h"
#include "common/service_processor.h"
#include "common/i_diagnostic_manager_plugin_factory.h"
using ara::diag::common::IDiagnosticManagerPluginFactory;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

ServiceProcessor::Ptr DiagnosticManagerCoreFactory::CreateServiceProcessor(const uint8_t /*untyped_sid*/,
    const ara::core::String& class_name,
    const boost::property_tree::ptree& config,
    IDiagnosticManagerPluginFactory& root_factory)
{
    ServiceProcessor::Ptr service_processor;

    // Attempt to load a service processor class
    if ("builtin_SessionControl" == class_name) {
        service_processor = std::make_shared<service::SessionControl>(config);
    } else if ("builtin_SecurityAccess" == class_name) {
        service_processor = std::make_shared<service::SecurityAccess>(config);
    } else if ("builtin_ReadDid" == class_name) {
        service_processor = std::make_shared<service::ReadDid>(root_factory, config);
    } else if ("builtin_WriteDid" == class_name) {
        service_processor = std::make_shared<service::WriteDid>(root_factory, config);
    } else if ("builtin_RoutineService" == class_name) {
        service_processor = std::make_shared<service::RoutineService>(root_factory, config);
    } else if ("builtin_TesterPresent" == class_name) {
        service_processor = std::make_shared<service::TesterPresent>(config);
    }

    // If no processor was loaded, return the empty service processor.
    return service_processor;
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
