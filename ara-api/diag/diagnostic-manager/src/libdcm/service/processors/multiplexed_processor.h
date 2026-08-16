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

#ifndef SOURCE_DCM_SERVICE_PROCESSORS_MULTIPLEXED_PROCESSOR_H_
#define SOURCE_DCM_SERVICE_PROCESSORS_MULTIPLEXED_PROCESSOR_H_

#include "boost/property_tree/ptree.hpp"

#include "common/i_diagnostic_manager_plugin_factory.h"
#include "dcm/service/application_lookup_table.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

/**
 * \brief Definition of DID byte length
 */
static const uint8_t kDataIdentifierLength = 2;

/**
 * \brief Definition of routineIdentifier byte length
 */
static const uint8_t kRoutineIdentifierLength = 2;

/**
 * \brief Baseclass for ServiceHandlers that use a multiplexer value to identify the action to be performed.
 */
template <class HandlerClass>
class MultiplexedProcessor
{
public:
    virtual ~MultiplexedProcessor() = default;

protected:
    /**
     * \brief The application lookup table stores all registered applications.
     */
    ApplicationLookupTable<HandlerClass> lookup_table_;
};

/**
 * \brief Subclass for a MultiplexedProcessor containing DidHandler instances
 */
class MultiplexedDidProcessor : public MultiplexedProcessor<DidHandler>
{
public:
    /**
     * \brief Constructor that requests DidHandler instances from the given plugin_factory.
     *
     * \param plugin_factory The IDiagnosticManagerPluginFactory to request DidHandler instances from (calls
     * IDiagnosticManagerPluginFactory::GetDidHandler()).
     * \param config The configuration subtree for the requested DidHandler.
     */
    MultiplexedDidProcessor(common::IDiagnosticManagerPluginFactory& plugin_factory,
        const boost::property_tree::ptree& config)
    {
        for (auto& it : config.get_child("multiplexer")) {
            const auto multiplexer = it.second.get<uint16_t>("id");
            const auto handler = plugin_factory.GetDidHandler(multiplexer, it.second);
            if (handler) {
                lookup_table_.AddEntry(multiplexer, handler);
            }
        }
    }
};

/**
 * \brief Subclass for a MultiplexedProcessor containing RoutineHandler instances
 */
class MultiplexedRoutineProcessor : public MultiplexedProcessor<RoutineHandler>
{
public:
    /**
     * \brief Constructor that requests RoutineHandler instances from the given plugin_factory.
     *
     * \param plugin_factory The IDiagnosticManagerPluginFactory to request RoutineHandler instances from (calls
     * IDiagnosticManagerPluginFactory::GetRoutineHandler()).
     * \param config The configuration subtree for the requested RoutineHandler.
     */
    MultiplexedRoutineProcessor(common::IDiagnosticManagerPluginFactory& plugin_factory,
        const boost::property_tree::ptree& config)
    {
        for (auto& it : config.get_child("multiplexer")) {
            const auto multiplexer = it.second.get<uint16_t>("id");
            const auto handler = plugin_factory.GetRoutineHandler(multiplexer, it.second);
            if (handler) {
                lookup_table_.AddEntry(multiplexer, handler);
            }
        }
    }
};

} /* namespace service  */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_SERVICE_PROCESSORS_MULTIPLEXED_PROCESSOR_H_
