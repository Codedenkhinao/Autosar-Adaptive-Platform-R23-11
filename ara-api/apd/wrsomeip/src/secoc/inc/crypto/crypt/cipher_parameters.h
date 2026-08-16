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

#ifndef LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_CIPHER_PARAMETERS_H_
#define LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_CIPHER_PARAMETERS_H_

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/
#include <crypto/span.h>

namespace ara
{
namespace crypto
{
namespace crypt
{

/**
 * \brief Enumeration of algorithm flags.
 */
enum class AlgorithmFlags
{
    /**
     * \brief No optimization preferences.
     */
    kNone,
    /**
     * \brief Optimize for latency.
     */
    kLatency,
    /**
     * \brief Optimize for processing in the background.
     */
    kBackground
};

/**
 * \brief Interface for ciphers.
 */
class CipherParameters
{
public:
    /**
     * \brief Destructor.
     */
    virtual ~CipherParameters() = default;

    /**
     * \brief Retrieve the setting to indicate optimization requests for the execution of an algorithm.
     * \return Setting for optimization.
     */
    virtual AlgorithmFlags GetFlags() const = 0;

    /**
     * \brief Retrieve the setting to indicate optimization requests for the execution of an algorithm.
     * \return Setting for optimization.
     */
    virtual ara::crypto::Span<uint8_t> const& GetNonceIV() const = 0;

    // virtual AsyncProcessor* GetAsyncProcessor() = 0;
};

}  // namespace crypt
}  // namespace crypto
}  // namespace ara

#endif  // LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_CIPHER_PARAMETERS_H_
