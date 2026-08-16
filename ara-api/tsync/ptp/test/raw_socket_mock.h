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

#ifndef ARA_TSYNC_PTP_RAW_SOCKETS_MOCK_H
#define ARA_TSYNC_PTP_RAW_SOCKETS_MOCK_H

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "ara/core/string.h"
#include <cstdint>
#include <chrono>
#include <array>

namespace ara
{
namespace tsync
{
namespace ptp
{
class RawSocketMock
{
public:
    MOCK_METHOD(std::uint64_t, GetMacAddress, (), ());
    MOCK_METHOD(void, ConfigureTxTimestamping, (bool hardwareTimestamping), ());
    MOCK_METHOD(void, ConfigureRxTimestamping, (bool hardwareTimestamping), ());
    MOCK_METHOD(bool, IsEgressTimestampReady, (), ());
    MOCK_METHOD(std::chrono::nanoseconds,
        ReceiveMessage,
        ((std::array<std::uint8_t, 90> & buffer), int recvMsgFlags),
        ());
    MOCK_METHOD(void,
        SendMessage,
        (std::uint8_t * messagePayload, int flags, std::uint16_t messageLength, bool messageTimestamping),
        ());
    RawSocketMock();
    ~RawSocketMock() = default;
};

}  // namespace ptp
}  // namespace tsync
}  // namespace ara

#endif  // ARA_TSYNC_PTP_RAW_SOCKETS_MOCK_H
