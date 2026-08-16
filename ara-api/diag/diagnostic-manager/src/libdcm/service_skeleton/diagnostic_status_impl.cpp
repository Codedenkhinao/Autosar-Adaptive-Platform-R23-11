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

/**
 * \file
 */

#include "dcm/service_skeleton/diagnostic_status_impl.h"
#include <exception>
#include <memory>
#include "ara/core/string.h"

#include "ara/com/exception.h"
#include "dcm/connection/connection.h"
#include "dcm/conversation/conversation.h"
#include "dcm/conversation/conversation_manager.h"
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::UdsTransportProtocolHandlerID;
#include "uds_transport/protocol_types_priv.h"
using ara::diag::uds_transport::UdsTransportProtocol;
#include "dcm/service/registry/registry_collection.h"
using ara::diag::dcm::service::Registry;
#include "dcm/service/registry/security_registry.h"
using SecurityLevelType = ara::diag::dcm::service::SecurityRegistry::SecurityLevelType;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

DiagnosticStatusImpl::DiagnosticStatusImpl(const ara::com::InstanceIdentifier& instance_id,
    ara::diag::dcm::conversation::ConversationManager* conversation_manager)
    : Skeleton(instance_id)
    , conversation_manager_(conversation_manager)
    , m_sessionSubscriberId(
          Registry::Instance().sessions.Subscribe([this](const SessionRegistry::ClientAddress /*addr*/,
                                                      const ara::core::Optional<const SessionType> /*newSession*/) {
              CurrentActiveProtocols.Update(GetActiveProtocols());
          }))
    , m_securitySubscriberId(Registry::Instance().securityLevels.Subscribe(
          [this](const SessionRegistry::ClientAddress /*addr*/,
              const ara::core::Optional<const SecurityLevelType> /*newLevel*/) {
              CurrentActiveProtocols.Update(GetActiveProtocols());
          }))
{ }

DiagnosticStatusImpl::~DiagnosticStatusImpl()
{
    if (m_sessionSubscriberId) {
        Registry::Instance().sessions.Unsubscribe(*m_sessionSubscriberId);
    }
    if (m_securitySubscriberId) {
        Registry::Instance().securityLevels.Unsubscribe(*m_securitySubscriberId);
    }
}

static ara::diag::DiagnosticSessionType ConvertSession(const SessionType session)
{
    static ara::diag::DiagnosticSessionType s_defaultSession{"DEFAULT_SESSION"};
    static ara::diag::DiagnosticSessionType s_programmingSession{"PROGRAMMING_SESSION"};
    static ara::diag::DiagnosticSessionType s_extendedSession{"EXTENDED_DIAGNOSTIC_SESSION"};
    static ara::diag::DiagnosticSessionType s_safetySession{"SAFETY_SYSTEM_DIAGNOSTIC_SESSION"};

    switch (session) {
    case SessionType::kExtendedDiagnostic:
        return s_extendedSession;
    case SessionType::kProgramming:
        return s_programmingSession;
    case SessionType::kSafetySystemDiagnostic:
        return s_safetySession;
    default:
        return s_defaultSession;
    }
}

static ara::diag::DiagnosticSecurityLevelType ConvertSecurityLevel(
    const ara::core::Optional<SecurityLevelType> securityLevel)
{
    static ara::diag::DiagnosticSecurityLevelType s_locked{"LOCKED"};

    if (securityLevel) {
        return std::to_string(*securityLevel);
    }

    return s_locked;
}

static ara::diag::ProtocolType Convert(const UdsTransportProtocolHandlerID protocol_id)
{
    switch (protocol_id) {
    case UdsTransportProtocol::DoIp:
        return ara::diag::ProtocolType{"UDS_ON_IP"};
    default:
        ara::core::String err_msg("ProtocolID [");
        int protId = protocol_id;
        err_msg += std::to_string(protId).c_str();
        err_msg += "] currently not supported.";
        throw std::runtime_error(err_msg.c_str());
    }
}

ara::diag::ProtocolStatusTypeArray DiagnosticStatusImpl::GetActiveProtocols() const
{
    ara::diag::ProtocolStatusTypeArray active_protocols;
    for (auto const& entry : conversation_manager_->GetConversations()) {
        ara::diag::dcm::conversation::Conversation::Ptr conversation = entry.second;
        ara::diag::dcm::conversation::ConversationManager::ConversationKey conv_key = entry.first;
        ara::diag::dcm::connection::Connection::IdentifyingTuple connection_id_tuple
            = std::get<dcm::conversation::kConversationKeyIdIdx>(conv_key);
        ara::diag::dcm::connection::Connection::Ptr connection = conversation->GetConnection();
        // check activity on conversation
        if (conversation->IsActive()) {
            ara::diag::ProtocolStatusType protocol_status;
            protocol_status.protocol_id = conversation->GetId();
            protocol_status.protocol_type
                = Convert(std::get<dcm::connection::kConnectionProtocolIdIdx>(connection_id_tuple));
            protocol_status.session = ConvertSession(conversation->GetCurrentSession());
            protocol_status.security_level
                = ConvertSecurityLevel(Registry::Instance().securityLevels.CurrentSecurityLevel(conversation->GetSa()));
            protocol_status.source_address = std::get<dcm::conversation::kConversationKeySAIdx>(conv_key);
            active_protocols.emplace_back(protocol_status);
        }
    }
    return active_protocols;
}

void DiagnosticStatusImpl::Notify()
{
    CurrentActiveProtocols.Update(GetActiveProtocols());
}

auto DiagnosticStatusImpl::CancelProtocol(const std::uint8_t& protocolId)
    -> decltype(Skeleton::CancelProtocol(protocolId))
{
    decltype(Skeleton::CancelProtocol(protocolId))::PromiseType promise;
    // note that "protocols" are implemented as "conversations"
    auto conversation = conversation_manager_->GetConversation(protocolId);
    if (conversation) {
        conversation->Cancel();
    }
    promise.set_value();
    return promise.get_future();
}

}  // namespace service
}  // namespace dcm
}  // namespace diag
}  // namespace ara
