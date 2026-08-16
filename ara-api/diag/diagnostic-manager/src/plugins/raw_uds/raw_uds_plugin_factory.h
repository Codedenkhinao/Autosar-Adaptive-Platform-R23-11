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

#ifndef PLUGINS_RAWUDS_RAW_UDS_PLUGIN_FACTORY_H_
#define PLUGINS_RAWUDS_RAW_UDS_PLUGIN_FACTORY_H_

#include <utility>

#include "ara/core/map.h"

#include "common/diagnostic_manager_plugin_factory_impl.h"

namespace ara
{
namespace diag
{
namespace plugins
{
namespace raw_uds
{

typedef std::pair<uint16_t, uint16_t> CmwServiceHandle;
typedef std::pair<uint16_t, CmwServiceHandle> DidHandlerIdentifier;
typedef std::pair<uint16_t, CmwServiceHandle> RoutineHandlerIdentifier;
typedef std::pair<ara::core::String, uint16_t> ServiceValidationIdentifier;

/**
 * \brief Plugin Factory for the rawUDS plugin.
 *
 * This Factory provides service processors for rawUDS communication with adaptive applications via ara::com
 */
class RawUdsPluginFactory : public common::DiagnosticManagerPluginFactoryImpl
{
public:
    RawUdsPluginFactory();
    virtual ~RawUdsPluginFactory() = default;

    ara::diag::ServiceProcessor::Ptr CreateServiceProcessor(const uint8_t untyped_sid,
        const ara::core::String& class_name,
        const boost::property_tree::ptree& config,
        IDiagnosticManagerPluginFactory& root_factory) override;

    dcm::service::RoutineHandler::Ptr GetRoutineHandler(uint16_t routine_id,
        const boost::property_tree::ptree& config) override;

    dcm::service::DidHandler::Ptr GetDidHandler(uint16_t did, const boost::property_tree::ptree& config) override;

    dcm::service::ServiceValidation::Ptr GetServiceValidation(const ara::core::String& class_name,
        const boost::property_tree::ptree& config) override;

private:
    ara::core::Map<CmwServiceHandle, ara::diag::ServiceProcessor::Ptr> rawUDS_handler_cache_;
    ara::core::Map<RoutineHandlerIdentifier, dcm::service::RoutineHandler::Ptr> routine_handler_cache_;
    ara::core::Map<DidHandlerIdentifier, dcm::service::DidHandler::Ptr> did_handler_cache_;
    ara::core::Map<ServiceValidationIdentifier, dcm::service::ServiceValidation::Ptr> validation_handler_cache_;
};

#ifdef PLUGIN_IS_SHARED
extern "C" common::IDiagnosticManagerPluginFactory* GetDMPluginObject(void);
extern "C" void DeleteDMPluginObject(common::IDiagnosticManagerPluginFactory* ptr);
#endif /* PLUGIN_IS_SHARED */

} /* namespace raw_uds */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */

#endif  // PLUGINS_RAWUDS_RAW_UDS_PLUGIN_FACTORY_H_
