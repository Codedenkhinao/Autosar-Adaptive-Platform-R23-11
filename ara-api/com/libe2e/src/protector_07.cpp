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

#include <ara/com/e2e/protector_07.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile07
{

Protector::Protector(Config cfg)
    : config{std::move(cfg)}
    , counter{0U}
    , protectMutex{}
{ }

void Protector::Protect(apd::crc::Buffer& buffer)
{
    if (Profile07::IsBufferLengthValid(config, buffer)) {
        WriteLength(buffer, static_cast<uint32_t>(buffer.size()));
        uint32_t currentCounter = [this]() -> uint32_t {
            std::lock_guard<std::mutex> lock(protectMutex);
            uint32_t tmpCounter{counter};
            IncrementCounter();
            return tmpCounter;
        }();
        WriteCounter(buffer, currentCounter);
        WriteDataId(buffer, config.dataId);
        uint64_t computedCrc = Profile07::ComputeCrc(config, buffer);
        WriteCrc(buffer, computedCrc);
    } else {
        throw std::out_of_range{"Length of the buffer is invalid."};
    }
}

void Protector::WriteLength(apd::crc::Buffer& buffer, uint32_t length) const noexcept
{
    buffer[config.offset + 8U] = static_cast<uint8_t>((length & 0xFF000000U) >> 24U);
    buffer[config.offset + 9U] = static_cast<uint8_t>((length & 0xFF0000U) >> 16U);
    buffer[config.offset + 10U] = static_cast<uint8_t>((length & 0xFF00U) >> 8U);
    buffer[config.offset + 11U] = static_cast<uint8_t>(length & 0xFFU);
}

void Protector::WriteCounter(apd::crc::Buffer& buffer, uint32_t currentCounter) const noexcept
{
    buffer[config.offset + 12U] = static_cast<uint8_t>((currentCounter & 0xFF000000U) >> 24U);
    buffer[config.offset + 13U] = static_cast<uint8_t>((currentCounter & 0xFF0000U) >> 16U);
    buffer[config.offset + 14U] = static_cast<uint8_t>((currentCounter & 0xFF00U) >> 8U);
    buffer[config.offset + 15U] = static_cast<uint8_t>(currentCounter & 0xFFU);
}

void Protector::WriteDataId(apd::crc::Buffer& buffer, uint32_t dataId) const noexcept
{
    buffer[config.offset + 16U] = static_cast<uint8_t>((dataId & 0xFF000000U) >> 24U);
    buffer[config.offset + 17U] = static_cast<uint8_t>((dataId & 0xFF0000U) >> 16U);
    buffer[config.offset + 18U] = static_cast<uint8_t>((dataId & 0xFF00U) >> 8U);
    buffer[config.offset + 19U] = static_cast<uint8_t>(dataId & 0xFFU);
}

void Protector::WriteCrc(apd::crc::Buffer& buffer, uint64_t crc) const noexcept
{
    buffer[config.offset] = static_cast<uint8_t>((crc & 0xFF00000000000000U) >> 56U);
    buffer[config.offset + 1U] = static_cast<uint8_t>((crc & 0xFF000000000000U) >> 48U);
    buffer[config.offset + 2U] = static_cast<uint8_t>((crc & 0xFF0000000000U) >> 40U);
    buffer[config.offset + 3U] = static_cast<uint8_t>((crc & 0xFF00000000U) >> 32U);
    buffer[config.offset + 4U] = static_cast<uint8_t>((crc & 0xFF000000U) >> 24U);
    buffer[config.offset + 5U] = static_cast<uint8_t>((crc & 0xFF0000U) >> 16U);
    buffer[config.offset + 6U] = static_cast<uint8_t>((crc & 0xFF00U) >> 8U);
    buffer[config.offset + 7U] = static_cast<uint8_t>(crc & 0xFFU);
}

void Protector::IncrementCounter() noexcept
{
    ++counter;
}
}  // namespace profile07
}  // namespace profile
}  // namespace com
}  // namespace ara
