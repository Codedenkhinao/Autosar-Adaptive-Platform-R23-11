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

#ifndef PLUGINS_DUMMYMIDDLEWARE_DUMMY_MIDDLEWARE_PLUGIN_FACTORY_H_
#define PLUGINS_DUMMYMIDDLEWARE_DUMMY_MIDDLEWARE_PLUGIN_FACTORY_H_

#include "ara/core/array.h"

#include "common/diagnostic_manager_plugin_factory_impl.h"
#include "example_application/calculator.h"

namespace ara
{
namespace diag
{
namespace plugins
{
namespace dummy_middleware
{

/**
 * \brief Plugin Factory for the DummyMiddleware plugin.
 *
 * This Factory provides CalculatorDidHandler instances and CalculatorRoutineHandler instances obtained via the stub
 * middleware.
 */
class DummyMiddlewarePluginFactory : public common::DiagnosticManagerPluginFactoryImpl
{
public:
    virtual ~DummyMiddlewarePluginFactory() = default;

    dcm::service::DidHandler::Ptr GetDidHandler(uint16_t did, const boost::property_tree::ptree& config) override;

    dcm::service::RoutineHandler::Ptr GetRoutineHandler(uint16_t routine_id,
        const boost::property_tree::ptree& config) override;

private:
    /**
     * \brief The example Calculator applications.
     *
     * Note that this is simply a container for test applications, while these applications must be built into the DCM.
     * TODO: This member must be removed once applications are running independently and can be accessed via the ARA
     * middleware.
     */
    ara::core::Array<example_application::Calculator, 1> example_applications_;
};

#ifdef PLUGIN_IS_SHARED
extern "C" common::IDiagnosticManagerPluginFactory* GetDMPluginObject(void);
extern "C" void DeleteDMPluginObject(common::IDiagnosticManagerPluginFactory* ptr);
#endif /* PLUGIN_IS_SHARED */

} /* namespace dummy_middleware */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */

#endif  // PLUGINS_DUMMYMIDDLEWARE_DUMMY_MIDDLEWARE_PLUGIN_FACTORY_H_
