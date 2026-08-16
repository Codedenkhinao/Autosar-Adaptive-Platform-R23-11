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

/// @file

#ifndef APD_ARA_DIAG_UDS_TRANSPORT_PROTOCOL_MGR_H_
#define APD_ARA_DIAG_UDS_TRANSPORT_PROTOCOL_MGR_H_

#include <cstddef>
#include <tuple>
#include <utility>  // std::pair

#include "protocol_types.h"
#include "uds_message.h"

namespace ara
{
namespace diag
{
namespace uds_transport
{

/// @uptrace{SWS_DM_00306}
class UdsTransportProtocolMgr
{
public:
    /// @brief Global unique identifier of a UdsTransport Protocol channel.
    ///
    /// @uptrace{SWS_DM_09021}
    using GlobalChannelIdentifier = std::tuple<UdsTransportProtocolHandlerID, ChannelID>;

    /// @uptrace{SWS_DM_00384}
    enum IndicationResult
    {
        kIndicationOk = 0,
        kIndicationBusy = 1,
        kIndicationOverflow = 2,
        kIndicationUnknownTargetAddress = 3
    };

    /// @uptrace{SWS_DM_00307}
    enum TransmissionResult
    {
        kTransmitOk = 0,
        kTransmitFailed = 1
    };

public:
    virtual ~UdsTransportProtocolMgr() = default;

    /// @brief Notification call from the given transport channel, that it has been reestablished.
    ///
    /// @uptrace{SWS_DM_00313}
    virtual void ChannelReestablished(GlobalChannelIdentifier global_channel_id) = 0;

    /// @brief Hands over a valid received Uds message from transport layer to session layer.
    ///
    /// @uptrace{SWS_DM_00311}
    virtual void HandleMessage(UdsMessagePtr message) = 0;

    /// @brief Notification from handler, that it has stopped now.
    ///
    /// @uptrace{SWS_DM_00314}
    virtual void HandlerStopped(UdsTransportProtocolHandlerID handler_id) = 0;

    /// @brief Indicates a message start.
    ///
    /// @uptrace{SWS_DM_00309}
    virtual std::pair<IndicationResult, UdsMessagePtr> IndicateMessage(UdsMessage::Address source_addr,
        UdsMessage::Address target_addr,
        UdsMessage::TargetAddressType type,
        GlobalChannelIdentifier global_channel_id,
        std::size_t size,
        Priority priority,
        ProtocolKind protocol_kind)
        = 0;

    /// @brief Indicates, that the message has failure.
    ///
    /// @uptrace{SWS_DM_00310}
    virtual void NotifyMessageFailure(UdsMessagePtr message) = 0;

    /// @brief Notification about the outcome of a transmit request.
    ///
    /// @uptrace{SWS_DM_00312}
    virtual void TransmitConfirmation(UdsMessageConstPtr message, TransmissionResult result) = 0;
};

} /* namespace uds_transport */
} /* namespace diag */
} /* namespace ara */

#endif  // APD_ARA_DIAG_UDS_TRANSPORT_PROTOCOL_MGR_H_
