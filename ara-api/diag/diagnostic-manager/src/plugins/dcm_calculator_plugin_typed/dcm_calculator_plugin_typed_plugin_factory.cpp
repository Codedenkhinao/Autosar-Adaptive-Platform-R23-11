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

#include "dcm_calculator_plugin_typed_plugin_factory.h"

#include <memory>

#include "boost/property_tree/ptree.hpp"

#include "dcm/service/processors/did_handler.h"
#include "handler/dcm_calculator_read_did_handler_output.h"
#include "handler/dcm_calculator_routine_handler_add.h"
#include "handler/dcm_calculator_routine_handler_add_arg.h"
#include "handler/dcm_calculator_service_validation.h"
#include "handler/dcm_calculator_write_did_handler_input1.h"
#include "handler/dcm_calculator_write_did_handler_input2.h"

#include "common/proxy_owner.h"

#ifdef HAS_VSOMEIP_BINDING
#    include "ara/com/internal/vsomeip/vsomeip_connection.h"
#endif  // HAS_VSOMEIP_BINDING

#ifdef HAS_WRSOMEIP_BINDING
#    include "ara/com/internal/wrsomeip/wrsomeip_connection.h"
#endif  // HAS_WRSOMEIP_BINDING

namespace ara
{
namespace diag
{
namespace plugins
{
namespace dcm_calculator_plugin_typed
{

class DcmCalculatorPluginProxyCache
{
public:
    template <class ProxyInferfaceType>
    std::shared_ptr<ProxyOwner<ProxyInferfaceType>> GetProxyOwner(CmwServiceHandle cmw_service_handle)
    {
        std::shared_ptr<ProxyOwner<ProxyInferfaceType>> proxy;
        auto it(proxy_owner_cache_.find(cmw_service_handle));
        if (it != proxy_owner_cache_.end()) {
            // reuse cashed proxy
            proxy = std::dynamic_pointer_cast<ProxyOwner<ProxyInferfaceType>>(it->second);
        } else {
            // create new proxy with given ServiceInstanceId.
            proxy = std::make_shared<ProxyOwner<ProxyInferfaceType>>(cmw_service_handle.second);
            proxy_owner_cache_.insert({cmw_service_handle, proxy});
        }
        return proxy;
    }

private:
    ara::core::Map<CmwServiceHandle, std::shared_ptr<ProxyOwnerBase>> proxy_owner_cache_;
};

DcmCalculatorPluginTypedPluginFactory::DcmCalculatorPluginTypedPluginFactory()
    : did_handler_cache_()
    , routine_handler_cache_()
    , m_pProxyCacheImpl(std::make_unique<DcmCalculatorPluginProxyCache>())
{ }

DcmCalculatorPluginTypedPluginFactory::~DcmCalculatorPluginTypedPluginFactory() = default;

dcm::service::DidHandler::Ptr DcmCalculatorPluginTypedPluginFactory::GetDidHandler(uint16_t did,
    const boost::property_tree::ptree& config)
{
    CmwServiceHandle cmw_service_handle{
        config.get<uint16_t>("cmwServiceId"), config.get<uint16_t>("cmwServiceInstanceId")};
    DidHandlerIdentifier handler_identifier{did, cmw_service_handle};

    {
        auto did_handler_cache_it(did_handler_cache_.find(handler_identifier));
        if (did_handler_cache_it != did_handler_cache_.end()) {
            return did_handler_cache_it->second;
        }
    }

    dcm::service::DidHandler::Ptr result;

    switch (cmw_service_handle.first) {
    case ara::diag::example::proxy::InputValueInterfaceProxy::service_id:
        if (cmw_service_handle.second == 1402 && did == 1) {
            auto proxy = m_pProxyCacheImpl->GetProxyOwner<ara::diag::example::proxy::InputValueInterfaceProxy>(
                cmw_service_handle);
            result = std::make_shared<handler::DcmCalculatorWriteDidHandler_Input1>(did, std::move(proxy));
        } else if (cmw_service_handle.second == 1402 && did == 2) {
            auto proxy = m_pProxyCacheImpl->GetProxyOwner<ara::diag::example::proxy::InputValueInterfaceProxy>(
                cmw_service_handle);
            result = std::make_shared<handler::DcmCalculatorWriteDidHandler_Input2>(did, std::move(proxy));
        }
        break;
    case ara::diag::example::proxy::OutputValueInterfaceProxy::service_id:
        if (cmw_service_handle.second == 1402 && did == 3) {
            auto proxy = m_pProxyCacheImpl->GetProxyOwner<ara::diag::example::proxy::OutputValueInterfaceProxy>(
                cmw_service_handle);
            result = std::make_shared<handler::DcmCalculatorReadDidHandler_Output>(did, std::move(proxy));
        }
        break;
    }

    if (result) {
        did_handler_cache_.insert({handler_identifier, result});
    }

    return result;
}

dcm::service::RoutineHandler::Ptr DcmCalculatorPluginTypedPluginFactory::GetRoutineHandler(uint16_t routine_id,
    const boost::property_tree::ptree& config)
{
    CmwServiceHandle cmw_service_handle{
        config.get<uint16_t>("cmwServiceId"), config.get<uint16_t>("cmwServiceInstanceId")};
    RoutineHandlerIdentifier handler_identifier{routine_id, cmw_service_handle};

    auto routine_handler_cache_it(routine_handler_cache_.find(handler_identifier));
    if (routine_handler_cache_it != routine_handler_cache_.end()) {
        return routine_handler_cache_it->second;
    }

    dcm::service::RoutineHandler::Ptr result;

    switch (cmw_service_handle.first) {
    case ara::diag::example::proxy::AddInterfaceProxy::service_id:
        if (cmw_service_handle.second == 1402 && routine_id == 512) {
            auto proxy
                = m_pProxyCacheImpl->GetProxyOwner<ara::diag::example::proxy::AddInterfaceProxy>(cmw_service_handle);
            result = std::make_shared<handler::DcmCalculatorRoutineHandler_Add>(routine_id, std::move(proxy));
        }
        break;
    case ara::diag::example::proxy::Diag_AddArgInterfaceProxy::service_id:
        if (cmw_service_handle.second == 1401 && routine_id == 513) {
            auto proxy = m_pProxyCacheImpl->GetProxyOwner<ara::diag::example::proxy::Diag_AddArgInterfaceProxy>(
                cmw_service_handle);
            result = std::make_shared<handler::DcmCalculatorRoutineHandler_AddArg>(routine_id, std::move(proxy));
        }
        break;
    }

    if (result) {
        routine_handler_cache_.insert({handler_identifier, result});
    }

    return result;
}

dcm::service::ServiceValidation::Ptr DcmCalculatorPluginTypedPluginFactory::GetServiceValidation(
    const ara::core::String& class_name,
    const boost::property_tree::ptree& /*config*/)
{
    dcm::service::ServiceValidation::Ptr result = nullptr;
    if (class_name == "DcmCalculatorServiceValidation") {
        result = std::make_shared<processors::DcmCalculatorServiceValidation>(class_name);
    }

    return result;
}

#ifdef PLUGIN_IS_SHARED
common::IDiagnosticManagerPluginFactory* GetDMPluginObject(void)
{
    return new DcmCalculatorPluginTypedPluginFactory();
}

void DeleteDMPluginObject(common::IDiagnosticManagerPluginFactory* ptr)
{
    delete ptr;
}
#endif /* PLUGIN_IS_SHARED */

} /* namespace dcm_calculator_plugin_typed */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */
