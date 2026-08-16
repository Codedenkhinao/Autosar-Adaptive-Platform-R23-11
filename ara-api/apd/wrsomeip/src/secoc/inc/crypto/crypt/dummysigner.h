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

#ifndef LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_SIGNER_DUMMY_H_
#define LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_SIGNER_DUMMY_H_

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/

#include <vector>
#include <mutex>
#include <crypto/span.h>
#include <crypto/crypt/keyed_primitive.h>
#include <crypto/crypt/cipher_parameters.h>
#include <crypto/crypt/signer.h>
#include <crypto/crypt/dummykey.h>

namespace ara
{
namespace crypto
{
namespace crypt
{

/**
 * \brief Interface for signing (i.e. digital signature or MAC).
 */
class DummySigner : public Signer
{

    const DummyKey tempKey;
    std::vector<uint8_t> bufferForProcessing;
    std::vector<uint8_t> secPdu;
    std::mutex bufferLock;

public:
    /**
     * \brief Destructor.
     */
    ~DummySigner();

    /**
     * \brief Gets the size of the tag produced by the signer.
     * \return The size of the resulting tag.
     */
    std::size_t GetTagSize() const;

    /**
     * \brief Indicates start of processing of arbitrarily huge amounts of data in a streaming fashion.
     * \param parameters The parameters required to use the signer. (e.g. nonce, IV, random)
     */
    void Start(CipherParameters* parameters);

    /**
     * \brief Processes chunk of work in a streaming fashion.
     * \param input The input data to be transformed by the signer.
     */
    void Update(const ara::crypto::Span<uint8_t>& input);

    /**
     * \brief Indicates finish of processing data in a streaming fashion.
     * \param output The final output data from the transformation of the signer (i.e. the digital signature or the MAC
     * tag).
     */
    void Finish(ara::crypto::Span<uint8_t>& output);

    /**
     * \brief Single call method processing small amounts of data.
     * \param input The input data to be transformed by the signer.
     * \param output The output data from the transformation of the signer (i.e. the digital signature or the MAC tag).
     */
    void Process(const ara::crypto::Span<uint8_t>& input, ara::crypto::Span<uint8_t>& output);

    Key const& GetKey() const;
};

}  // namespace crypt
}  // namespace crypto
}  // namespace ara

#endif  // LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_SIGNER_H_
