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

#ifndef LIB_LIBSECOC_COMMON_INCLUDE_ARA_COM_SECOC_ERROR_CODE_H_
#define LIB_LIBSECOC_COMMON_INCLUDE_ARA_COM_SECOC_ERROR_CODE_H_

#include <string>
#include <system_error>

namespace ara
{
namespace com
{
namespace secoc
{

/**
 * Provides meaningful error codes to the library user.
 */
enum class SecocErrc
{
    Busy = 1,
    VerificationFailed,
    AuthenticationFailed,
    MaxVerifyAttemptsReached,
    FreshnessError,
    CryptoError,
    OutOfMemory,
    Timeout
};

/**
 * \brief Creates an std::error_code from the the given enumeration value.
 * \param errc A \sa SecocErrc value representing an error code.
 * \return The std::error_code corresponding the given errc.
 */
std::error_code make_error_code(ara::com::secoc::SecocErrc errc);

}  // namespace secoc
}  // namespace com
}  // namespace ara

/**
 * \brief "Register" by specializing the type trait for our error code
 */
namespace std
{
template <>
struct is_error_code_enum<ara::com::secoc::SecocErrc> : true_type
{ };
}  // namespace std

#endif  // LIB_LIBSECOC_COMMON_INCLUDE_ARA_COM_SECOC_ERROR_CODE_H_
