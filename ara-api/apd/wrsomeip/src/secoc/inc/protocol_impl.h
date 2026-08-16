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

#ifndef LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_PROTOCOL_IMPL_H_
#define LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_PROTOCOL_IMPL_H_

#include <cstdint>

#include "protocol.h"
#include "pdu_context.h"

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

class ProtocolImpl : public Protocol
{

public:
    ProtocolImpl();
    ~ProtocolImpl();

    /**
     * \brief Used to provide storage for authenticators.
     */
    using MacWorkspace = ara::crypto::Span<std::uint8_t>;

    /**
     * \brief Performs SecOC authentication on the given authentic PDU using the given context.
     * \param[in] authentic_pdu The authentic PDU to perform authentication on.
     * \param[in] context The PDU context corresponding to the given PDUs data id.
     * \param[out] secured_pdu The secured PDU container to be filled with the result.
     *             Has to be sufficiently sized to fit the secured PDU.
     * \return  An std::error_code providing information about the outcome of the
     * operation.
     *
     *          Note: the data will only be valid if the error code equals to FALSE, i.e.
     *
     *          if (!error_code) {
     *            // secured PDU valid
     *          }
     */
    std::error_code Authenticate(const AuthenticPdu& authentic_pdu, PduContext& context, SecuredPdu& secured_pdu) const;

    /**
     * \brief Performs SecOC verification on the given secure PDU using the given context.
     * \param[in] secured_pdu The secure PDU to perform verification on.
     * \param[in] context The PDU context corresponding to the given PDUs data id.
     * \param[out] authentic_pdu The authentic PDU container to be filled with the result.
                   Has to be sufficiently sized to fit the authentic PDU.
     * \return An std::error_code providing information about the outcome of the operation.
     * \sa ProtocolImpl#Authenticate
     */
    std::error_code Verify(const SecuredPdu& secured_pdu, PduContext& context, AuthenticPdu& authentic_pdu) const;

protected:
    /**
     * \brief Implements SecOC authentication on the given authentic PDU using the given context.
     * \param[in] authentic_pdu The authentic PDU to perform authentication on.
     * \param[in] context The PDU context corresponding to the given PDUs data id.
     * \param[out] secured_pdu The secured PDU container to be filled with the result.
     *             Has to be sufficiently sized to fit the secured PDU.
     * \return  An std::error_code providing information about the outcome of the
     * operation.
     *
     *          Note: the data will only be valid if the error code equals to FALSE, i.e.
     *
     *          if (!error_code) {
     *            // secured PDU valid
     *          }
     */
    std::error_code AuthInternal(const AuthenticPdu& authentic_pdu, PduContext& context, SecuredPdu& secured_pdu) const;

    /**
     * \brief Implements SecOC verification on the given secure PDU using the given context.
     * \param[in] secured_pdu The secure PDU to perform verification on.
     * \param[in] context The PDU context corresponding to the given PDUs data id.
     * \param[out] authentic_pdu The authentic PDU container to be filled with the result.
                   Has to be sufficiently sized to fit the authentic PDU.
     * \return An std::error_code providing information about the outcome of the operation.
     */
    std::error_code VerifyInternal(const SecuredPdu& secured_pdu,
        PduContext& context,
        AuthenticPdu& authentic_pdu) const;

    /**
     * \brief Creates sPDU = dataID + aPDU + (truncated) freshness + (truncated) authenticator.
     */
    std::error_code CreateSecuredPdu(const AuthenticPdu& authentic_pdu,
        const MacWorkspace& mac_ws,
        const PduContext& context,
        SecuredPdu& secured_pdu) const;

    /**
     * \brief Parse Secured Pdu.
     * \param[in] secured_pdu The secured PDU to perform verification on.
     * \param[in] context The provided context.
     * \param[out] authentic_pdu The parsed authentic pdu.
     * \param[out] rx_mac The parsed MAC.
     * \param[out] freshness The parsed freshness.
     */
    std::error_code ParseSecuredPdu(const SecuredPdu& secured_pdu,
        const PduContext& context,
        AuthenticPdu& authentic_pdu,
        ara::crypto::Span<std::uint8_t>& rx_mac,
        uint64_t& freshness) const;
};

}  // namespace secoc
}  // namespace com
}  // namespace ara

#endif  // LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_PROTOCOL_IMPL_H_
