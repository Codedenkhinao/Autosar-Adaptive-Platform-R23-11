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

#include "do_ip_packet.h"

#include <netinet/in.h>
#include <sys/uio.h>
#include <array>

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DIAGNOSTICS
{

DoIpPacket::DoIpPacket(const DoIpPacket::ByteOrder byte_order)
    : byte_order_(byte_order)
    , protocol_version_(kSupportedDoIpVersion)
    , inv_protocol_version_(protocol_version_ ^ 0xFF)
    , payload_type_(0)
    , payload_length_(0)
{ }

DoIpPacket::~DoIpPacket()
{ }

void DoIpPacket::SetPayloadLength(PayloadLength payload_length, bool force)
{
    PayloadOwner::SetPayloadLength(payload_length, force);
    if (force || (payload_length != this->payload_length_)) {
        this->payload_length_ = payload_length;
    }
}

DoIpPacket::ScatterArray DoIpPacket::GetScatterArray()
{
    ScatterArray scatter_array;

    scatter_array[kProtocolVersionIdx].iov_base = &protocol_version_;
    scatter_array[kProtocolVersionIdx].iov_len = kDoIp_ProtocolVersion_length;
    scatter_array[kInvProtocolVersionIdx].iov_base = &inv_protocol_version_;
    scatter_array[kInvProtocolVersionIdx].iov_len = kDoIp_InvProtocolVersion_length;
    scatter_array[kPayloadTypeIdx].iov_base = &payload_type_;
    scatter_array[kPayloadTypeIdx].iov_len = kDoIp_PayloadType_length;
    scatter_array[kPayloadLengthIdx].iov_base = &payload_length_;
    scatter_array[kPayloadLengthIdx].iov_len = kDoIp_PayloadLength_length;
    scatter_array[kPayloadIdx].iov_base = payload_.data();
    scatter_array[kPayloadIdx].iov_len = payload_.size();

    return scatter_array;
}

DoIpPacket DoIpPacket::ConstructRoutingActivationResponse()
{
    DoIpPacket packet(this->byte_order_);
    packet.SetProtocolVersion(kSupportedDoIpVersion);
    // Ensure we are working on a host-byte-order representation
    packet.Ntoh();
    packet.SetPayloadType(DoIpPayloadType::kRoutingActivationResponse);
    packet.SetPayloadLength(9);
    packet.payload_[0] = payload_.at(0);  // Tester Address
    packet.payload_[1] = payload_.at(1);  // Tester Address
    packet.payload_[2] = (0xAA);  // LOGICAL_ADDRESS_OF_DoIp_ENTITY TODO: Configurarion Data
    packet.payload_[3] = (0xAA);  // LOGICAL_ADDRESS_OF_DoIp_ENTITY TODO: Configurarion Data
    packet.payload_[4] = (DoIpRoutingActivationResponseCodes::kRoutingActivationSuccessfullyActivated);
    packet.payload_[5] = (0x00);  // Reserved by ISO 13400
    packet.payload_[6] = (0x00);  // Reserved by ISO 13400
    packet.payload_[7] = (0x00);  // Reserved by ISO 13400
    packet.payload_[8] = (0x00);  // Reserved by ISO 13400

    return (packet);
}

DoIpPacket DoIpPacket::ConstructRoutingActivationRequest()
{
    DoIpPacket packet(this->byte_order_);
    packet.SetProtocolVersion(kSupportedDoIpVersion);
    // Ensure we are working on a host-byte-order representation
    packet.Ntoh();
    packet.SetPayloadType(DoIpPayloadType::kRoutingActivationRequest);
    packet.SetPayloadLength(7);
    packet.payload_[0] = payload_.at(0);  // Tester Source Address
    packet.payload_[1] = payload_.at(1);  // Tester Source Address
    packet.payload_[2] = (DoIpRoutingActivationRequestActivationTypes::kRoutingActivationDefault);  // Activation Type
    packet.payload_[3] = (0x00);  // Reserved by ISO 13400
    packet.payload_[4] = (0x00);  // Reserved by ISO 13400
    packet.payload_[5] = (0x00);  // Reserved by ISO 13400
    packet.payload_[6] = (0x00);  // Reserved by ISO 13400

    return (packet);
}

void DoIpPacket::Hton()
{
    if (byte_order_ != kNetwork) {
        payload_type_ = htons(payload_type_);
        payload_length_ = htonl(payload_length_);
        byte_order_ = kNetwork;
    }
}

void DoIpPacket::Ntoh()
{
    if (byte_order_ != kHost) {
        payload_type_ = ntohs(payload_type_);
        payload_length_ = ntohl(payload_length_);
        byte_order_ = kHost;
    }
}

void DoIpPacket::SetPayloadType(PayloadType type)
{
    payload_type_ = type;
}

} /* namespace DIAGNOSTICS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */
