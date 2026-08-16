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

#ifndef LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_KEY_H_
#define LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_KEY_H_

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/
#include <stdint.h>

#include <crypto/span.h>

namespace ara
{
namespace crypto
{
namespace crypt
{

#define CKI_BIT(n) (1 << (n))

/**
 * \brief Enum of key usages.
 */
enum class KeyUsage : uint32_t
{
    kEncrypt = CKI_BIT(1),
    kDecrypt = CKI_BIT(2),
    kSign = CKI_BIT(3),
    kVerify = CKI_BIT(4),
    kExchange = CKI_BIT(5),
    kDerive = CKI_BIT(6),
    kProvision = CKI_BIT(7),
    kMigration = CKI_BIT(8)
};

/**
 * \brief Enum of key protection flags.
 */
enum class KeyProtection : uint8_t
{
    kExternal = CKI_BIT(1),
    kExportable = CKI_BIT(2),
    kImportable = CKI_BIT(3),
    kUnprotected = CKI_BIT(4)
};

/**
 * \brief Enum of key types.
 */
enum class KeyType : uint8_t
{
    kSymmetric,
    kRsa,
    kDh,
    kEccNisTp256,
    kEccNisTp384,
    kEccNisTp521,
    kEccEd25519,
    kEccX25519,
    kEccEd448,
    kEccX448
};

/**
 * \brief Common Virtual Interface for Keys.
 */
class Key
{
public:
    /**
     * \brief Destructor.
     */
    virtual ~Key() = default;

    /**
     * \brief Get the identifier associated with this key.
     * \return The identification number of this key.
     */
    virtual uint32_t GetId() const = 0;

    /**
     * \brief Return information on what this key may be used for.
     * \return The key usage.
     */
    virtual KeyUsage GetUsage() const = 0;

    /**
     * \brief Return information on what the restrictions for handling the key are.
     * \return The key protection flags.
     */
    virtual KeyProtection GetProtection() const = 0;

    /**
     * \brief Return the key size in bits.
     * \return The key size in bits.
     */
    virtual std::size_t GetSize() const = 0;

    /**
     * \brief Return the type of the key.
     * \return The key type.
     */
    virtual KeyType GetType() const = 0;
};

}  // namespace crypt
}  // namespace crypto
}  // namespace ara

#endif  // LIB_CRYPTOSTACK_INCLUDE_ARA_CRYPTO_MODELED_CRYPT_KEY_H_
