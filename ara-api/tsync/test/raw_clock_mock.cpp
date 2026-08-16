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

#include "raw_clock_mock.h"
#include <functional>

namespace ara
{
namespace tsync
{
namespace internal
{

namespace
{
std::function<bool(ara::core::StringView)> configureReadWriteCallback;
std::function<bool(ara::core::StringView)> configureReadOnlyCallback;
std::function<RawClockData()> readDataCallback;
std::function<void(RawClockData const&)> writeDataCallback;
}  // namespace

RawClockMock::RawClockMock()
{
    configureReadWriteCallback
        = [this](ara::core::StringView instanceSpecifier) { return this->ConfigureReadWrite(instanceSpecifier); };
    configureReadOnlyCallback
        = [this](ara::core::StringView instanceSpecifier) { return this->ConfigureReadOnly(instanceSpecifier); };
    readDataCallback = [this]() { return this->ReadData(); };
    writeDataCallback = [this](RawClockData const& data) { return this->WriteData(data); };
}

bool RawClock::ConfigureReadWrite(ara::core::StringView instanceSpecifier)
{
    return configureReadWriteCallback(instanceSpecifier);
}

bool RawClock::ConfigureReadOnly(ara::core::StringView instanceSpecifier)
{
    return configureReadOnlyCallback(instanceSpecifier);
}

RawClockData RawClock::ReadData()
{
    return readDataCallback();
}

void RawClock::WriteData(RawClockData const& data)
{
    return writeDataCallback(data);
}

}  // namespace internal
}  // namespace tsync
}  // namespace ara
