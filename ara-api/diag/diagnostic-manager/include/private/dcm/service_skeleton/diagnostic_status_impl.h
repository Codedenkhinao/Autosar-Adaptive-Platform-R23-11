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

#ifndef SOURCE_DCM_SERVICE_SKELETON_DIAGNOSTIC_STATUS_IMPL_H_
#define SOURCE_DCM_SERVICE_SKELETON_DIAGNOSTIC_STATUS_IMPL_H_

#include "ara/diag/diagnostic_manager/diagnosticstatus_skeleton.h"
#include "ara/diag/impl_type_protocolstatustypearray.h"
#include "dcm/service/registry/session_registry.h"
#include "dcm/service/registry/security_registry.h"

namespace ara
{
namespace diag
{
namespace dcm
{

namespace conversation
{
class ConversationManager;  // forward declaration
}  // namespace conversation

namespace service
{

/**
 * Implementation of DiagnosticStatus Interface skeleton.
 */
class DiagnosticStatusImpl : public ara::diag::diagnostic_manager::skeleton::DiagnosticStatusSkeleton
{
    using Skeleton = ara::diag::diagnostic_manager::skeleton::DiagnosticStatusSkeleton;

public:
    /**
     * Constructor of DiagnosticStatusImpl.
     * @param instance_id
     * @param conversation_manager
     */
    DiagnosticStatusImpl(const ara::com::InstanceIdentifier& instance_id,
        ara::diag::dcm::conversation::ConversationManager* conversation_manager);
    virtual ~DiagnosticStatusImpl();

    /**
     * Cancels Protocol with given ProtocolID.
     * @param ProtocolID
     * @return
     */
    auto CancelProtocol(const std::uint8_t& protocolId) -> decltype(Skeleton::CancelProtocol(protocolId)) override;

    /**
     * Sets the field CurrentActiveProtocols and notifies subscribers on value change.
     */
    void Notify();

private:
    ara::diag::ProtocolStatusTypeArray GetActiveProtocols() const;

    ara::diag::dcm::conversation::ConversationManager* conversation_manager_;
    ara::core::Optional<service::SessionRegistry::SubscriberId> m_sessionSubscriberId;
    ara::core::Optional<service::SecurityRegistry::SubscriberId> m_securitySubscriberId;
};

}  // namespace service
}  // namespace dcm
}  // namespace diag
}  // namespace ara

#endif  // SOURCE_DCM_SERVICE_SKELETON_DIAGNOSTIC_STATUS_IMPL_H_
