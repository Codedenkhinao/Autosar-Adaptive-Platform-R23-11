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

#include <ara/com/e2e/protector_22.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile22
{

Protector::Protector(Config cfg)
    : config{std::move(cfg)}
    , counter{0U}
    , protectMutex{}
{ }

void Protector::Protect(apd::crc::Buffer& buffer)
{
    if (Profile22::IsBufferLengthValid(config, buffer)) {
        uint8_t currentCounter = [this]() -> uint8_t {
            std::lock_guard<std::mutex> lock{protectMutex};
            uint8_t tmpCounter{counter};
            IncrementCounter();
            return tmpCounter;
        }();
        WriteCounter(buffer, currentCounter);
        uint8_t computedCrc = Profile22::ComputeCrc(config, buffer, currentCounter);
        WriteCrc(buffer, computedCrc);
    } else {
        throw std::invalid_argument{"Length of the buffer is invalid."};
    }
}

void Protector::WriteCrc(apd::crc::Buffer& buffer, uint8_t crc) const noexcept
{
    buffer[config.offset] = crc;
}

void Protector::WriteCounter(apd::crc::Buffer& buffer, uint8_t currentCounter) const noexcept
{
    buffer[config.offset + 1] = (buffer[config.offset + 1] & 0xF0U) | static_cast<uint8_t>(currentCounter & 0x0FU);
}

void Protector::IncrementCounter() noexcept
{
    if (counter < Profile22::maxCounterValue) {
        ++counter;
    } else {
        counter = 0x0U;
    }
}
}  // namespace profile22
}  // namespace profile
}  // namespace com
}  // namespace ara
