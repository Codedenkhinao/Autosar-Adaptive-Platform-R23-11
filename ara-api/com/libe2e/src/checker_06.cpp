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

#include <utility>
#include <ara/com/e2e/checker_06.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile06
{

Checker::Checker(Config cfg)
    : config{std::move(cfg)}
    , counter{0xFFU}
    , checkMutex{}
{ }

void Checker::Check(const apd::crc::Buffer& buffer, com::e2e::ProfileCheckStatus& genericProfileCheckStatus) noexcept
{
    if (buffer.empty())
        genericProfileCheckStatus = com::e2e::ProfileCheckStatus::kNoNewData;
    else if (!Profile06::IsBufferLengthValid(config, buffer))
        genericProfileCheckStatus = com::e2e::ProfileCheckStatus::kError;
    else {
        uint8_t receivedCounter = ReadCounter(buffer);
        std::lock_guard<std::mutex> lock{checkMutex};
        ProfileCheckStatus checkStatus = DoChecks(static_cast<uint16_t>(buffer.size()),
            ReadLength(buffer),
            counter,
            receivedCounter,
            Profile06::ComputeCrc(config, buffer),
            ReadCrc(buffer));
        if (checkStatus != ProfileCheckStatus::Error) {
            counter = receivedCounter;
        }
        genericProfileCheckStatus = MapProfileCheckStatusToCheckStatus(checkStatus);
    }
}

uint16_t Checker::ReadLength(const apd::crc::Buffer& buffer) const noexcept
{
    return ((static_cast<uint16_t>(buffer[config.offset + 2U]) << 8U)
        | (static_cast<uint16_t>(buffer[config.offset + 3U])));
}

uint8_t Checker::ReadCounter(const apd::crc::Buffer& buffer) const noexcept
{
    return buffer[config.offset + 4U];
}

uint16_t Checker::ReadCrc(const apd::crc::Buffer& buffer) const noexcept
{
    return ((static_cast<uint16_t>(buffer[config.offset]) << 8U) | (static_cast<uint16_t>(buffer[config.offset + 1U])));
}

ProfileCheckStatus Checker::DoChecks(uint16_t length,
    uint16_t receivedLength,
    uint8_t currentCounter,
    uint8_t receivedCounter,
    uint16_t computedCRC,
    uint16_t receivedCRC) noexcept
{
    if ((computedCRC == receivedCRC) && (length == receivedLength)) {
        return CheckCounter(receivedCounter, currentCounter);
    }
    return ProfileCheckStatus::Error;
}

ProfileCheckStatus Checker::CheckCounter(uint8_t receivedCounter, uint8_t currentCounter) noexcept
{
    const uint8_t delta{static_cast<uint8_t>(receivedCounter - currentCounter)};
    if (delta <= config.maxDeltaCounter) {
        if (delta == 0) {
            return ProfileCheckStatus::Repeated;
        } else if (delta == 1) {
            return ProfileCheckStatus::Ok;
        } else {
            return ProfileCheckStatus::OkSomeLost;
        }
    } else {
        return ProfileCheckStatus::WrongSequence;
    }
}
}  // namespace profile06
}  // namespace profile
}  // namespace com
}  // namespace ara
