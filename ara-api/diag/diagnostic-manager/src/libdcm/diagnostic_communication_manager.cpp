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

#include "dcm/diagnostic_communication_manager.h"

#include <iostream>
#include <memory>
#include <string>
#include <thread>

#include "boost/property_tree/ptree.hpp"

#include "ara/log/logger.h"
#include "common/exception/service_processor_not_found.h"
#include "common/i_diagnostic_manager_plugin_factory.h"
using ara::diag::common::IDiagnosticManagerPluginFactory;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "connection/do_ip_handler.h"
#include "dcm/conversation/conversation_manager.h"
#include "dcm/service/service_dispatch_table.h"
#include "service/processors/0x22_read_did.h"
#include "dcm/service_skeleton/diagnostic_status_impl.h"
#include "runtime_dm.h"
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;

using namespace ara::log;

namespace ara
{
namespace diag
{
namespace dcm
{

DCM::DCM(IDiagnosticManagerPluginFactory& plugin_factory, const boost::property_tree::ptree& config)
    : DiagnosticManager(plugin_factory, config)
    , conversation_manager_(std::make_shared<conversation::ConversationManager>(config.get_child("Conversation")))
    , log_(CreateLogger("DCM", "DCM instance context", LogLevel::kVerbose))
{ }

void DCM::Initialize()
{
    log_.LogInfo() << "DCM initializing";

    // Setup Service Dispatch table
    service::ServiceDispatchTable& service_dispatch_table(conversation_manager_->GetServiceDispatchTable());

    for (auto& item : config_.get_child("ServiceProcessors")) {
        const auto sid = static_cast<UdsServices>(item.second.get<uint8_t>("SID"));
        const auto class_name = item.second.get<std::string>("class");
        service_dispatch_table.AddServiceProcessor(
            sid, plugin_factory_.CreateServiceProcessor(sid, class_name.c_str(), item.second, plugin_factory_));
    }

    // Setup ManufacturerIndicationDispatchVector
    auto& service_validation_vector = conversation_manager_->GetServiceValidationVector();

    for (auto& item : config_.get_child("ServiceValidation")) {
        const auto class_name = item.second.get<std::string>("class");
        auto service_validation_ptr = plugin_factory_.GetServiceValidation(class_name.c_str(), item.second);
        if (service_validation_ptr != nullptr) {
            service_validation_vector.push_back(service_validation_ptr);
        }
    }

    // Setup UDS Transport Protocol handlers
    uds_transport_protocol_handlers_.emplace_back(new connection::DoIpHandler(*conversation_manager_, this->config_));

    StartHandlers();

    OfferServices();
}

void DCM::Run()
{
    log_.LogInfo() << "DCM running";
}

void DCM::Shutdown()
{
    log_.LogInfo() << "DCM shutting down";

    StopHandlers();

    StopOfferServices();
}

service::DidHandler::Ptr DCM::GetReadDidHandler(uint16_t did)
{
    // get ServiceProcessor for ReadDataByIdentifier
    auto service_processor
        = conversation_manager_->GetServiceDispatchTable().GetServiceProcessor(UdsServices::kReadDataByIdentifier);
    // check returned service_processor
    service::ReadDid::Ptr read_did_service_processor = std::dynamic_pointer_cast<service::ReadDid>(service_processor);
    if (read_did_service_processor) {
        return read_did_service_processor->GetDidHandler(did);
    } else {
        throw ara::diag::common::exception::ServiceProcessorNotFound(
            UdsServices::kReadDataByIdentifier, "builtin_ReadDid");
    }
}

void DCM::OfferServices()
{
    conversation_manager_->GetDiagnosticStatusInterface().OfferService();
}

void DCM::StopOfferServices()
{
    conversation_manager_->GetDiagnosticStatusInterface().StopOfferService();
}

void DCM::StartHandlers()
{
    if (!uds_transport_protocol_handlers_.empty()) {
        for (auto& handler : uds_transport_protocol_handlers_) {
            handler->Start();
        }
    }
}

void DCM::StopHandlers()
{
    if (!uds_transport_protocol_handlers_.empty()) {
        for (auto& handler : uds_transport_protocol_handlers_) {
            handler->Stop();
        }
    }
}

} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
