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

#ifndef ARA_TSYNC_TIME_PRECISION_MEASUREMENT_TYPE_H_
#define ARA_TSYNC_TIME_PRECISION_MEASUREMENT_TYPE_H_

#include <cstdint>

namespace ara
{
namespace tsync
{
/// @brief Structure with detailed data for precision measurement of the Time Slave.
/// @uptrace{SWS_TS_01400, f9cf0dc7c0e4e72f37df041f12acca138ffa9d4e}
struct TimePrecisionMeasurement final
{
    /// @brief Seconds of the Local Time Base directly after synchronization with the Global Time Base
    ///
    /// Range: 0..4294967295 (4 Byte)
    /// @uptrace{SWS_TS_01401, b9ab45617a671ff51560d71c709bfeb57ba43b20}
    std::uint32_t glbSeconds;

    /// @brief Nanoseconds of the Local Time Base directly after synchronization with the Global Time Base
    ///
    /// Range: 0..999999999 (4 Byte)
    /// @uptrace{SWS_TS_01402, 956fa87785f8471afed3b09f97d41b9d4b5427af}
    std::uint32_t glbNanoSeconds;

    /// @brief TimeBaseStatus Time Base Status of the Local Time Base directly after synchronization with the Global
    /// Time Base
    /// TIMEOUT 0x01            Bit 0 (LSB): 0x00: No Timeout on receiving Synchronisation Messages 0x01: Timeout on
    ///                                            receiving Synchronisation Messages.
    /// SYNC_TO_GATEWAY 0x04    Bit 2 0x00: Local Time Base is synchronous to Global Time Master.
    ///                               0x04: Local Time Base updates are based on a Time Gateway below the Global Time
    ///                                     Master.
    /// GLOBAL_TIME_BASE 0x08   Bit 3 0x00: Local Time Base is based on Local Time Base reference clock only (never
    ///                                     synchronized with Global Time Base)
    ///                               0x08: Local Time Base was at least synchronized with Global Time Base one time
    /// TIMELEAP_FUTURE 0x10    Bit 4 0x00: No leap into the future within the received time for Time Base
    ///                               0x10: Leap into the future within the received time for Time Base exceeds a
    ///                                     configured threshold
    /// TIMELEAP_PAST 0x20      Bit 5 0x00: No leap into the past within the received time for Time Base.
    ///                               0x20: Leap into the past within the received time for Time Base exceeds a
    ///                                     configured threshold.
    /// Description:
    /// Bit 1, 6, and 7 are always 0 (reserved for future usage).
    /// Variables of this type are used to express if and how a Local Time Base is synchronized to the Global Time
    /// Master. The type is a bitfield of individual status bits, although not every combination is possible, i.e. any
    /// of the bits TIMEOUT, TIMELEAP_FUTURE, TIMELEAP_PAST and SYNC_TO_GATEWAY can only be set if the GLOBAL_TIME_BASE
    /// bit is set.
    /// @uptrace{SWS_TS_01403, 36a84ebc7e4b983753c2633b455f4f0af4daf17d}
    std::uint8_t timeBaseStatus;

    /// @brief Least significant 32 bit of the Virtual Local Time directly after synchronization with the Global Time
    /// Base
    ///
    /// Range: 0..4294967295 (4 Byte)
    /// @traceid{SWS_TS_01404, 514859c18be7bcbb338462ed1cb551a5beb1dbd7}
    std::uint32_t virtualLocalTimeLow;

    /// @brief Calculated Rate Deviation directly after rate deviation measurement
    ///
    /// Range: 0..+-32000 (2 Byte)
    /// @traceid{SWS_TS_01405, f6b1623c63d6098dbbd570811d7f8f77fe320f10}
    std::int16_t rateDeviation;

    /// @brief Seconds of the Local Time Base directly before synchronization with the Global Time Base
    ///
    /// Range: 0..4294967295 (4 Byte)
    /// @traceid{SWS_TS_01406, cf4b9968e661fe8bd3b37c7f9fe08b64ad934d98}
    std::uint32_t locSeconds;

    /// @brief Nanoseconds of the Local Time Base directly before synchronization with the Global Time Base
    ///
    /// Range: 0..999999999 (4 Byte)
    /// @traceid{SWS_TS_01407, e6145a9cf4f7c6fac5e22ab16899942a05c79d37}
    std::uint32_t locNanoSeconds;

    /// @brief Current propagation delay in nanoseconds
    ///
    /// Range: 0..4294967295 (4 Byte)
    /// @traceid{SWS_TS_01408, be2de6d24fef708364f60d3baa29de61588f379f}
    std::uint32_t pathDelay;
};
}  // namespace tsync
}  // namespace ara

#endif  // ARA_TSYNC_TIME_PRECISION_MEASUREMENT_TYPE_H_
