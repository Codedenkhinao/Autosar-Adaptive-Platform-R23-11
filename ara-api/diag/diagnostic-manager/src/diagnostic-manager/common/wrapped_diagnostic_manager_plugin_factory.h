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

#ifndef SOURCE_COMMON_WRAPPED_DIAGNOSTIC_MANAGER_PLUGIN_FACTORY_H_
#define SOURCE_COMMON_WRAPPED_DIAGNOSTIC_MANAGER_PLUGIN_FACTORY_H_

#include "ara/core/string.h"

#include "ara/core/vector.h"

#include "boost/property_tree/ptree_fwd.hpp"
#include "common/i_diagnostic_manager_plugin_factory.h"

namespace ara
{
namespace diag
{
namespace common
{

/**
 * \brief An IDiagnosticManagerPluginFactory that does not create object instances on its own but inquires an internal
 * list of IDiagnosticManagerPluginFactory instances for the first instance that can create the requested object.
 */
class WrappedDiagnosticManagerPluginFactory : public IDiagnosticManagerPluginFactory
{
public:
    /**
     * \brief Type for a collection of IDiagnosticManagerPluginFactory instances.
     */
    using PluginFactoryVector = ara::core::Vector<IDiagnosticManagerPluginFactory::Ptr>;
    WrappedDiagnosticManagerPluginFactory() = delete;
    WrappedDiagnosticManagerPluginFactory(const WrappedDiagnosticManagerPluginFactory&) = delete;
    WrappedDiagnosticManagerPluginFactory& operator=(const WrappedDiagnosticManagerPluginFactory&) = delete;

    /**
     * \brief Constructor of WrappedDiagnosticManagerPluginFactory
     *
     * \param config config file used by the plugin.
     */
    explicit WrappedDiagnosticManagerPluginFactory(const boost::property_tree::ptree& config);
    virtual ~WrappedDiagnosticManagerPluginFactory() = default;

    /**
     * @copydoc IDiagnosticManagerPluginFactory::CreateServiceProcessor()
     *
     * \throws ServiceProcessorNotFound if no subordinate IDiagnosticManagerPluginFactory could produce a
     * service processor instance.
     */
    ara::diag::ServiceProcessor::Ptr CreateServiceProcessor(const uint8_t untyped_sid,
        const ara::core::String& class_name,
        const boost::property_tree::ptree& config,
        IDiagnosticManagerPluginFactory& root_factory) override;

    /**
     * @copydoc IDiagnosticManagerPluginFactory::GetDidHandler()
     *
     * \throws ServiceHandlerNotFound if no subordinate IDiagnosticManagerPluginFactory could produce a
     * DidHandler instance.
     */
    dcm::service::DidHandler::Ptr GetDidHandler(uint16_t did, const boost::property_tree::ptree& config) override;

    /**
     * @copydoc IDiagnosticManagerPluginFactory::GetRoutineHandler()
     *
     * \throws ServiceHandlerNotFound if no subordinate IDiagnosticManagerPluginFactory could produce a
     * RoutineHandler instance.
     */
    dcm::service::RoutineHandler::Ptr GetRoutineHandler(uint16_t routine_id,
        const boost::property_tree::ptree& config) override;

    /// @copydoc IDiagnosticManagerPluginFactory::GetServiceValidation()
    ///
    /// @throws ServiceValidationNotFound if no subordinate IDiagnosticManagerPluginFactory
    ///  could produce a ServiceValidation instance.
    dcm::service::ServiceValidation::Ptr GetServiceValidation(const ara::core::String& class_name,
        const boost::property_tree::ptree& config) override;

protected:
    /**
     * \brief Return a vector of DiagnosticManagerPluginFactory objects for all included plugins.
     *
     * The vector is recreated every time this function is called.
     * Note: This function is auto-generated by CMake.
     */
    static PluginFactoryVector GetPluginFactories();

    static PluginFactoryVector LoadDynamicPlugins(const boost::property_tree::ptree& config);
    /**
     * \brief The collection of all known IDiagnosticManagerPluginFactory instances.
     */
    PluginFactoryVector plugin_factories_;
};

} /* namespace common */
} /* namespace diag */
} /* namespace ara */

#endif /* SOURCE_COMMON_WRAPPED_DIAGNOSTIC_MANAGER_PLUGIN_FACTORY_H_ */
