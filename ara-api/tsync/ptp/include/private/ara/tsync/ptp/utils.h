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

#ifndef ARA_TSYNC_PTP_UTILS_H
#define ARA_TSYNC_PTP_UTILS_H

#include <cstring>
#include <cstdint>
#include <ctime>
#include <chrono>

namespace ara
{
namespace tsync
{
namespace ptp
{
/// @brief Checks if the the target machine is Little Endian or not
///
/// @returns True if Little Endian, otherwise false
inline bool isLittleEndian()
{
    std::uint16_t num = 1;
    return (*reinterpret_cast<std::uint8_t*>(&num) == 1);
}

/// @brief Converts std::chrono::duration to POSIX timespec
///
/// @param duration Duration in nanoseconds
/// @returns The input duration as a POSIX Timespec struct
inline timespec DurationToTimeSpec(std::chrono::nanoseconds duration)
{
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
    duration -= seconds;
    return timespec{static_cast<std::int32_t>(seconds.count()), static_cast<std::int32_t>(duration.count())};
}

/// @brief Converts POSIX timespec to std::chrono::duration
///
/// @param ts Timespec
/// @returns The input timespec as a chrono duration (in nanoseconds)
inline std::chrono::nanoseconds TimespecToDuration(timespec ts)
{
    auto duration = std::chrono::seconds{ts.tv_sec} + std::chrono::nanoseconds{ts.tv_nsec};
    return std::chrono::duration_cast<std::chrono::nanoseconds>(duration);
}

/// @brief Copies the bytes in the source buffer to the destination buffer
/// in Network byte order
///
/// @param dest Destination buffer
/// @param src Source buffer
/// @param count Number of bytes to copy
template <typename T>
void MemcpyNetworkToHost(T* dest, const void* src, std::size_t count)
{
    // reinterpret as byte
    std::uint8_t* dest_byte_ptr = reinterpret_cast<std::uint8_t*>(dest);
    const std::uint8_t* src_byte_ptr = reinterpret_cast<const std::uint8_t*>(src);
    if (isLittleEndian()) {
        // advance pointer to last byte in count range
        dest_byte_ptr += count - 1;
        // write first network byte to last host byte a.s.o
        while (count-- > 0) {
            *(dest_byte_ptr--) = *(src_byte_ptr++);
        }
    } else {
        std::memcpy(dest_byte_ptr, src_byte_ptr, count);
    }
}

/// @brief Copies the bytes in the source buffer to the destination buffer
/// in Host byte order
///
/// @param dest Destination buffer
/// @param src Source buffer
/// @param count Number of bytes to copy
template <typename T>
void MemcpyHostToNetwork(T* dest, const void* src, std::size_t count)
{
    MemcpyNetworkToHost<T>(dest, src, count);
}

} /* namespace ptp */
} /* namespace tsync */
} /* namespace ara */

#endif  // ARA_TSYNC_PTP_UTILS_H
