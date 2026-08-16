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

#ifndef LIB_LIBDMCOMMON_INCLUDE_COMMON_DIAGNOSTIC_MANAGER_PLUGIN_FACTORY_IMPL_H_
#define LIB_LIBDMCOMMON_INCLUDE_COMMON_DIAGNOSTIC_MANAGER_PLUGIN_FACTORY_IMPL_H_

#include <memory>
#include "ara/core/string.h"

#include "common/i_diagnostic_manager_plugin_factory.h"
#include "dcm/service/processors/did_handler.h"
#include "dcm/service/processors/routine_handler.h"
#include "common/service_processor.h"
#include "dcm/service/i_service_validation.h"

namespace ara
{
namespace diag
{
namespace common
{

/**
 * \brief Default implementation that returns nullptr for every request.
 *
 * This class can be used for Plugins that must derive from IDiagnosticManagerPluginFactory but that do not want to
 * implement every single method.
 */
class DiagnosticManagerPluginFactoryImpl : public IDiagnosticManagerPluginFactory
{
public:
    virtual ~DiagnosticManagerPluginFactoryImpl() = default;

    /**
     * \brief Factory method for ServiceProcessorWithSid implementations.
     *
     * \param untyped_sid This parameter is ignored.
     * \param class_name This parameter is ignored.
     * \param config This parameter is ignored.
     * \param root_factory This parameter is ignored.
     *
     * \return An empty pointer.
     */
    ara::diag::ServiceProcessor::Ptr CreateServiceProcessor(const uint8_t untyped_sid,
        const ara::core::String& class_name,
        const boost::property_tree::ptree& config,
        IDiagnosticManagerPluginFactory& root_factory) override;

    /**
     * \brief Factory method for DidHandler instances used by ReadDid and WriteDid.
     *
     * \param did This parameter is ignored.
     * \param config This parameter is ignored.
     *
     * \return An empty pointer.
     */
    dcm::service::DidHandler::Ptr GetDidHandler(uint16_t did, const boost::property_tree::ptree& config) override;

    /**
     * \brief Factory method for RoutineHandler instances used by RoutineService.
     *
     * \param routine_id This parameter is ignored.
     * \param config This parameter is ignored.
     *
     * \return An empty pointer.
     */
    dcm::service::RoutineHandler::Ptr GetRoutineHandler(uint16_t routine_id,
        const boost::property_tree::ptree& config) override;

    /**
     * \brief Factory method for ServiceValidationProcessor.
     *
     * \param class_name This parameter is ignored.
     * \param config This parameter is ignored.
     *
     * \return An empty pointer.
     */
    dcm::service::ServiceValidation::Ptr GetServiceValidation(const ara::core::String& class_name,
        const boost::property_tree::ptree& config) override;
};

} /* namespace common */
} /* namespace diag */
} /* namespace ara */

#endif /* LIB_LIBDMCOMMON_INCLUDE_COMMON_DIAGNOSTIC_MANAGER_PLUGIN_FACTORY_IMPL_H_ */
