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
#include <utility>

#include <ara/com/e2e/protector_04.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile04
{

Protector::Protector(Config cfg)
    : config{std::move(cfg)}
    , counter{0U}
    , protectMutex{}
{ }

/// @uptrace{SWS_CM_90433, 63a16e074cc083514b1a8b516821b41b02be59ac}
void Protector::Protect(apd::crc::Buffer& buffer)
{
    if (Profile04::IsBufferLengthValid(config, buffer)) {
        WriteLength(buffer, static_cast<uint16_t>(buffer.size()));
        uint16_t currentCounter = [this]() -> uint16_t {
            std::lock_guard<std::mutex> lock(protectMutex);
            uint16_t tmpValue{counter};
            IncrementCounter();
            return tmpValue;
        }();
        WriteCounter(buffer, currentCounter);
        WritedataId(buffer, config.dataId);
        uint32_t computedCRC = Profile04::ComputeCrc(config, buffer);
        WriteCrc(buffer, computedCRC);
    } else {
        throw std::out_of_range{"Length of the buffer is invalid."};
    }
}

/// @uptrace{SWS_CM_90433, 63a16e074cc083514b1a8b516821b41b02be59ac}
void Protector::WriteLength(apd::crc::Buffer& buffer, uint16_t length) noexcept
{
    buffer[config.headerOffset] = static_cast<uint8_t>(length >> 8U);
    buffer[config.headerOffset + 1U] = static_cast<uint8_t>(length);
}

/// @uptrace{SWS_CM_90433, 63a16e074cc083514b1a8b516821b41b02be59ac}
void Protector::WriteCounter(apd::crc::Buffer& buffer, uint16_t currentCounter) noexcept
{
    buffer[config.headerOffset + 2U] = static_cast<uint8_t>(currentCounter >> 8U);
    buffer[config.headerOffset + 3U] = static_cast<uint8_t>(currentCounter);
}

/// @uptrace{SWS_CM_90433, 63a16e074cc083514b1a8b516821b41b02be59ac}
void Protector::WritedataId(apd::crc::Buffer& buffer, uint32_t dataId) noexcept
{
    buffer[config.headerOffset + 4U] = static_cast<uint8_t>(dataId >> 24U);
    buffer[config.headerOffset + 5U] = static_cast<uint8_t>(dataId >> 16U);
    buffer[config.headerOffset + 6U] = static_cast<uint8_t>(dataId >> 8U);
    buffer[config.headerOffset + 7U] = static_cast<uint8_t>(dataId);
}

/// @uptrace{SWS_CM_90433, 63a16e074cc083514b1a8b516821b41b02be59ac}
void Protector::WriteCrc(apd::crc::Buffer& buffer, uint32_t computedCRC) noexcept
{
    buffer[config.headerOffset + 8U] = static_cast<uint8_t>(computedCRC >> 24U);
    buffer[config.headerOffset + 9U] = static_cast<uint8_t>(computedCRC >> 16U);
    buffer[config.headerOffset + 10U] = static_cast<uint8_t>(computedCRC >> 8U);
    buffer[config.headerOffset + 11U] = static_cast<uint8_t>(computedCRC);
}

/// @uptrace{SWS_CM_90433, 63a16e074cc083514b1a8b516821b41b02be59ac}
void Protector::IncrementCounter() noexcept
{
    ++counter;
}
}  // namespace profile04
}  // namespace profile
}  // namespace com
}  // namespace ara
