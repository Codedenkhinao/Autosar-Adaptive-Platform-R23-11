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

#ifndef LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_PDU_CONTEXT_H_
#define LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_PDU_CONTEXT_H_

#include <cstdint>
#include <memory>
#include <vector>
#include <crypto/span.h>

#include <crypto/crypt/signer.h>
#include <crypto/crypt/verifier.h>

#include "data_id.h"
#include "counter_based_freshness.h"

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

class PduContext
{
public:
    /**
     * \brief constructor
     * \param dataID data id of the context
     * \param signer signer instance of the context
     * \param verifier verifier instance of the context
     * \param freshness freshness source of the context
     * \param mac_workspace allocated span for mac
     * \param auth_transmit_length transmit length of authenticator
     * \param fresh_transmit_length transmit length of freshness
     * \param max_verify_attempts
     * \return The data id of the PDU described by this context.
     */
    PduContext(const DataId& dataID,
        ara::crypto::crypt::Signer& signer,
        ara::crypto::crypt::Verifier& verifier,
        std::unique_ptr<FreshnessSource> freshness,
        const std::uint16_t auth_length,
        const std::uint16_t auth_transmit_length,
        const std::uint8_t fresh_transmit_length,
        const std::uint16_t max_verify_attempts);
    ~PduContext();

    /**
     * \brief Gets the PDUs data id.
     * \return The data id of the PDU described by this context.
     */
    const DataId& GetDataId() const;

    /**
     * \brief Gets the Signer to authenticate PDUs.
     * \return Signer
     */
    ara::crypto::crypt::Signer& GetSigner() const;

    /**
     * \brief Gets the Verifier to verify PDUs.
     * \return Verifier
     */
    ara::crypto::crypt::Verifier& GetVerifier() const;

    /**
     * \brief Gets the underlying freshness source.
     * \return A reference to the underlying freshness source.
     */
    FreshnessSource& GetFreshnessSource() const;

    /**
     * \brief Gets the authentication tag length.
     * \return The length in bit of the authentication code to be included in the payload.
     */
    std::uint16_t GetAuthenticatorLength() const;

    /**
     * \brief Gets the authentication tag transmit length.
     * \return The length in bit of the authentication code to be included in the payload.
     */
    std::uint16_t GetAuthenticatorTransmitLength() const;

    /**
     * \brief Gets the freshness value length (max. 64 bit).
     * \return The length in bit of the freshness value to be included in the payload.
     */
    std::uint8_t GetFreshnessTransmitLength() const;

    /**
     * \brief Gets the maximum number of verify attempts.
     * \return The maximum number of verify attempts to be performed for this secured PDU.
     */
    std::uint16_t GetMaxVerifyAttempts() const;

    /**
     * \brief Gets the workspace for MAC operations.
     * \return A span providing access to continuous memory that can be used for MAC operations.
     * \note Has to be sufficiently sized to fit the whole MAC (i.e. the complete authenticator).
     */
    ara::crypto::Span<std::uint8_t> GetMacWorkspace();

private:
    /**
     * \brief PDU data ID.
     */
    DataId dataID_;

    /**
     * \brief MAC crypto primitive.
     */
    ara::crypto::crypt::Signer& signer_;

    /**
     * \brief MAC crypto primitive.
     */
    ara::crypto::crypt::Verifier& verifier_;

    /**
     * \brief Current freshness.
     */
    std::unique_ptr<FreshnessSource> freshness_;

    /**
     * \ brief MAC buffer - vector
     */
    std::vector<std::uint8_t> mac_buffer_;

    /**
     * \brief MAC buffer.
     */
    ara::crypto::Span<std::uint8_t> mac_workspace_;

    /**
     * \brief The length in bit of the authenticator.
     */
    std::uint16_t auth_length_;

    /**
     * \brief The length in bit of the authenticator to transmit. Must be truncated, if longer.
     */
    std::uint16_t auth_transmit_length_;

    /**
     * \brief The length in bit of the freshness to transmit. Must be truncated, if longer.
     */
    std::uint8_t fresh_transmit_length_;

    /**
     * \brief The maximum number of verify attemps before dropping a PDU.
     */
    std::uint16_t max_verify_attempts_;
};

}  // namespace secoc
}  // namespace com
}  // namespace ara

#endif  // LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_PDU_CONTEXT_H_
