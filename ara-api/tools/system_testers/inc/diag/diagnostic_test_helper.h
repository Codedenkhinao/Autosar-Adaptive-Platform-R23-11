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
 * @brief   System Test cases for diagnostic services
 * @note    Project: Adaptive Platform Test Applications
 * @ingroup System_Test
 */

#ifndef INC_DIAG_DIAGNOSTICTESTHELPER_H_
#define INC_DIAG_DIAGNOSTICTESTHELPER_H_

#include "uds_message.h"
#include "do_ip_packet.h"
#include "tester_utils.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DIAGNOSTICS
{

/**
 * @brief Set uds message in DoIp request message.
 *
 * @param DoIpPacket 	DoIP request message.
 * @param UdsMessage	Uds message.
 */
inline void setDoipRequestMessage(DoIpPacket& doip_request_message, UdsMessage& udsMessage)
{
    doip_request_message.payload_type_ = DoIpPayloadType::kDiagnosticMessage;
    doip_request_message.SetPayloadLength((2 * sizeof(UdsMessage::AddressType)) + udsMessage.payload_.size());
    doip_request_message.payload_[0] = GetByte(udsMessage.GetSa(), 0);
    doip_request_message.payload_[1] = GetByte(udsMessage.GetSa(), 1);
    doip_request_message.payload_[2] = GetByte(udsMessage.GetTa(), 0);
    doip_request_message.payload_[3] = GetByte(udsMessage.GetTa(), 1);
    memcpy(&doip_request_message.payload_[2 * sizeof(UdsMessage::AddressType)],
        &*(udsMessage.payload_.begin()),
        udsMessage.payload_.size());
}

/**
 * @brief Set doIP message to send Routing Activation request.
 *
 * @param DoIpPacket 	DoIP request message.
 * @param UdsMessage	Uds message.
 */
inline void setDoipRoutingActivation(DoIpPacket& doip_request_message,
    UdsMessage& udsMessage,
    DoIpRoutingActivationRequestActivationTypes routingActivationType)
{
    doip_request_message.payload_type_ = DoIpPayloadType::kRoutingActivationRequest;
    doip_request_message.SetPayloadLength(11);
    doip_request_message.payload_[0] = GetByte(udsMessage.GetSa(), 0);
    doip_request_message.payload_[1] = GetByte(udsMessage.GetSa(), 1);
    doip_request_message.payload_[2] = (routingActivationType);  // Activation Type
    doip_request_message.payload_[3] = (0x00);  // Reserved by ISO 13400
    doip_request_message.payload_[4] = (0x00);  // Reserved by ISO 13400
    doip_request_message.payload_[5] = (0x00);  // Reserved by ISO 13400
    doip_request_message.payload_[6] = (0x00);  // Reserved by ISO 13400
    doip_request_message.payload_[7] = (0x00);  // Defined by behicle manufacture or Not present(Opt.)
    doip_request_message.payload_[8] = (0x00);  // Defined by behicle manufacture or Not present(Opt.)
    doip_request_message.payload_[9] = (0x00);  // Defined by behicle manufacture or Not present(Opt.)
    doip_request_message.payload_[10] = (0x00);  // Defined by behicle manufacture or Not present(Opt.)

    memcpy(&doip_request_message.payload_[2 * sizeof(UdsMessage::AddressType)],
        &*(udsMessage.payload_.begin()),
        udsMessage.payload_.size());
}

} /* namespace DIAGNOSTICS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */

#endif /* INC_DIAG_DIAGNOSTICTESTHELPER_H_ */
