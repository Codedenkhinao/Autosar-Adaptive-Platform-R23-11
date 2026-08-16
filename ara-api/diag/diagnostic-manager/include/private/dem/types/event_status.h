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

#ifndef ARA_DIAG_DEM_TYPES_EVENT_STATUS_H_
#define ARA_DIAG_DEM_TYPES_EVENT_STATUS_H_

#include <bitset>

namespace ara
{
namespace diag
{
namespace dem
{
namespace types
{

/// @brief Keeps information about which bit reflects which event status.
///
/// The ordering is from LSB to MSB, starting at 0: \n
/// 1 0 0 0 0 0 0 \n
/// ^             6th bit set     --> TestNotCompletedThisOperationCycle is true. \n
///
/// @note specified in SWS_DM
enum class EventStatusBit : int8_t
{
    kTestFailed = 0,  ///< bit 0: TestFailed
    kTestFailedThisOperationCycle = 1,  ///< bit 1: TestFailedThisOperationCycle
    kTestNotCompletedThisOperationCycle = 6,  ///< bit 6: TestNotCompletedThisOperationCycle
};

/// @brief Wrapper around the EventStatusByteType as specified in SWS_DM.
class EventStatus
{
public:
    /// @brief Construct an empty EventStatus object initialized to 0x40 as specified in SWS_DM.
    EventStatus() noexcept;

    virtual ~EventStatus() = default;

    EventStatus(const EventStatus&) = default;
    EventStatus(EventStatus&&) noexcept = default;
    EventStatus& operator=(const EventStatus&) = default;
    EventStatus& operator=(EventStatus&&) = default;

    /// @brief Convert the stored EventStatusType to an uint8_t.
    ///
    /// This return type is needed by the skeleton implementation for
    /// diagnosticmanager::diagnosticevent::skeleton::DiagnosticEventImpl.
    ///
    /// @returns the EventStatus as unit8_t
    uint8_t Get() const noexcept;

    /// @brief Access the bit @a at given position
    ///
    /// @returns true if the bit is set, false otherwise
    bool Get(EventStatusBit at) const noexcept;

    /// @brief Sets the given bit @a to 1.
    ///
    /// @param to the bit that shall be set @a to 1
    void Set(EventStatusBit to) noexcept;

    /// @brief Sets the given bit @a to 0.
    ///
    /// @param to the bit that shall be set @a to 0
    void Reset(EventStatusBit to) noexcept;

    /// @brief Sets the event status to 0x40 as specified in SWS_DM.
    void Clear() noexcept;

    bool operator==(const EventStatus& other) const;
    bool operator!=(const EventStatus& other) const
    {
        return !(*this == other);
    }

private:
    /// @brief A bitset whose bits are set depending on given fdc and enable condition status.
    using EventStatusType = std::bitset<7>;

    /// @brief The event status bitset.
    EventStatusType eventStatus_;
};

}  // namespace types
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIAG_DEM_TYPES_EVENT_STATUS_H_
