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

#include "raw_socket_mock.h"
#include "ara/tsync/ptp/raw_socket.h"
#include "ara/core/string.h"
#include <cstdint>
#include <chrono>
#include <array>
#include <functional>

namespace ara
{
namespace tsync
{
namespace ptp
{
std::function<std::uint64_t()> GetMacAddressCallback;
std::function<void(bool hardwareTimestamping)> ConfigureTxTimestampingCallback;
std::function<void(bool hardwareTimestamping)> ConfigureRxTimestampingCallback;
std::function<bool()> IsEgressTimestampReadyCallback;
std::function<std::chrono::nanoseconds(std::array<std::uint8_t, 90>& buffer, int recvMsgFlags)> ReceiveMessageCallback;
std::function<void(std::uint8_t* messagePayload, int flags, std::uint16_t messageLength, bool messageTimestamping)>
    SendMessageCallback;

RawSocketMock::RawSocketMock()
{
    GetMacAddressCallback = [this]() { return this->GetMacAddress(); };
    ConfigureTxTimestampingCallback
        = [this](bool hardwareTimestamping) { return this->ConfigureTxTimestamping(hardwareTimestamping); };
    ConfigureRxTimestampingCallback
        = [this](bool hardwareTimestamping) { return this->ConfigureRxTimestamping(hardwareTimestamping); };
    IsEgressTimestampReadyCallback = [this]() { return this->IsEgressTimestampReady(); };
    ReceiveMessageCallback = [this](std::array<std::uint8_t, 90>& buffer, int recvMsgFlags) {
        return this->ReceiveMessage(buffer, recvMsgFlags);
    };
    SendMessageCallback
        = [this](std::uint8_t* messagePayload, int flags, std::uint16_t messageLength, bool messageTimestamping) {
              return this->SendMessage(messagePayload, flags, messageLength, messageTimestamping);
          };
}

std::uint64_t RawSocket::GetMacAddress() const noexcept
{
    return GetMacAddressCallback();
}

void RawSocket::ConfigureTxTimestamping(bool hardwareTimestamping)
{
    return ConfigureTxTimestampingCallback(hardwareTimestamping);
}

void RawSocket::ConfigureRxTimestamping(bool hardwareTimestamping)
{
    return ConfigureRxTimestampingCallback(hardwareTimestamping);
}

bool RawSocket::IsEgressTimestampReady()
{
    return IsEgressTimestampReadyCallback();
}

std::chrono::nanoseconds RawSocket::ReceiveMessage(std::array<std::uint8_t, 90>& buffer, int recvMsgFlags)
{
    return ReceiveMessageCallback(buffer, recvMsgFlags);
}

void RawSocket::SendMessage(std::uint8_t* messagePayload,
    int flags,
    std::uint16_t messageLength,
    bool messageTimestamping)
{
    return SendMessageCallback(messagePayload, flags, messageLength, messageTimestamping);
}

RawSocket::RawSocket(const ara::core::StringView)
{ }
RawSocket::~RawSocket() = default;

}  // namespace ptp
}  // namespace tsync
}  // namespace ara
