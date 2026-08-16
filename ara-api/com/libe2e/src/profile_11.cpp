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
#include <ara/com/e2e/profile_11.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile11
{

Config::Config(uint16_t curCounterOffset,
    uint16_t curCrcOffset,
    uint16_t curDataId,
    DataIdMode curDataIdMode,
    uint16_t curDataIdNibbleOffset,
    uint16_t curDataLength,
    uint8_t curMaxDeltaCounter)
    : counterOffset{curCounterOffset}
    , crcOffset{curCrcOffset}
    , dataId{curDataId}
    , dataIdMode{curDataIdMode}
    , dataIdNibbleOffset{curDataIdNibbleOffset}
    , dataLength{curDataLength}
    , maxDeltaCounter{curMaxDeltaCounter}
{
    /// @uptrace{SWS_CM_90402, ac5c9760109c5970a8359b1980fca28cbbd233e3}
    static constexpr uint8_t maxLength{240U};
    if (dataLength > maxLength) {
        throw std::invalid_argument{"Wrong E2E configuration of profile 11: data length is greater than 240."};
    }
}

uint8_t Profile11::ComputeCrc(const Config& config, const apd::crc::Buffer& buffer) noexcept
{
    using apd::crc::CRC;

    uint8_t computedCrc;
    if (config.dataIdMode == DataIdMode::LOWER_12_BIT) {
        apd::crc::Buffer tmpBuf{{static_cast<uint8_t>(config.dataId & 0x00FFU)}};
        computedCrc = CRC::CalculateCRC8(apd::crc::BufferView{tmpBuf});
        tmpBuf = apd::crc::Buffer{{0U}};
        computedCrc = CRC::CalculateCRC8(apd::crc::BufferView{tmpBuf}, false, computedCrc);
    } else {
        apd::crc::Buffer tmpBuf{{static_cast<uint8_t>(config.dataId & 0x00FFU)}};
        computedCrc = CRC::CalculateCRC8(apd::crc::BufferView{tmpBuf});
        tmpBuf = apd::crc::Buffer{{static_cast<uint8_t>((config.dataId >> 8) & 0xFFU)}};
        computedCrc = CRC::CalculateCRC8(apd::crc::BufferView{tmpBuf}, false, computedCrc);
    }

    // FIXME: is real data length is config.dataLength or config.dataLength + config.crcOffset?
    if (config.crcOffset > 0) {
        computedCrc = CRC::CalculateCRC8(apd::crc::BufferView{buffer, config.crcOffset}, false, computedCrc);
        if (config.dataLength > config.crcOffset) {
            computedCrc = CRC::CalculateCRC8(
                apd::crc::BufferView{buffer, static_cast<uint32_t>(config.crcOffset) + 1, config.dataLength},
                false,
                computedCrc);
        }
    } else {
        computedCrc = CRC::CalculateCRC8(apd::crc::BufferView{buffer, 1, config.dataLength}, false, computedCrc);
    }
    return (computedCrc ^ 0xFF);
}

uint8_t Profile11::CalculateDataIdNibble(uint16_t dataId) noexcept
{
    return static_cast<uint8_t>((dataId & 0x0F00U) >> 8U);
}

bool Profile11::IsBufferLengthValid(const Config& config, const apd::crc::Buffer& buffer) noexcept
{
    return (buffer.size() == config.dataLength);
}
}  // namespace profile11
}  // namespace profile
}  // namespace com
}  // namespace ara
