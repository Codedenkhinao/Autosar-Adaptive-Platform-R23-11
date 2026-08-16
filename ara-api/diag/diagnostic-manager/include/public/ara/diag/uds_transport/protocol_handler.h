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

#ifndef APD_ARA_DIAG_UDS_TRANSPORT_PROTOCOL_HANDLER_H_
#define APD_ARA_DIAG_UDS_TRANSPORT_PROTOCOL_HANDLER_H_

#include "protocol_types.h"
#include "protocol_mgr.h"

namespace ara
{
namespace diag
{
namespace uds_transport
{

/// @brief Abstract Class, which a specific UDS Transport Protocol (plugin) shall subclass.
///
/// @uptrace{SWS_DM_00315}
class UdsTransportProtocolHandler
{
private:
    /// @brief The id of the handler (shall be set by initializer list of ctor.)
    ///
    /// @uptrace{SWS_DM_00315}
    const ara::diag::uds_transport::UdsTransportProtocolHandlerID handler_id_;

protected:
    /// @brief The UdsTransportProtocolMgr used/provided by the DM/DCM.
    ///
    /// @uptrace{SWS_DM_00315}
    UdsTransportProtocolMgr& transportprotocol_manager_;

public:
    /// @uptrace{SWS_DM_00315}
    enum class InitializationResult
    {
        kInitializeOk = 0,
        kInitializeFailed = 1,
    };

public:
    /// @brief Constructor of UdsTransportProtocolHandler.
    ///
    /// @uptrace{SWS_DM_09015}
    explicit UdsTransportProtocolHandler(const UdsTransportProtocolHandlerID handler_id,
        UdsTransportProtocolMgr& transport_protocol_mgr)
        : handler_id_(handler_id)
        , transportprotocol_manager_(transport_protocol_mgr)
    { }
    /// @brief Destructor of UdsTransportProtocolHandler.
    ///
    /// @uptrace{SWS_DM_09016}
    virtual ~UdsTransportProtocolHandler() = default;

    /// @brief Return the UdsTransportProtocolHandlerID, which was given to the implementation during construction (ctor
    /// call).
    ///
    /// @uptrace{SWS_DM_00325}
    virtual UdsTransportProtocolHandlerID GetHandlerID() const
    {
        return handler_id_;
    }

    /// @brief Initializes handler.
    ///
    /// @uptrace{SWS_DM_00319}
    virtual InitializationResult Initialize() = 0;

    /// @brief Tells the UdsTransportProtocolHandler, that it shall notify the DM core via UdsTransport
    /// ProtocolMgr::ChannelReestablished()) if the given channel has been re-established after next
    /// UdsTransportProtocolHandler::Start().
    ///
    /// @uptrace{SWS_DM_00326}
    virtual bool NotifyReestablishment(ChannelID channel_id) = 0;

    /// @brief Start processing the implemented Uds Transport Protocol.
    ///
    /// @uptrace{SWS_DM_00322}
    virtual void Start() = 0;

    /// @brief Method to indicate that this UdsTransportProtocolHandler should terminate.
    ///
    /// @uptrace{SWS_DM_00323}
    virtual void Stop() = 0;

    /// @brief Transmit a Uds message via the underlying Uds Transport Protocol channel.
    ///
    /// @uptrace{SWS_DM_00327}
    virtual void Transmit(UdsMessageConstPtr message, ChannelID channel_id) = 0;
};

} /* namespace uds_transport */
} /* namespace diag */
} /* namespace ara */

#endif  // APD_ARA_DIAG_UDS_TRANSPORT_PROTOCOL_HANDLER_H_
