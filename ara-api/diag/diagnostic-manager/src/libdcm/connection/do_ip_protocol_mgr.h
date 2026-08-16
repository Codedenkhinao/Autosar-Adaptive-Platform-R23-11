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

#ifndef SOURCE_DCM_CONNECTION_DO_IP_PROTOCOL_MGR_H_
#define SOURCE_DCM_CONNECTION_DO_IP_PROTOCOL_MGR_H_

#include "ara/diag/uds_transport/protocol_mgr.h"
#include "ara/diag/uds_transport/protocol_types.h"
#include "ara/diag/uds_transport/uds_message.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{

class DoIpProtocolMgr : public ara::diag::uds_transport::UdsTransportProtocolMgr
{
public:
    DoIpProtocolMgr()
    { }
    virtual ~DoIpProtocolMgr() = default;

    void ChannelReestablished(GlobalChannelIdentifier /*global_channel_id*/) override
    { }

    void HandleMessage(ara::diag::uds_transport::UdsMessagePtr /*message*/) override
    { }

    void HandlerStopped(ara::diag::uds_transport::UdsTransportProtocolHandlerID /*handler_id*/) override
    { }

    std::pair<IndicationResult, ara::diag::uds_transport::UdsMessagePtr> IndicateMessage(
        ara::diag::uds_transport::UdsMessage::Address source_addr,
        ara::diag::uds_transport::UdsMessage::Address target_addr,
        ara::diag::uds_transport::UdsMessage::TargetAddressType type,
        GlobalChannelIdentifier global_channel_id,
        std::size_t size,
        ara::diag::uds_transport::Priority priority,
        ara::diag::uds_transport::ProtocolKind protocol_kind) override;

    void NotifyMessageFailure(ara::diag::uds_transport::UdsMessagePtr /*message*/) override
    { }

    void TransmitConfirmation(ara::diag::uds_transport::UdsMessageConstPtr /*message*/,
        TransmissionResult /*result*/) override
    { }
};

} /* namespace connection */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_CONNECTION_DO_IP_PROTOCOL_MGR_H_
