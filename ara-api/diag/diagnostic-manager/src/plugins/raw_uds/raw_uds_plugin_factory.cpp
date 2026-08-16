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

#include "raw_uds_plugin_factory.h"

#include <memory>
#include "ara/core/string.h"
#include <utility>

#include "boost/property_tree/ptree.hpp"

#include "common/service_processor.h"
#include "handler/raw_service_validation.h"
#include "ara/diag/dataidentifier_proxy.h"
#include "ara/diag/routineservice_proxy.h"
#include "dcm/service/processors/did_handler.h"
#include "handler/raw_routine_handler.h"
#include "handler/raw_rw_did_handler.h"
#include "handler/raw_uds_handler.h"
#include "uds/uds_services.h"

#ifdef HAS_VSOMEIP_BINDING
#    include "ara/com/internal/vsomeip/vsomeip_connection.h"
#endif  // HAS_VSOMEIP_BINDING

#ifdef HAS_WRSOMEIP_BINDING
#    include "ara/com/internal/wrsomeip/wrsomeip_connection.h"
#endif  // HAS_WRSOMEIP_BINDING

using ara::diag::uds::UdsServices;
using ara::diag::ServiceProcessor;

namespace ara
{
namespace diag
{
namespace plugins
{
namespace raw_uds
{

RawUdsPluginFactory::RawUdsPluginFactory()
{ }

ServiceProcessor::Ptr RawUdsPluginFactory::CreateServiceProcessor(const uint8_t /*untyped_sid*/,
    const ara::core::String& class_name,
    const boost::property_tree::ptree& config,
    IDiagnosticManagerPluginFactory& /*root_factory*/)
{
    ServiceProcessor::Ptr service_processor;

    if ("rawUdsServiceProcessor" == class_name) {
        CmwServiceHandle cmw_service_handle{
            config.get<uint16_t>("cmwServiceId"), config.get<uint16_t>("cmwServiceInstanceId")};

        auto rawUDS_handler_cache_it(rawUDS_handler_cache_.find(cmw_service_handle));
        if (rawUDS_handler_cache_it != rawUDS_handler_cache_.end()) {
            return rawUDS_handler_cache_it->second;
        }

        // TODO: check what value were actually expected here
        auto supported_sid = UdsServices::kUdsService_0x00;
        bool is_response_pending_handling_active = false;

        // On creation of RawUDSHandler, only the cmwServiceInstanceId is referenced, since cmwServiceId is
        // already encoded in underlying Proxy-class (see typed ProxyOwner).
        service_processor = std::make_shared<handler::RawUDSHandler>(
            cmw_service_handle.second, class_name, supported_sid, config, is_response_pending_handling_active);

        rawUDS_handler_cache_.insert({cmw_service_handle, service_processor});
    }
    // If no processor was loaded, return the empty service processor.
    return service_processor;
}

dcm::service::RoutineHandler::Ptr RawUdsPluginFactory::GetRoutineHandler(uint16_t routine_id,
    const boost::property_tree::ptree& config)
{
    CmwServiceHandle cmw_service_handle{
        config.get<uint16_t>("cmwServiceId"), config.get<uint16_t>("cmwServiceInstanceId")};
    RoutineHandlerIdentifier routine_handler_identifier{routine_id, cmw_service_handle};

    auto routine_handler_cache_it(routine_handler_cache_.find(routine_handler_identifier));
    if (routine_handler_cache_it != routine_handler_cache_.end()) {
        return routine_handler_cache_it->second;
    }

    dcm::service::RoutineHandler::Ptr result;

    if (cmw_service_handle.first == ara::diag::proxy::RoutineServiceProxy::service_id) {
        // On creation of RoutineHandler, only the cmwServiceInstanceId is referenced, since cmwServiceId is
        // already encoded in underlying Proxy-class (see typed ProxyOwner).
        result = std::make_shared<handler::RawRoutineHandler>(routine_id, cmw_service_handle.second);
        routine_handler_cache_.insert({routine_handler_identifier, result});
    }

    return result;
}

dcm::service::DidHandler::Ptr RawUdsPluginFactory::GetDidHandler(uint16_t did,
    const boost::property_tree::ptree& config)
{
    CmwServiceHandle cmw_service_handle{
        config.get<uint16_t>("cmwServiceId"), config.get<uint16_t>("cmwServiceInstanceId")};
    RoutineHandlerIdentifier did_handler_identifier{did, cmw_service_handle};

    auto did_handler_cache_it(did_handler_cache_.find(did_handler_identifier));
    if (did_handler_cache_it != did_handler_cache_.end()) {
        return did_handler_cache_it->second;
    }

    dcm::service::DidHandler::Ptr result;

    if (cmw_service_handle.first == ara::diag::proxy::DataIdentifierProxy::service_id) {
        // On creation of DidHandler, only the cmwServiceInstanceId is referenced, since cmwServiceId is
        // already encoded in underlying Proxy-class (see typed ProxyOwner).
        result = std::make_shared<handler::RawRWDidHandler>(did, cmw_service_handle.second);
        did_handler_cache_.insert({did_handler_identifier, result});
    }

    return result;
}

dcm::service::ServiceValidation::Ptr RawUdsPluginFactory::GetServiceValidation(const ara::core::String& class_name,
    const boost::property_tree::ptree& config)
{
    const auto cmw_service_instance_id = config.get<uint16_t>("cmwServiceInstanceId");
    ServiceValidationIdentifier identifier{class_name, cmw_service_instance_id};
    auto validation_handler_cache_it(validation_handler_cache_.find(identifier));
    if (validation_handler_cache_it != validation_handler_cache_.end()) {
        return validation_handler_cache_it->second;
    }

    dcm::service::ServiceValidation::Ptr result;

    if (class_name == "RawServiceValidation") {
        result = std::make_shared<handler::RawServiceValidation>(class_name, cmw_service_instance_id);
        validation_handler_cache_.insert({identifier, result});
    }

    return result;
}

#ifdef PLUGIN_IS_SHARED
common::IDiagnosticManagerPluginFactory* GetDMPluginObject(void)
{
    return new RawUdsPluginFactory();
}

void DeleteDMPluginObject(common::IDiagnosticManagerPluginFactory* ptr)
{
    delete ptr;
}
#endif /* PLUGIN_IS_SHARED */

}  // namespace raw_uds
}  // namespace plugins
}  // namespace diag
}  // namespace ara
