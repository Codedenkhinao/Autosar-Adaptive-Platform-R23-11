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
#include <ara/com/e2e/profile_22.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile22
{

Config::Config(uint16_t curDataId,
    const ara::core::Array<std::uint8_t, 16>& curDataIdList,
    uint16_t curDataLength,
    uint8_t curMaxDeltaCounter,
    uint16_t curOffset)
    : dataId{curDataId}
    , dataIdList{curDataIdList}
    , dataLength{curDataLength}
    , maxDeltaCounter{curMaxDeltaCounter}
    , offset{curOffset}
{
    static constexpr uint8_t maxLength{255U};
    if (dataLength + 1 > maxLength) {
        throw std::invalid_argument{"Wrong E2E configuration of profile 22: data length is greater than 256."};
    }
}

uint8_t Profile22::ComputeCrc(const Config& config, const apd::crc::Buffer& buffer, uint8_t counter) noexcept
{
    using apd::crc::CRC;
    uint8_t computedCrc;
    if (config.offset > 0) {
        computedCrc = CRC::CalculateCRC8H2F(apd::crc::BufferView{buffer, config.offset});
        if (config.dataLength > config.offset) {
            computedCrc = CRC::CalculateCRC8H2F(
                apd::crc::BufferView{buffer, static_cast<size_t>(config.offset + 1), config.dataLength},
                false,
                computedCrc);
        }
    } else {
        computedCrc = CRC::CalculateCRC8H2F(apd::crc::BufferView{buffer, 1, config.dataLength});
    }

    apd::crc::Buffer tmpBuf{{static_cast<uint8_t>(config.dataIdList[counter])}};
    computedCrc = CRC::CalculateCRC8H2F(apd::crc::BufferView{tmpBuf}, false, computedCrc);
    return computedCrc;
}

bool Profile22::IsBufferLengthValid(const Config& config, const apd::crc::Buffer& buffer) noexcept
{
    return (buffer.size() == config.dataLength);
}
}  // namespace profile22
}  // namespace profile
}  // namespace com
}  // namespace ara
