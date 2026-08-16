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

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/
#include "apd/rest/uuid.h"

#include <cstring>
#include <string>

namespace apd
{
namespace rest
{

bool Uuid::FromString(const StringView& str_uuid) noexcept
{
    size_t last{0}, next{0};
    uint8_t tokenIndex{0};

    // get parts of the UUID separated by "-"
    while ((next = str_uuid.find("-", last)) != String::npos) {
        StringView token(str_uuid.begin() + last, str_uuid.begin() + next);
        last = next + 1;
        switch (tokenIndex) {
        case 0:
            time_low_ = static_cast<std::uint32_t>(std::stol(token, nullptr, 16));
            break;
        case 1:
            time_mid_ = static_cast<std::uint16_t>(std::stol(token, nullptr, 16));
            break;
        case 2:
            time_high_and_version_ = static_cast<std::uint16_t>(std::stol(token, nullptr, 16));
            break;
        case 3:
            clock_seq_ = static_cast<std::uint16_t>(std::stol(token, nullptr, 16));
            break;
        default:
            return false;
        }
        tokenIndex++;
    }

    // get the last remaining part of the UUID
    if (tokenIndex == 4) {
        StringView token(str_uuid.begin() + last, str_uuid.end());
        node_ = static_cast<std::uint64_t>(std::stoll(token, nullptr, 16));
        return true;
    }

    return false;
}

String Uuid::ToString(Allocator* alloc) const
{
    // 37 = 32 hex chars + 4 separators + string terminator
    char buf[37];
    snprintf(buf,
        sizeof(buf),
        "%8.8x-%4.4x-%4.4x-%4.4x-%8.8x%4.4x",
        time_low_,
        time_mid_,
        time_high_and_version_,
        clock_seq_,
        static_cast<std::uint32_t>((node_ & 0xFFFFFFFF0000) >> 16),
        static_cast<std::uint32_t>(node_ & 0xFFFF));

    (void)alloc;
    String uuid;
    uuid.resize(sizeof(buf) - 1);
    memcpy(&uuid[0], buf, sizeof(buf) - 1);
    return buf;
}

}  // namespace rest
}  // namespace apd
