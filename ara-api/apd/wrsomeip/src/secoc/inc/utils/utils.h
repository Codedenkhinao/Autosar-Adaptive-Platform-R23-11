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

#ifndef LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_UTILS_H_
#define LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_UTILS_H_

#include <iostream>
#include <array>
#include <cstdint>

#include <crypto/span.h>
#include "../data_id.h"

namespace ara
{
namespace com
{
namespace secoc
{

template <typename T>
T lengthInBitToByte(T s)
{
    if (s % 8 == 0) {
        return (s / 8);
    } else {
        return (s / 8) + 1;
    }
}

inline ara::crypto::Span<std::uint8_t> SerializeDataIDToSpan(const DataId& dataID,
    std::array<uint8_t, 8u>& dataID_array)
{
    std::uint8_t dataID_byte_length = lengthInBitToByte<std::uint8_t>(dataID.length);
    dataID_array.fill(0);
    for (uint16_t i = dataID_byte_length; i > 0u; i--) {
        dataID_array[dataID_byte_length - i] = static_cast<uint8_t>(dataID.value >> ((i - 1) * 8));
    }
    return ara::crypto::Span<std::uint8_t>(dataID_array.data(), dataID_byte_length);
}

#if TRACE_ENABLED
/** Simple trace macro which adds file and line information */
#    define TRACE(x) std::cout << __FILE__ << ":" << __LINE__ << ": " << x << std::endl;
#    pragma message("Tracing active!")
#else
/** Disabled trace macro */
#    define TRACE(x)
#endif

}  // namespace secoc
}  // namespace com
}  // namespace ara

#endif  // LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_UTILS_H_
