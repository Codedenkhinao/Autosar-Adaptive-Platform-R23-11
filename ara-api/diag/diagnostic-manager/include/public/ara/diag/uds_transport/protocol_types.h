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
/// @brief Common Types for the UDS TransportLayer C++ Interfaces

#ifndef APD_ARA_DIAG_UDS_TRANSPORT_PROTOCOL_TYPES_H_
#define APD_ARA_DIAG_UDS_TRANSPORT_PROTOCOL_TYPES_H_

#include <cstdint>
#include "ara/core/string.h"
#include "ara/core/vector.h"

namespace ara
{
namespace diag
{
namespace uds_transport
{

/// @brief The type of UDS message payloads.
///
/// @uptrace{SWS_DM_00338}
// TODO: switch to ara::core::span once it becomes available
using ByteVector = ara::core::Vector<uint8_t>;

/// @brief The identifier of a logical (network) channel, over which UDS messages can be sent/received.
///
/// @uptrace{SWS_DM_00337}
using ChannelID = uint32_t;

/// @brief Used by the DiagnosticServer to prioritize incoming requests.
///
/// @uptrace{SWS_DM_00451}
using Priority = uint8_t;

/// @brief Used to identify the protocol kind associated to an incoming request.
///
/// @uptrace{SWS_DM_00452}
using ProtocolKind = ara::core::String;

/// @brief The identifier of an Uds Transport Protocol implementation.
///
/// @uptrace{SWS_DM_00336}
using UdsTransportProtocolHandlerID = uint8_t;

}  // namespace uds_transport
}  // namespace diag
}  // namespace ara

#endif  // APD_ARA_DIAG_UDS_TRANSPORT_PROTOCOL_TYPES_H_
