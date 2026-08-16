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

/**
 * @brief   Helper functions to access single bytes of various data types
 * @note    Project: Adaptive Platform Test Applications
 * @ingroup DiagnosticTester
 */

#ifndef LIB_LIBDMCOMMON_INCLUDE_COMMON_MULTI_BYTE_TYPE_H_
#define LIB_LIBDMCOMMON_INCLUDE_COMMON_MULTI_BYTE_TYPE_H_

#include <stdexcept>

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DIAGNOSTICS
{

/**
 * @brief Return a single byte of the stored value_ .
 *
 * @param byte_offset The offset of the byte to return. byte_offset == 0 denotes the lowest byte.
 * @returns The byte from value_ denoted by byte_offset.
 */
template <typename T>
uint8_t GetByte(const T& value, size_t byte_offset)
{
    if (byte_offset >= sizeof(T)) {
        throw std::out_of_range("MultiByteType byte_offset out of range");
    }
    return ((value >> byte_offset * 8) & 0xFF);
}

/**
 * @brief Set the byte at the given offset to the given value.
 *
 * @param value Reference to the value to modify.
 * @param byte_value The new value to store.
 * @param byte_offset The offset to store the new value at. byte_offset == 0 denotes the lowest byte.
 */
template <typename T>
void SetByte(T& value, const uint8_t byte_value, const size_t byte_offset)
{  // NOLINT - copied from AUTOSAR
    if (byte_offset >= sizeof(T)) {
        throw std::out_of_range("MultiByteType byte_offset out of range");
    }

    T clear_mask(0);
    clear_mask = (0xFF << (byte_offset * 8));
    clear_mask = ~clear_mask;
    value &= clear_mask;

    T temp(byte_value);
    temp <<= byte_offset * 8;
    value |= temp;
}

} /* namespace DIAGNOSTICS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */

#endif /* LIB_LIBDMCOMMON_INCLUDE_COMMON_MULTI_BYTE_TYPE_H_ */
