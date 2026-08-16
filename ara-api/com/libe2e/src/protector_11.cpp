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
#include "ara/core/string.h"
#include <utility>

#include <ara/com/e2e/protector_11.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile11
{

Protector::Protector(Config cfg)
    : config{std::move(cfg)}
    , counter{0U}
    , protectMutex{}
{ }

void Protector::Protect(apd::crc::Buffer& buffer)
{
    if (Profile11::IsBufferLengthValid(config, buffer)) {
        uint8_t currentCounter = [this]() -> uint8_t {
            std::lock_guard<std::mutex> lock{protectMutex};
            uint8_t tmpCounter{counter};
            IncrementCounter();
            return tmpCounter;
        }();
        WriteDataIdNibbleAndCounter(buffer, config.dataId, currentCounter);
        uint8_t computedCrc = Profile11::ComputeCrc(config, buffer);
        WriteCrc(buffer, computedCrc);
    } else {
        throw std::invalid_argument{"Length (" + std::to_string(buffer.size()) + ") of the buffer is invalid."};
    }
}

void Protector::WriteDataIdNibbleAndCounter(apd::crc::Buffer& buffer,
    uint16_t dataId,
    uint8_t currentCounter) const noexcept
{
    buffer[config.crcOffset + 1U] = 0U;
    if (config.dataIdMode == DataIdMode::LOWER_12_BIT) {
        buffer[config.crcOffset + 1U] += (Profile11::CalculateDataIdNibble(dataId) << 4U);
    }
    buffer[config.crcOffset + 1U] += (currentCounter & 0x0FU);
}

void Protector::WriteCrc(apd::crc::Buffer& buffer, uint8_t crc) const noexcept
{
    buffer[config.crcOffset] = crc;
}

void Protector::IncrementCounter() noexcept
{
    if (counter < Profile11::maxCounterValue) {
        ++counter;
    } else {
        counter = 0x0U;
    }
}
}  // namespace profile11
}  // namespace profile
}  // namespace com
}  // namespace ara
