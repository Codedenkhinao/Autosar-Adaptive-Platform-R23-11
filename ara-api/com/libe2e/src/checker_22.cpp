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
#include <ara/com/e2e/checker_22.h>

namespace ara
{

namespace com
{

namespace profile
{

namespace profile22
{

Checker::Checker(Config cfg)
    : config{std::move(cfg)}
    , counter{Profile22::maxCounterValue}
    , checkMutex{}
{ }

void Checker::Check(const apd::crc::Buffer& buffer, com::e2e::ProfileCheckStatus& genericProfileCheckStatus) noexcept
{
    if (buffer.empty())
        genericProfileCheckStatus = com::e2e::ProfileCheckStatus::kNoNewData;
    else if (!Profile22::IsBufferLengthValid(config, buffer))
        genericProfileCheckStatus = com::e2e::ProfileCheckStatus::kError;
    else {
        uint8_t receivedCounter{ReadCounter(buffer)};
        std::lock_guard<std::mutex> lock(checkMutex);
        ProfileCheckStatus checkStatus = DoChecks(
            counter, receivedCounter, Profile22::ComputeCrc(config, buffer, receivedCounter), ReadCrc(buffer));
        if (checkStatus != ProfileCheckStatus::Error) {
            counter = receivedCounter;
        }

        genericProfileCheckStatus = MapProfileCheckStatusToCheckStatus(checkStatus);
    }
}

uint8_t Checker::ReadCounter(const apd::crc::Buffer& buffer) const noexcept
{
    return (buffer[config.offset + 1U] & 0x0FU);
}

uint8_t Checker::ReadCrc(const apd::crc::Buffer& buffer) const noexcept
{
    return (buffer[config.offset]);
}

ProfileCheckStatus Checker::DoChecks(uint8_t currentCounter,
    uint8_t receivedCounter,
    uint8_t computedCrc,
    uint8_t receivedCrc) const
{
    bool areCrcEqual = (receivedCrc == computedCrc);

    if (areCrcEqual) {
        uint8_t delta{CalculateCounterDelta(receivedCounter, currentCounter)};
        if (delta <= config.maxDeltaCounter)  // && delta >= 0)
        {
            if (delta == 0U) {
                return ProfileCheckStatus::Repeated;
            } else if (delta == 1U) {
                return ProfileCheckStatus::Ok;
            } else {
                return ProfileCheckStatus::OkSomeLost;
            }
        } else {
            return ProfileCheckStatus::WrongSequence;
        }
    }
    return ProfileCheckStatus::Error;
}

uint8_t Checker::CalculateCounterDelta(uint8_t receivedCounter, uint8_t currentCounter) const noexcept
{
    if (receivedCounter == 0x0U && currentCounter == Profile22::maxCounterValue) {
        return 1U;
    }
    return (receivedCounter - currentCounter);
}

}  // namespace profile22
}  // namespace profile
}  // namespace com
}  // namespace ara
