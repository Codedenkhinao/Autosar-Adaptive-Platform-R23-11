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
#include <ara/com/e2e/checker_07.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile07
{

Checker::Checker(Config cfg)
    : config{std::move(cfg)}
    , counter{0xFFFFFFFFU}
    , checkMutex{}
{ }

void Checker::Check(const apd::crc::Buffer& buffer, com::e2e::ProfileCheckStatus& genericProfileCheckStatus) noexcept
{
    if (buffer.empty())
        genericProfileCheckStatus = com::e2e::ProfileCheckStatus::kNoNewData;
    else if (!Profile07::IsBufferLengthValid(config, buffer))
        genericProfileCheckStatus = com::e2e::ProfileCheckStatus::kError;
    else {
        uint32_t receivedCounter = ReadCounter(buffer);
        std::lock_guard<std::mutex> lock{checkMutex};
        ProfileCheckStatus checkStatus = DoChecks(buffer.size(),
            ReadLength(buffer),
            counter,
            receivedCounter,
            config.dataId,
            ReadDataId(buffer),
            Profile07::ComputeCrc(config, buffer),
            ReadCrc(buffer));
        if (checkStatus != ProfileCheckStatus::Error) {
            counter = receivedCounter;
        }

        genericProfileCheckStatus = MapProfileCheckStatusToCheckStatus(checkStatus);
    }
}

uint32_t Checker::ReadLength(const apd::crc::Buffer& buffer) const noexcept
{
    return (static_cast<uint32_t>(buffer[config.offset + 8U]) << 24U)
        | (static_cast<uint32_t>(buffer[config.offset + 9U]) << 16U)
        | (static_cast<uint32_t>(buffer[config.offset + 10U]) << 8U)
        | (static_cast<uint32_t>(buffer[config.offset + 11U]));
}

uint32_t Checker::ReadCounter(const apd::crc::Buffer& buffer) const noexcept
{
    return (static_cast<uint32_t>(buffer[config.offset + 12U]) << 24U)
        | (static_cast<uint32_t>(buffer[config.offset + 13U]) << 16U)
        | (static_cast<uint32_t>(buffer[config.offset + 14U]) << 8U)
        | (static_cast<uint32_t>(buffer[config.offset + 15U]));
}

uint32_t Checker::ReadDataId(const apd::crc::Buffer& buffer) const noexcept
{
    return (static_cast<uint32_t>(buffer[config.offset + 16U]) << 24U)
        | (static_cast<uint32_t>(buffer[config.offset + 17U]) << 16U)
        | (static_cast<uint32_t>(buffer[config.offset + 18U]) << 8U)
        | (static_cast<uint32_t>(buffer[config.offset + 19U]));
}

uint64_t Checker::ReadCrc(const apd::crc::Buffer& buffer) const noexcept
{
    return (static_cast<uint64_t>(buffer[config.offset]) << 56U)
        | (static_cast<uint64_t>(buffer[config.offset + 1U]) << 48U)
        | (static_cast<uint64_t>(buffer[config.offset + 2U]) << 40U)
        | (static_cast<uint64_t>(buffer[config.offset + 3U]) << 32U)
        | (static_cast<uint64_t>(buffer[config.offset + 4U]) << 24U)
        | (static_cast<uint64_t>(buffer[config.offset + 5U]) << 16U)
        | (static_cast<uint64_t>(buffer[config.offset + 6U]) << 8U)
        | (static_cast<uint64_t>(buffer[config.offset + 7U]));
}

ProfileCheckStatus Checker::DoChecks(uint32_t length,
    uint32_t receivedLength,
    uint32_t currentCounter,
    uint32_t receivedCounter,
    uint32_t dataId,
    uint32_t receivedDataId,
    uint64_t computedCRC,
    uint64_t receivedCRC) noexcept
{
    if ((computedCRC == receivedCRC) && (dataId == receivedDataId) && (length == receivedLength)) {
        return CheckCounter(receivedCounter, currentCounter);
    }
    return ProfileCheckStatus::Error;
}

ProfileCheckStatus Checker::CheckCounter(uint32_t receivedCounter, uint32_t currentCounter) noexcept
{
    const uint32_t delta{receivedCounter - currentCounter};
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
}  // namespace profile07
}  // namespace profile
}  // namespace com
}  // namespace ara
