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

#include <pdu_context.h>
#include <utils/utils.h>

namespace ara
{
namespace com
{
namespace secoc
{

/// @brief Wraps context information about one secured PDU thats necessary for the protocol to perform its actions.
///
/// Secoc context information specific to message configurations used for verifying against
/// message secoc configurations
///
/// @uptrace{SWS_CM_90108, 0fc875e678e5a954f436816cdbb704d85fc8369c}
/// @uptrace{SWS_CM_90109, 68728c6f41d544102e3bdc535b15513a4254ba84}
/// @uptrace{SWS_CM_90115, 4eeb785ab972517753d1ae018f96ad437078648b}
/// @uptrace{SWS_CM_90116, 684061cdce3c780a27a2e99ddd6754274b55c152}
/// @uptrace{SWS_CM_90110, baf76b02452d767caace6295e2189415e7a1caf6}

PduContext::PduContext(const DataId& dataID,
    ara::crypto::crypt::Signer& signer,
    ara::crypto::crypt::Verifier& verifier,
    std::unique_ptr<FreshnessSource> freshness,
    const std::uint16_t auth_length,
    const std::uint16_t auth_transmit_length,
    const std::uint8_t fresh_transmit_length,
    const std::uint16_t max_verify_attempts)
    : dataID_(dataID)
    , signer_(signer)
    , verifier_(verifier)
    , freshness_(std::move(freshness))
    , auth_length_(auth_length)
    , auth_transmit_length_(auth_transmit_length)
    , fresh_transmit_length_(fresh_transmit_length)
    , max_verify_attempts_(max_verify_attempts)
{
    if (auth_length > 0) {
        uint32_t authLenInBytes = lengthInBitToByte(auth_length);
        mac_buffer_.resize(authLenInBytes);
        mac_workspace_ = ara::core::MakeSpan(mac_buffer_);
    }
}

PduContext::~PduContext() = default;

const DataId& PduContext::GetDataId() const
{
    return dataID_;
}

ara::crypto::crypt::Signer& PduContext::GetSigner() const
{
    return signer_;
}

ara::crypto::crypt::Verifier& PduContext::GetVerifier() const
{
    return verifier_;
}

FreshnessSource& PduContext::GetFreshnessSource() const
{
    return *freshness_;
}

std::uint16_t PduContext::GetAuthenticatorTransmitLength() const
{
    return auth_transmit_length_;
}

std::uint16_t PduContext::GetAuthenticatorLength() const
{
    return auth_length_;
}

std::uint8_t PduContext::GetFreshnessTransmitLength() const
{
    return fresh_transmit_length_;
}

std::uint16_t PduContext::GetMaxVerifyAttempts() const
{
    return max_verify_attempts_;
}

ara::crypto::Span<std::uint8_t> PduContext::GetMacWorkspace()
{
    return mac_workspace_;
}

} /* namespace secoc */
} /* namespace com */
} /* namespace ara */
