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

#include <system_error>
#include <iostream>
#include <memory>

#include <protocol_impl.h>

#include <counter_based_freshness.h>
#include <error_code.h>
#include <utils/utils.h>

namespace
{
const std::size_t kLengthOfMacInBytes = 32u;
}

namespace ara
{
namespace com
{
namespace secoc
{

/// @brief Secoc protocol engine
///
/// Provides functions for creating secured pdu as well as extracting authentic pdu
/// based on the configurations provided
///
/// @uptrace{SWS_CM_11274, 112ae89542b4d2772cbcd590d9accc14be31b613}
/// @uptrace{SWS_CM_11276, 6c345ae4307eb7666b04f93239316e4a7d4b0107}

ProtocolImpl::ProtocolImpl()
{ }

ProtocolImpl::~ProtocolImpl() = default;

std::error_code ProtocolImpl::Authenticate(const AuthenticPdu& authentic_pdu,
    PduContext& context,
    SecuredPdu& secured_pdu) const
{
    std::error_code sec;
    TRACE("ProtocolImpl::Authenticate() called");

    if (authentic_pdu.empty()) {
        sec = make_error_code(ara::com::secoc::SecocErrc::AuthenticationFailed);
    } else {
        try {
            sec = AuthInternal(authentic_pdu, context, secured_pdu);
        } catch (...) {
            sec = make_error_code(ara::com::secoc::SecocErrc::AuthenticationFailed);
        }
    }

    return sec;
}

std::error_code ProtocolImpl::Verify(const SecuredPdu& secured_pdu,
    PduContext& context,
    AuthenticPdu& authentic_pdu) const
{
    std::error_code sec;
    TRACE("ProtocolImpl::Verify() called");

    if (secured_pdu.empty()) {
        sec = make_error_code(ara::com::secoc::SecocErrc::VerificationFailed);
    } else {
        try {
            sec = VerifyInternal(secured_pdu, context, authentic_pdu);
        } catch (...) {
            sec = make_error_code(ara::com::secoc::SecocErrc::VerificationFailed);
        }
    }

    return sec;
}

std::error_code ProtocolImpl::AuthInternal(const AuthenticPdu& authentic_pdu,
    PduContext& context,
    SecuredPdu& secured_pdu) const
{

    FreshnessSource& context_freshness = context.GetFreshnessSource();
    std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte> freshness
        = context_freshness.GetTransmitFreshness();
    ara::crypto::Span<std::uint8_t> fresh = ara::core::MakeSpan(freshness);
    ara::crypto::Span<std::uint8_t> mac_ws = context.GetMacWorkspace();

    DataId dataID = context.GetDataId();
    std::array<uint8_t, 8u> dataID_array;
    ara::crypto::Span<std::uint8_t> dataID_span = SerializeDataIDToSpan(dataID, dataID_array);

    auto& signer = context.GetSigner();
    signer.Start(nullptr);

    signer.Update(dataID_span);
    signer.Update(authentic_pdu);
    signer.Update(fresh);
    signer.Finish(mac_ws);

    std::error_code error_code = this->CreateSecuredPdu(authentic_pdu, mac_ws, context, secured_pdu);

    if (!error_code) {
        context_freshness.Increment();
    }

    return error_code;
}

std::error_code ProtocolImpl::VerifyInternal(const SecuredPdu& secured_pdu,
    PduContext& context,
    AuthenticPdu& authentic_pdu) const
{
    std::uint64_t parsed_freshness = 0;
    ara::crypto::Span<std::uint8_t> rx_mac = context.GetMacWorkspace();
    FreshnessSource& context_freshness = context.GetFreshnessSource();

    std::error_code error_code = ParseSecuredPdu(secured_pdu, context, authentic_pdu, rx_mac, parsed_freshness);

    if (!error_code) {
        std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte> freshness;
        freshness.fill(0);

        // construct freshness
        for (std::uint16_t attempt = 0; attempt < context.GetMaxVerifyAttempts(); attempt++) {
            error_code.clear();
            freshness = context_freshness.GetReceiveFreshness(
                parsed_freshness, context.GetFreshnessTransmitLength(), attempt, error_code);
            if (!error_code) {
                break;
            }
        }

        if (!error_code) {
            ara::crypto::Span<std::uint8_t> fresh = ara::core::MakeSpan(freshness);

            DataId dataID = context.GetDataId();
            std::array<uint8_t, 8u> dataID_array;
            ara::crypto::Span<std::uint8_t> dataID_span = SerializeDataIDToSpan(dataID, dataID_array);

            auto& verifier = context.GetVerifier();
            verifier.Start(nullptr);

            verifier.Update(dataID_span);
            verifier.Update(authentic_pdu);
            verifier.Update(fresh);

            std::uint16_t auth_trans_byte_length
                = lengthInBitToByte<std::uint16_t>(context.GetAuthenticatorTransmitLength());
            bool result = verifier.Finish(rx_mac, auth_trans_byte_length);
            context_freshness.ReportVerificationStatus(result);
            if (!result) {
                error_code = make_error_code(ara::com::secoc::SecocErrc::VerificationFailed);
            }
        } else {
            error_code = make_error_code(ara::com::secoc::SecocErrc::VerificationFailed);
        }
    }

    return error_code;
}

std::error_code ProtocolImpl::CreateSecuredPdu(const AuthenticPdu& authentic_pdu,
    const MacWorkspace& mac_ws,
    const PduContext& context,
    SecuredPdu& secured_pdu) const
{
    std::error_code sec;

    FreshnessSource& context_freshness = context.GetFreshnessSource();
    std::uint8_t freshness_byte_length = lengthInBitToByte<std::uint8_t>(context.GetFreshnessTransmitLength());
    std::uint16_t auth_trans_byte_length = lengthInBitToByte<std::uint16_t>(context.GetAuthenticatorTransmitLength());

    if (auth_trans_byte_length > kLengthOfMacInBytes || freshness_byte_length > FreshnessSource::kMaxNumFreshnessByte) {
        TRACE("Parametrization error, check dataID's, freshness' and authenticator's length.");
        sec = make_error_code(ara::com::secoc::SecocErrc::AuthenticationFailed);
    } else {

        uint16_t sec_pdu_index = 0u;
        for (uint16_t i = 0u; i < authentic_pdu.size(); i++) {
            secured_pdu[sec_pdu_index++] = authentic_pdu[i];
        }
        std::uint8_t truncOffset = FreshnessSource::kMaxNumFreshnessByte - freshness_byte_length;
        for (uint16_t i = 0u; i < freshness_byte_length; i++) {
            std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte> freshnessArray
                = context_freshness.GetTransmitFreshness();
            secured_pdu[sec_pdu_index++] = freshnessArray[truncOffset + i];
        }
        for (uint16_t i = 0u; i < auth_trans_byte_length; i++) {
            secured_pdu[sec_pdu_index++] = mac_ws[i];
        }
    }

    return sec;
}

std::error_code ProtocolImpl::ParseSecuredPdu(const SecuredPdu& secured_pdu,
    const PduContext& context,
    AuthenticPdu& authentic_pdu,
    ara::crypto::Span<std::uint8_t>& mac,
    uint64_t& freshness) const
{
    std::error_code error_code;

    uint16_t freshness_byte_length = lengthInBitToByte<uint8_t>(context.GetFreshnessTransmitLength());
    uint16_t mac_byte_length = lengthInBitToByte<uint16_t>(context.GetAuthenticatorTransmitLength());

    int32_t apdu_length = static_cast<int32_t>(secured_pdu.size() - mac_byte_length - freshness_byte_length);
    if ((apdu_length < 0) || (static_cast<int32_t>(authentic_pdu.size()) < apdu_length)
        || (mac_byte_length > mac.size())) {
        error_code = make_error_code(ara::com::secoc::SecocErrc::VerificationFailed);
    } else {
        std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte> rx_freshness;
        rx_freshness.fill(0);
        uint16_t pdu_index = 0u;

        for (uint16_t i = 0u; i < apdu_length; i++) {
            authentic_pdu[pdu_index++] = secured_pdu[i];
        }
        authentic_pdu = authentic_pdu.subspan(0, apdu_length);

        uint8_t freshness_offset = FreshnessSource::kMaxNumFreshnessByte - freshness_byte_length;
        for (uint16_t i = 0u; i < freshness_byte_length; i++) {
            rx_freshness[freshness_offset + i] = secured_pdu[pdu_index++];
        }

        for (uint16_t i = 0u; i < mac_byte_length; i++) {
            mac[i] = secured_pdu[pdu_index++];
        }

        // Convert freshness array
        freshness = CounterBasedFreshness::ConvertArrayToFreshness(rx_freshness);
    }

    return error_code;
}

} /* namespace secoc */
} /* namespace com */
} /* namespace ara */
