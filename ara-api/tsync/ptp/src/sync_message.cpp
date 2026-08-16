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

#include "ara/tsync/ptp/sync_message.h"
#include "ara/tsync/ptp/message_type.h"
#include <cstdint>

namespace ara
{
namespace tsync
{
namespace ptp
{
SyncMessage::SyncMessage(const float syncInterval, const bool messageCompliance, const std::uint64_t sourceMac)
    : Message(sourceMac)
{
    SetMessageType(MessageType::kSync);
    SetMessageLength(44);
    SetClockIdentity(reinterpret_cast<const std::uint8_t*>(&sourceMac));
    SetFlags(2, 8);  // Octet 0 is 2 for SYNC and Pdelay_Resp messages, Octet 1 is 8 for all messages
    SetControlField(0);  // Control is 0 for SYNC Message - Table 11-7 — Value of control field
    CorrectionField correctionField;
    correctionField.tNs_ = std::chrono::nanoseconds(0);
    SetCorrectionField(correctionField);  // Correction Field is always 0 in a SYNC Message
    SetLogMessageInterval(syncInterval);
    SetSourcePortNumber(1);  // See Chapter 8.5.2.3 Port number in IEEE 802.1AS-2011
    // TODO: AUTOSAR Format extensions
    if (messageCompliance == true)  // Implies IEEE 802.1AS Message format
    {
        /// IEEE Messages support only one Time Domain
        SetDomainNumber(0);
    }
}

}  // namespace ptp
}  // namespace tsync
}  // namespace ara
