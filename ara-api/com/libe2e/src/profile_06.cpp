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

#include <apd/crc/crc.h>
#include <ara/com/e2e/profile_06.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile06
{

Config::Config(uint32_t curDataId,
    uint16_t curMinDataLength,
    uint16_t curMaxDataLength,
    uint16_t curMaxDeltaCounter,
    uint16_t curOffset)
    : dataId{curDataId}
    , minDataLength{curMinDataLength}
    , maxDataLength{curMaxDataLength}
    , maxDeltaCounter{curMaxDeltaCounter}
    , offset{curOffset}
{
    if (offset > (maxDataLength - Profile06::headerLength)) {
        throw std::invalid_argument{"Wrong configuration of E2E profile 6: Invalid offset"};
    }
    if (minDataLength < Profile06::headerLength || minDataLength > Profile06::maxCrcProtectedDataLength) {
        throw std::invalid_argument{"Wrong configuration of E2E profile 6: Invalid minDataLength"};
    }
    if (maxDataLength > Profile06::maxCrcProtectedDataLength) {
        throw std::invalid_argument{"Wrong configuration of E2E profile 6: Invalid maxDataLength"};
    }
    if (maxDataLength < minDataLength) {
        throw std::invalid_argument{"Wrong configuration of E2E profile 6: maxDataLength less than minDataLength"};
    }
}

uint16_t Profile06::ComputeCrc(const Config& config, const apd::crc::Buffer& buffer) noexcept
{
    using apd::crc::CRC;
    uint16_t crc;
    if (config.offset > 0) {
        crc = CRC::CalculateCRC16(apd::crc::BufferView{buffer, config.offset});
        crc = CRC::CalculateCRC16(
            apd::crc::BufferView{buffer, static_cast<uint32_t>(config.offset) + 2, buffer.size()}, false, crc);
    } else {
        crc = CRC::CalculateCRC16(
            apd::crc::BufferView{buffer, static_cast<uint32_t>(config.offset) + 2, buffer.size()});
    }

    apd::crc::Buffer tmpBuffer;
    tmpBuffer.push_back(static_cast<uint8_t>((config.dataId & 0xFF00U) >> 8U));
    crc = CRC::CalculateCRC16(apd::crc::BufferView{tmpBuffer}, false, crc);

    tmpBuffer.clear();
    tmpBuffer.push_back(static_cast<uint8_t>(config.dataId & 0xFFU));
    crc = CRC::CalculateCRC16(apd::crc::BufferView{tmpBuffer}, false, crc);
    return crc;
}

bool Profile06::IsBufferLengthValid(const Config& config, const apd::crc::Buffer& buffer) noexcept
{
    return (config.minDataLength <= buffer.size() && buffer.size() <= config.maxDataLength);
}
}  // namespace profile06
}  // namespace profile
}  // namespace com
}  // namespace ara
