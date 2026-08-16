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
#include <ara/com/e2e/profile_04.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile04
{

Config::Config(uint32_t curDataId,
    uint16_t curHeaderOffset,
    uint16_t curMinDataLength,
    uint16_t curMaxDataLength,
    uint16_t curMaxDeltaCounter)
    : dataId{curDataId}
    , headerOffset{curHeaderOffset}
    , minDataLength{curMinDataLength}
    , maxDataLength{curMaxDataLength}
    , maxDeltaCounter{curMaxDeltaCounter}
{
    if (maxDataLength > Profile04::maxCrcProtectedDataLength) {
        throw std::invalid_argument{
            "Wrong configuration of E2E: maxDataLength > Profile04Specification::maxCrcProtectedDataLength"};
    }
    if (minDataLength > maxDataLength) {
        throw std::invalid_argument{"Wrong configuration of E2E: minDataLength > maxDataLength"};
    }
    if (headerOffset + Profile04::headerLength > maxDataLength) {
        throw std::invalid_argument{
            "Wrong configuration of E2E: headerOffset + Profile04Specification::headerLength > maxDataLength"};
    }
    if (headerOffset + Profile04::headerLength < minDataLength) {
        throw std::invalid_argument{
            "Wrong configuration of E2E: headerOffset + Profile04Specification::headerLength < minDataLength"};
    }
}

uint32_t Profile04::ComputeCrc(const Config& config, const apd::crc::Buffer& buffer) noexcept
{
    using apd::crc::CRC;
    // calculate crc on first part of buffer
    uint32_t computedCRC = CRC::CalculateCRC32P4(apd::crc::BufferView{buffer, 0U, config.headerOffset + 8U});
    // continue after the 4-byte gap
    return CRC::CalculateCRC32P4(
        apd::crc::BufferView{buffer, config.headerOffset + 12U, buffer.size()}, false, computedCRC);
}

bool Profile04::IsBufferLengthValid(const Config& config, const apd::crc::Buffer& buffer) noexcept
{
    return ((config.minDataLength <= buffer.size()) && (buffer.size() <= config.maxDataLength));
}
}  // namespace profile04
}  // namespace profile
}  // namespace com
}  // namespace ara
