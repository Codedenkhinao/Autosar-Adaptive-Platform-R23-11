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

#ifndef SOURCE_DCM_DIAGNOSTIC_COMMUNICATION_MANAGER_H_
#define SOURCE_DCM_DIAGNOSTIC_COMMUNICATION_MANAGER_H_

#include <memory>

#include "boost/property_tree/ptree_fwd.hpp"

#include "ara/core/vector.h"
#include "ara/log/logger.h"
#include "common/diagnostic_manager.h"
#include "common/i_diagnostic_manager_plugin_factory.h"
#include "ara/diag/uds_transport/protocol_handler.h"
#include "dcm/conversation/conversation_manager.h"
#include "dcm/diagnostic_communication_manager_interface.h"
#include "dcm/service/processors/did_handler.h"

namespace ara
{
namespace diag
{
namespace dcm
{

/// @brief The Diagnostic Communication Manager.
///
/// This class combines all handling of network communication.
///
///
/// @uptrace{SWS_DM_00105}: Manufacturer Permission Check is configurable via 'ServiceValidation'
/// using plugin concept.
/// @uptrace{SWS_DM_00107}: Supplier Permission Check is configurable via 'ServiceValidation' using
/// plugin concept.
class DCM
    : public common::DiagnosticManager
    , public DCMInterface
{
protected:
    /**
     * \brief Container to hold all UdsTransportProtocolHandlers spawned by the DCM.
     */
    using UdsTransportProtocolHandler = ara::diag::uds_transport::UdsTransportProtocolHandler;
    ara::core::Vector<std::unique_ptr<UdsTransportProtocolHandler>> uds_transport_protocol_handlers_;

    /**
     * \brief The ConversationManager used by the DCM.
     */
    std::shared_ptr<conversation::ConversationManager> conversation_manager_;

public:
    /**
     * \brief Constructor of DCM.
     *
     * \param plugin_factory The IDiagnosticManagerPluginFactory to use for creating ServiceProcessorWithSid instances,
     * DidHandler instances, and RoutineHandler instances.
     * \param config The config object.
     */
    DCM(common::IDiagnosticManagerPluginFactory& plugin_factory, const boost::property_tree::ptree& config);
    virtual ~DCM() = default;

    /**
     * \brief Initialization to start the UdsTransportProtocolHandlers.
     */
    void Initialize() override;

    /**
     * \brief Runtime work of the DCM.
     *
     * This method is currently empty.
     */
    void Run() override;

    /**
     * \brief Terminates communication and performs cleanup.
     *
     * This method causes all sockets to be closed and waits for all threads spawned by the DCM to terminate.
     */
    void Shutdown() override;

    /**
     * \brief Returns the DidHandler configured for given did.
     *
     * \param did The DataIdentifier.
     *
     * Throws exception if either UDS Service 0x22 is not configured for internal procession or
     * no DidHandler is found for given did.
     */
    service::DidHandler::Ptr GetReadDidHandler(uint16_t did) override;

    /**
     * \brief Offers all dcm related ara::com services.
     */
    virtual void OfferServices();

    /**
     * \brief Stops offering all dcm related ara::com services.
     */
    virtual void StopOfferServices();

    /*
     * \brief logging context instance
     */
    ara::log::Logger& log_;

protected:
    ///
    /// @brief Helper method for starting all handlers
    ///
    virtual void StartHandlers();

    ///
    /// @brief Helper method for stopping all handlers
    ///
    virtual void StopHandlers();
};

} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_DIAGNOSTIC_COMMUNICATION_MANAGER_H_
