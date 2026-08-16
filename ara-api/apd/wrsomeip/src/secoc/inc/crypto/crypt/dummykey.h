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

#ifndef LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_DUMMYKEY_H_
#define LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_DUMMYKEY_H_

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/
#include <stdint.h>

#include <crypto/span.h>
#include <crypto/crypt/key.h>

namespace ara
{
namespace crypto
{
namespace crypt
{

/**
 * \brief Common Virtual Interface for Keys.
 */
class DummyKey : public Key
{

    uint32_t dummyKeyId;
    KeyUsage dummyKeyUsage;
    KeyProtection dummyKeyProtection;
    std::size_t dummyKeySize;
    KeyType dummyKeyType;
    uint8_t dummyKeyValue;

public:
    DummyKey();
    /**
     * \brief Destructor.
     */
    virtual ~DummyKey();

    /**
     * \brief Get the identifier associated with this key.
     * \return The identification number of this key.
     */
    uint32_t GetId() const;

    /**
     * \brief Return information on what this key may be used for.
     * \return The key usage.
     */
    KeyUsage GetUsage() const;

    /**
     * \brief Return information on what the restrictions for handling the key are.
     * \return The key protection flags.
     */
    virtual KeyProtection GetProtection() const;

    /**
     * \brief Return the key size in bits.
     * \return The key size in bits.
     */
    virtual std::size_t GetSize() const;

    /**
     * \brief Return the type of the key.
     * \return The key type.
     */
    virtual KeyType GetType() const;

    uint8_t GetKeyValue() const;
};

}  // namespace crypt
}  // namespace crypto
}  // namespace ara

#endif  // LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_DUMMYKEY_H_
