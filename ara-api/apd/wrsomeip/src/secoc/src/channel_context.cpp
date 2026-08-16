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

#include <channel_context.h>

namespace ara
{
namespace com
{
namespace secoc
{

/// @brief Wraps secoc context information about a communication channel.
///
/// Secoc channel configurations used for verifying against message secoc configurations
/// to ensure secure communication is used for correct service instance.
///
/// @uptrace{SWS_CM_90108, 0fc875e678e5a954f436816cdbb704d85fc8369c}
/// @uptrace{SWS_CM_90109, 68728c6f41d544102e3bdc535b15513a4254ba84}
/// @uptrace{SWS_CM_90115, 4eeb785ab972517753d1ae018f96ad437078648b}
/// @uptrace{SWS_CM_90116, 684061cdce3c780a27a2e99ddd6754274b55c152}

ChannelContext::ChannelContext(uint16_t authLength,
    uint16_t authTransmitLength,
    uint16_t freshness,
    uint8_t freshTransmitLength)
    : authLength_(authLength)
    , authTransmitLength_(authTransmitLength)
    , freshness_(freshness)
    , freshTransmitLength_(freshTransmitLength)
{ }

ChannelContext::~ChannelContext() = default;

bool ChannelContext::MatchConfig(uint16_t authLength,
    uint16_t authTransmitLength,
    uint16_t freshness,
    uint8_t freshTransmitLength)
{
    if (authLength == authLength_ && authTransmitLength == authTransmitLength_ && freshness == freshness_
        && freshTransmitLength == freshTransmitLength_)
        return true;
    else
        return false;
}

} /* namespace secoc */
} /* namespace com */
} /* namespace ara */
