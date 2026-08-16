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

#include "common/wrapped_diagnostic_manager_plugin_factory.h"
#include <dlfcn.h>
#include <string>
#include "ara/core/string.h"
#include "boost/property_tree/ptree.hpp"
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "common/exception/service_processor_not_found.h"
#include "common/exception/service_handler_not_found.h"
#include "common/exception/service_validation_not_found.h"

namespace ara
{
namespace diag
{
namespace common
{

// An allocator is necessary because we don't have the class definition
const auto kAllocatorSymbol = "GetDMPluginObject";
// A deallocator is necessary because new/delete may be overloaded in the shared object to do something different than
// default new/delete, and since new is called from there delete should also.
const auto kDeallocatorSymbol = "DeleteDMPluginObject";

// typedef of the allocator P2FUNC, to make the casting expressions less weird
typedef IDiagnosticManagerPluginFactory* (*AllocatorP2Func)(void);
// typedef of the deallocator P2FUNC
typedef void (*DellocatorP2Func)(IDiagnosticManagerPluginFactory*);

WrappedDiagnosticManagerPluginFactory::WrappedDiagnosticManagerPluginFactory(const boost::property_tree::ptree& config)
    : plugin_factories_(GetPluginFactories())
{
    PluginFactoryVector dyn_plugins = LoadDynamicPlugins(config);
    plugin_factories_.reserve(plugin_factories_.size() + dyn_plugins.size());
    plugin_factories_.insert(plugin_factories_.end(), dyn_plugins.begin(), dyn_plugins.end());
}

ServiceProcessor::Ptr WrappedDiagnosticManagerPluginFactory::CreateServiceProcessor(const uint8_t untyped_sid,
    const ara::core::String& class_name,
    const boost::property_tree::ptree& config,
    IDiagnosticManagerPluginFactory& root_factory)
{
    for (auto& factory_it : plugin_factories_) {
        auto service_processor = factory_it->CreateServiceProcessor(untyped_sid, class_name, config, root_factory);
        if (service_processor) {
            return service_processor;
        }
    }

    throw exception::ServiceProcessorNotFound(untyped_sid, class_name);
}

dcm::service::DidHandler::Ptr WrappedDiagnosticManagerPluginFactory::GetDidHandler(uint16_t did,
    const boost::property_tree::ptree& config)
{
    for (auto& factory_it : plugin_factories_) {
        dcm::service::DidHandler::Ptr did_handler{factory_it->GetDidHandler(did, config)};
        if (did_handler) {
            return did_handler;
        }
    }

    throw exception::ServiceHandlerNotFound(did, "DidHandler");
}

dcm::service::RoutineHandler::Ptr WrappedDiagnosticManagerPluginFactory::GetRoutineHandler(uint16_t routine_id,
    const boost::property_tree::ptree& config)
{
    for (auto& factory_it : plugin_factories_) {
        dcm::service::RoutineHandler::Ptr routine_handler{factory_it->GetRoutineHandler(routine_id, config)};
        if (routine_handler) {
            return routine_handler;
        }
    }

    throw exception::ServiceHandlerNotFound(routine_id, "RoutineHandler");
}

dcm::service::ServiceValidation::Ptr WrappedDiagnosticManagerPluginFactory::GetServiceValidation(
    const ara::core::String& class_name,
    const boost::property_tree::ptree& config)
{
    for (auto& factory_it : plugin_factories_) {
        dcm::service::ServiceValidation::Ptr manufacturer_validation_processor{
            factory_it->GetServiceValidation(class_name, config)};
        if (manufacturer_validation_processor) {
            return manufacturer_validation_processor;
        }
    }
    throw exception::ServiceValidationNotFound(class_name);
}

WrappedDiagnosticManagerPluginFactory::PluginFactoryVector WrappedDiagnosticManagerPluginFactory::LoadDynamicPlugins(
    const boost::property_tree::ptree& config)
{
    PluginFactoryVector returned;
    for (auto& item : config.get_child("Plugins")) {
        auto handle = dlopen(item.second.get<std::string>("path").c_str(), RTLD_LAZY);
        if (handle) {
            // Loaded successfully
            auto allocator = reinterpret_cast<AllocatorP2Func>(dlsym(handle, kAllocatorSymbol));
            auto deallocator = reinterpret_cast<DellocatorP2Func>(dlsym(handle, kDeallocatorSymbol));
            if (allocator && deallocator) {
                // allocator and deallocator found
                // create a deleter callable from a lambda expression
                auto dc = [=](IDiagnosticManagerPluginFactory* ptr) {
                    deallocator(ptr);
                    // this is necessary not to leak handles, also the dl library does not reopen
                    // an already opened library but increments an internal counter on the handle
                    // and returns the same handle, dlclose decrements that counter and if 0 unloads
                    // the library, so we get an identical behavior to shared pointers behavior for free
                    dlclose(handle);
                };
                // make a shared pointer of a new plugin object returned by the allocator function, and give it the
                // custom deleter
                IDiagnosticManagerPluginFactory::Ptr plugin_sp = IDiagnosticManagerPluginFactory::Ptr(allocator(), dc);
                returned.push_back(plugin_sp);
            }
        }
    }
    return returned;
}

} /* namespace common */
} /* namespace diag */
} /* namespace ara */
