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
/// @brief Adaptive Autosar API for Crypto Stack

#ifndef LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_VERIFIER_H_
#define LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_VERIFIER_H_

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/

#include <crypto/span.h>
#include <crypto/crypt/keyed_primitive.h>
#include <crypto/crypt/cipher_parameters.h>

namespace ara
{
namespace crypto
{
namespace crypt
{

/**
 * \brief Interface for verifying (i.e. digital signature or MAC).
 */
class Verifier : public KeyedPrimitive
{

public:
    /**
     * \brief Destructor.
     */
    virtual ~Verifier() = default;

    /**
     * \brief Indicates start of processing of arbitrarily huge amounts of data in a streaming fashion.
     * \param parameters The parameters required to use the verifier. (e.g. nonce, IV, random)
     */
    virtual void Start(CipherParameters* parameters) = 0;

    /**
     * \brief Processes chunk of work in a streaming fashion.
     * \param input The input data to be transformed by the verifier.
     */
    virtual void Update(const ara::crypto::Span<uint8_t>& input) = 0;

    /**
     * \brief Indicates finish of processing data in a streaming fashion.
     * \param authenticator The original authenticator to verify against.
     * \param length You may define a lesser length to be compared in case of MAC truncation for example.
     * \return True if the verification succeeded, false otherwise.
     */
    virtual bool Finish(const ara::crypto::Span<uint8_t>& authenticator, std::size_t length = 0) = 0;

    /**
     * \brief Single call method processing small amounts of data.
     * \param input The input data to be transformed by the verifier.
     * \param authenticator The original authenticator to verify against.
     * \param length You may define a lesser length to be compared in case of MAC truncation for example.
     * \return True if the verification succeeded, false otherwise.
     */
    virtual bool Process(const ara::crypto::Span<uint8_t>& input,
        const ara::crypto::Span<uint8_t>& authenticator,
        std::size_t length = 0)
        = 0;
};

}  // namespace crypt
}  // namespace crypto
}  // namespace ara

#endif  // LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_VERIFIER_H_
