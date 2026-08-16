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

#include <ara/com/e2e/protector_06.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile06
{

Protector::Protector(Config cfg)
    : config{std::move(cfg)}
    , counter{0U}
    , protectMutex{}
{ }

void Protector::Protect(apd::crc::Buffer& buffer)
{
    if (Profile06::IsBufferLengthValid(config, buffer)) {
        WriteLength(buffer, static_cast<uint16_t>(buffer.size()));
        uint8_t currentCounter = [this]() -> uint8_t {
            std::lock_guard<std::mutex> lock(protectMutex);
            uint8_t tmpValue{counter};
            IncrementCounter();
            return tmpValue;
        }();
        WriteCounter(buffer, currentCounter);
        uint16_t computedCRC{Profile06::ComputeCrc(config, buffer)};
        WriteCrc(buffer, computedCRC);
    } else {
        throw std::out_of_range{"Length of the buffer is invalid."};
    }
}

void Protector::WriteLength(apd::crc::Buffer& buffer, uint16_t length) noexcept
{
    buffer[config.offset + 2U] = static_cast<uint8_t>((length & 0xFF00U) >> 8U);
    buffer[config.offset + 3U] = static_cast<uint8_t>(length & 0xFFU);
}

void Protector::WriteCounter(apd::crc::Buffer& buffer, uint8_t currentCounter) noexcept
{
    buffer[config.offset + 4U] = currentCounter;
}

void Protector::WriteCrc(apd::crc::Buffer& buffer, uint16_t computedCRC) noexcept
{
    buffer[config.offset] = static_cast<uint8_t>((computedCRC & 0xFF00U) >> 8U);
    buffer[config.offset + 1U] = static_cast<uint8_t>(computedCRC & 0xFFU);
}

void Protector::IncrementCounter() noexcept
{
    ++counter;
}
}  // namespace profile06
}  // namespace profile
}  // namespace com
}  // namespace ara
