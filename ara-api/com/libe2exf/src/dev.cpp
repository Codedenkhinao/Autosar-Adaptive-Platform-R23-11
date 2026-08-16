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

#include <bitset>
#include <iomanip>
#include <iostream>

#include <apd/crc/buffer.h>

#include "dev.h"

namespace ara
{

namespace com
{

namespace e2exf
{

static void Print(const uint8_t* data, const uint32_t length)
{
    for (uint32_t i{0U}; i < length; ++i) {
        std::cerr << std::bitset<8>(data[i]);
    }
}

static uint32_t PrintUint(const uint8_t* data, const uint32_t length)
{
    uint32_t ret{0U};
    for (uint32_t i{0U}; i < length; ++i) {
        ret <<= 8U, ret += static_cast<uint32_t>(data[i]);
    }
    return ret;
}

static char const* GetMsgType(uint32_t msgType)
{
    switch (msgType) {
    case 0x00:
        return "REQUEST";
    case 0x01:
        return "REQUEST_NO_RETURN";
    case 0x02:
        return "NOTIFICATION";
    case 0x40:
        return "REQUEST ACK";
    case 0x41:
        return "REQUEST_NO_RETURN ACK";
    case 0x42:
        return "NOTIFICATION ACK";
    case 0x80:
        return "RESPONSE";
    case 0x81:
        return "Error";
    case 0xC0:
        return "RESPONSE ACK";
    case 0xC1:
        return "Error ACK";
    default:
        return "== not found ==";
    }
}

#if defined(E2E_DEBUG_PAYLOAD)
static void printPayload(apd::crc::BufferView bufferView)
{
    for (const auto& b : bufferView) {
        std::cout << "[" << std::setfill('0') << std::setw(2) << std::hex << (uint32_t)b << std::dec << "]";
    }
    std::cout << std::endl;
}
#endif

void PrintSomeIpHeader(const uint8_t* data, uint32_t /*length*/)
{
    std::cerr << '\n';
    std::cerr << "MessageID (ServiceId / MethodId):         ";
    Print(data, 4);
    std::cerr << " " << PrintUint(data, 2) << " / " << PrintUint(data + 2, 2) << std::endl;
    std::cerr << "Length:                                   ";
    Print(data + 4, 4);
    std::cerr << " " << PrintUint(data + 4, 4) << std::endl;
    std::cerr << "RequestId (ClientId / SessionId):         ";
    Print(data + 8, 4);
    std::cerr << " " << PrintUint(data + 8, 2) << " / " << PrintUint(data + 10, 2) << std::endl;
    std::cerr << "Protocol / Interface / MsgType / RetCode: ";
    Print(data + 12, 4);
    std::cerr << " " << PrintUint(data + 12, 1) << " / " << PrintUint(data + 13, 1) << " / " << PrintUint(data + 14, 1)
              << "[" << GetMsgType(PrintUint(data + 14, 1)) << "]"
              << " / " << PrintUint(data + 15, 1) << std::endl;
#if defined(E2E_DEBUG_PAYLOAD)
    printPayload(apd::crc::BufferView{data, length});
#endif
    std::cerr << '\n';
}
}  // namespace e2exf
}  // namespace com
}  // namespace ara
