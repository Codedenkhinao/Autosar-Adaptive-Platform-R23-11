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

#include <stdexcept>

#include <apd/crc/crc.h>
#include <ara/com/e2e/profile_07.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile07
{

Config::Config(uint32_t curDataId,
    uint32_t curMaxDataLength,
    uint32_t curMinDataLength,
    uint32_t curMaxDeltaCounter,
    uint32_t curOffset)
    : dataId{curDataId}
    , maxDataLength{curMaxDataLength}
    , minDataLength{curMinDataLength}
    , maxDeltaCounter{curMaxDeltaCounter}
    , offset{curOffset}
{
    static constexpr uint8_t minLength = 18U;
    if (offset > (maxDataLength - minLength)) {
        std::invalid_argument{"Wrong E2E configuration of profile 07: invalid offset value."};
    }
    if (minDataLength < minLength || minDataLength > maxDataLength) {
        std::invalid_argument{"Wrong E2E configuration of profile 07: min or max data length are invalid"};
    }
}

uint64_t Profile07::ComputeCrc(const Config& config, const apd::crc::Buffer& buffer) noexcept
{
    using apd::crc::CRC;
    uint64_t crc = 0xFFFFFFFFFFFFFFFFU;
    if (config.offset > 0U) {
        crc = CRC::CalculateCRC64(apd::crc::BufferView{buffer, 0U, config.offset});
        crc = CRC::CalculateCRC64(apd::crc::BufferView{buffer, config.offset + 8U, buffer.size()}, false, crc);
    } else {
        crc = CRC::CalculateCRC64(apd::crc::BufferView{buffer, config.offset + 8U, buffer.size()}, true, crc);
    }
    return crc;
}

bool Profile07::IsBufferLengthValid(const Config& config, const apd::crc::Buffer& buffer) noexcept
{
    return ((config.minDataLength <= buffer.size()) && (buffer.size() <= config.maxDataLength));
}
}  // namespace profile07
}  // namespace profile
}  // namespace com
}  // namespace ara
