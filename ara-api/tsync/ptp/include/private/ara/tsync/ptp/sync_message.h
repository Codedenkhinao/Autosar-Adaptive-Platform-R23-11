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

#ifndef ARA_TSYNC_PTP_SYNC_MESSAGE_H
#define ARA_TSYNC_PTP_SYNC_MESSAGE_H

#include "ara/tsync/ptp/message.h"
#include <cstdint>

namespace ara
{
namespace tsync
{
namespace ptp
{
/// @brief Class that sets the fields relevant for the PTP SYNC Messages
///
/// @uptrace{PRS_TS_00061}
class SyncMessage : public Message
{
public:
    /// @brief The default constructor is used for storing the SYNC message received by the PTP Slave
    SyncMessage() = default;

    /// @brief This constructor is used for setting up the SYNC message to be transmitted by the PTP Master
    SyncMessage(const float syncInterval, const bool messageCompliance, const std::uint64_t sourceMac);

    /// @brief the default SYNC Message destructor
    ~SyncMessage() = default;
};

}  // namespace ptp
}  // namespace tsync
}  // namespace ara

#endif  // ARA_TSYNC_PTP_SYNC_MESSAGE_H
