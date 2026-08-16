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
#include <ara/com/e2e/checker_04.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile04
{

Checker::Checker(Config cfg)
    : config{std::move(cfg)}
    , counter{0xFFFFU}
    , checkMutex{}
{ }

void Checker::Check(const apd::crc::Buffer& buffer, com::e2e::ProfileCheckStatus& genericProfileCheckStatus) noexcept
{
    if (buffer.empty())
        genericProfileCheckStatus = com::e2e::ProfileCheckStatus::kNoNewData;
    else if (!Profile04::IsBufferLengthValid(config, buffer))
        genericProfileCheckStatus = com::e2e::ProfileCheckStatus::kError;
    else {
        uint16_t receivedCounter = ReadCounter(buffer);
        std::lock_guard<std::mutex> lock{checkMutex};
        ProfileCheckStatus checkStatus = DoChecks(static_cast<uint16_t>(buffer.size()),
            ReadLength(buffer),
            counter,
            receivedCounter,
            config.dataId,
            ReaddataId(buffer),
            Profile04::ComputeCrc(config, buffer),
            ReadCrc(buffer));
        if (checkStatus != ProfileCheckStatus::Error) {
            counter = receivedCounter;
        }

        genericProfileCheckStatus = MapProfileCheckStatusToCheckStatus(checkStatus);
    }
}

uint16_t Checker::ReadLength(const apd::crc::Buffer& buffer) const noexcept
{
    return (static_cast<uint16_t>(buffer[config.headerOffset]) << 8U)
        | (static_cast<uint16_t>(buffer[config.headerOffset + 1U]));
}

uint16_t Checker::ReadCounter(const apd::crc::Buffer& buffer) const noexcept
{
    return (static_cast<uint16_t>(buffer[config.headerOffset + 2U]) << 8U)
        | (static_cast<uint16_t>(buffer[config.headerOffset + 3U]));
}

uint32_t Checker::ReaddataId(const apd::crc::Buffer& buffer) const noexcept
{
    return (static_cast<uint32_t>(buffer[config.headerOffset + 4U]) << 24U)
        | (static_cast<uint32_t>(buffer[config.headerOffset + 5U]) << 16U)
        | (static_cast<uint32_t>(buffer[config.headerOffset + 6U]) << 8U)
        | static_cast<uint32_t>(buffer[config.headerOffset + 7U]);
}

uint32_t Checker::ReadCrc(const apd::crc::Buffer& buffer) const noexcept
{
    return (static_cast<uint32_t>(buffer[config.headerOffset + 8U]) << 24U)
        | (static_cast<uint32_t>(buffer[config.headerOffset + 9U]) << 16U)
        | (static_cast<uint32_t>(buffer[config.headerOffset + 10U]) << 8U)
        | static_cast<uint32_t>(buffer[config.headerOffset + 11U]);
}

ProfileCheckStatus Checker::DoChecks(uint16_t length,
    uint16_t receivedLength,
    uint16_t currentCounter,
    uint16_t receivedCounter,
    uint32_t dataId,
    uint32_t receivedDataId,
    uint32_t computedCRC,
    uint32_t receivedCRC) noexcept
{
    if ((computedCRC == receivedCRC) && (dataId == receivedDataId) && (length == receivedLength)) {
        return CheckCounter(receivedCounter, currentCounter);
    }
    return ProfileCheckStatus::Error;
}

ProfileCheckStatus Checker::CheckCounter(uint16_t receivedCounter, uint16_t currentCounter) noexcept
{
    const uint16_t delta = static_cast<uint16_t>(receivedCounter - currentCounter);  // Wrapping around is fine.
    if (delta > config.maxDeltaCounter) {
        return ProfileCheckStatus::WrongSequence;
    } else {
        switch (delta) {
        case 0:
            return ProfileCheckStatus::Repeated;
        case 1:
            return ProfileCheckStatus::Ok;
        default:
            return ProfileCheckStatus::OkSomeLost;
        }
    }
}
}  // namespace profile04
}  // namespace profile
}  // namespace com
}  // namespace ara
