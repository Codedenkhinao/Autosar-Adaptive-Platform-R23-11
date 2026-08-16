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

#ifndef ARA_TSYNC_PTP_FOLLOW_UP_MESSAGE_H
#define ARA_TSYNC_PTP_FOLLOW_UP_MESSAGE_H

#include "ara/tsync/ptp/message.h"
#include <chrono>
#include <array>
#include <cstdint>

namespace ara
{
namespace tsync
{
namespace ptp
{
enum class TLVType : std::uint16_t
{
    kUnknown = 0,
    kManagement = 1,
    kOrganizationExtension = 3,
};

/// @brief Follow_Up information TLV [IEEE 802.1 AS]
///
/// @uptrace{PRS_TS_00061}
/// TODO: AUTOSAR Format TLVs
struct IeeeTlv
{
    TLVType tlvType{TLVType::kUnknown};
    std::uint16_t lengthField{0};
    std::uint32_t organizationId{0};
    std::uint32_t organizationSubType{0};
    std::uint32_t cumulativeScaledRateOffset{0};
    std::uint16_t gmTimeBaseIndicator{0};
    std::array<std::uint8_t, 12> lastGMPhaseChange{};
    std::uint32_t scaledLastGmFreqChange{0};
};

/// @brief Class that sets/gets the fields relevant for the PTP FOLLOW_UP Messages
///
/// @uptrace{PRS_TS_00061}
class FollowUpMessage : public Message
{
public:
    /// @brief The default constructor is used for storing the FOLLOW_UP message received by the PTP Slave
    FollowUpMessage() = default;

    /// @brief This constructor is used for setting up the FOLLOW_UP message to be transmitted by the PTP Master
    FollowUpMessage(const float syncInterval, const bool messageCompliance, const std::uint64_t sourceMac);

    /// @brief The default FOLLOW_UP message destructor
    ~FollowUpMessage() = default;

    ///@brief Sets the Precise Origin Timestamp to be sent in the FOLLOW_UP message by the PTP Master
    ///
    /// @param precise_origin_timestamp The Precise Origin Timestamp to be sent in the FOLLOW_UP message (in
    /// nanoseconds)
    void SetPreciseOriginTimestamp(const std::chrono::nanoseconds& preciseOriginTimestamp);

    ///@brief Sets the TLV to be sent in FOLLOW_UP message, by the PTP Master
    ///
    /// @param The FOLLOW_UP TLV in IEEE Format
    /// TODO: AUTOSAR Format TLVs
    void SetTLV(const IeeeTlv& messageTlv);

    ///@brief Gets the Precise Origin Timestamp from the FOLLOW_UP message received by the PTP Slave
    ///
    /// @returns The Precise Origin Timestamp in nanoseconds
    std::chrono::nanoseconds GetPreciseOriginTimestamp() const noexcept;

    ///@brief Gets the TLV from the FOLLOW_UP message received by the PTP Slave
    ///
    /// @returns The FOLLOW_UP in IEEE Format
    /// TODO: AUTOSAR Format TLVs
    IeeeTlv GetTLV() const noexcept;
};

}  // namespace ptp
}  // namespace tsync
}  // namespace ara

#endif
