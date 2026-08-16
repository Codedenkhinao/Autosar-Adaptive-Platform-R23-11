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

#ifndef PLUGINS_DCMCALCULATORPLUGINTYPED_DCM_CALCULATOR_PLUGIN_TYPED_PLUGIN_FACTORY_H_
#define PLUGINS_DCMCALCULATORPLUGINTYPED_DCM_CALCULATOR_PLUGIN_TYPED_PLUGIN_FACTORY_H_

#include <memory>
#include <utility>

#include "ara/core/map.h"

#include "common/diagnostic_manager_plugin_factory_impl.h"

namespace ara
{
namespace diag
{
namespace plugins
{
namespace dcm_calculator_plugin_typed
{

typedef std::pair<uint16_t, uint16_t> CmwServiceHandle;
typedef std::pair<uint16_t, CmwServiceHandle> DidHandlerIdentifier;
typedef std::pair<uint16_t, CmwServiceHandle> RoutineHandlerIdentifier;

// Forward reference to pimpl
class DcmCalculatorPluginProxyCache;

/**
 * \brief Plugin Factory for the DcmCalculator Plugin.
 *
 * This Factory provides DidHandlers and RoutineHandlers that communicate via the BMW CMW Implementation.
 */
class DcmCalculatorPluginTypedPluginFactory : public common::DiagnosticManagerPluginFactoryImpl
{
public:
    DcmCalculatorPluginTypedPluginFactory();
    virtual ~DcmCalculatorPluginTypedPluginFactory();

    dcm::service::DidHandler::Ptr GetDidHandler(uint16_t did, const boost::property_tree::ptree& config) override;

    dcm::service::RoutineHandler::Ptr GetRoutineHandler(uint16_t routine_id,
        const boost::property_tree::ptree& config) override;

    dcm::service::ServiceValidation::Ptr GetServiceValidation(const ara::core::String& class_name,
        const boost::property_tree::ptree& config) override;

private:
    ara::core::Map<DidHandlerIdentifier, dcm::service::DidHandler::Ptr> did_handler_cache_;

    ara::core::Map<RoutineHandlerIdentifier, dcm::service::RoutineHandler::Ptr> routine_handler_cache_;

    std::unique_ptr<DcmCalculatorPluginProxyCache> m_pProxyCacheImpl;
};

#ifdef PLUGIN_IS_SHARED
extern "C" common::IDiagnosticManagerPluginFactory* GetDMPluginObject(void);
extern "C" void DeleteDMPluginObject(common::IDiagnosticManagerPluginFactory* ptr);
#endif /* PLUGIN_IS_SHARED */

} /* namespace dcm_calculator_plugin_typed */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */

#endif  // PLUGINS_DCMCALCULATORPLUGINTYPED_DCM_CALCULATOR_PLUGIN_TYPED_PLUGIN_FACTORY_H_
