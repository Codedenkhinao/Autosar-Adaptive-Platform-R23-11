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

#ifndef ARA_DIAG_DEM_TYPES_DEBOUNCING_STATE_H_
#define ARA_DIAG_DEM_TYPES_DEBOUNCING_STATE_H_

#include <bitset>

#include "ara/core/optional.h"

#include "ara/diag/impl_type_monitoractiontype.h"

namespace ara
{
namespace diag
{
namespace dem
{

/// @brief Keeps information about which bit reflects which debouncing state.
///
/// The ordering is from LSB to MSB, starting at 0: \n
/// 1 1 0 0 0 \n
/// ^            4th bit set     --> DTR Update is true. \n
///       ^      1st bit not set --> not finally defective \n
///
/// @note specified in SWS_DM
enum class DebouncingStateBit : int8_t
{
    kTemporarilyDefective = 0,  ///< Temporarily Defective (corresponds to 0 < FDC < 127)
    kFinallyDefective = 1,  ///< finally Defective (corresponds to FDC = 127)
    kTemporarilyHealed = 2,  ///< temporarily healed (corresponds to FDC = -128 < FDC < 0)
    kTestComplete = 3,  ///< Test complete (corresponds to FDC = -128 or FD = 127)
    kDTRUpdate = 4  ///< DTR Update (Test complete && Debouncing complete &&
    ///  enable conditions / storage conditions fulfilled)
};

/// @brief Wrapper around the DebouncingStateType as specified in SWS_DM
class DebouncingState
{
public:
    /// @brief Construct a DebouncingState object from given @a fdc and @a enableConditionsFulfilled
    ///
    /// @param fdc the current FDC of an event
    /// @param lastReportedAction the current FDC of an event
    /// @param enableConditionsFulfilled the state of the enable condition group associated to an event
    DebouncingState(int8_t fdc,
        bool enableConditionsFulfilled,
        ara::core::Optional<ara::diag::MonitorActionType> lastReportedAction = ara::core::nullopt) noexcept;

    virtual ~DebouncingState() = default;

    /// @brief Convert the stored DebouncingStateType to an uint8_t.
    ///
    /// This return type is needed by the skeleton implementation for
    /// diagnosticmanager::skeleton::DiagnosticEventImpl::GetDebouncingOfEvent().
    /// Possible values may be 0b11000u (0x18u), 0b01000u (0x08u),
    /// 0b00100u (0x04u), 0b00010u (0x02u), 0b00001u (0x01u) and 0b00000u (0x00u)
    ///
    /// @returns the DebouncingState as unit8_t
    uint8_t Get() const noexcept;

private:
    /// @brief A bitset whose bits are set depending on given fdc and enable condition status.
    using DebouncingStateType = std::bitset<5>;

    /// @brief Convert given @a fdc and @a enableConditionsFulfilled to a DebouncingStateType object.
    ///
    /// @param fdc the current FDC of an event
    /// @param enableConditionsFulfilled the state of the enable condition group associated to an event
    /// @returns a DebouncingStateType object
    DebouncingStateType ConvertToDebouncingState(int8_t fdc,
        bool enableConditionsFulfilled,
        ara::core::Optional<ara::diag::MonitorActionType> lastReportedAction) const noexcept;

    /// @brief The debouncing state calculated from an FDC and the state of a enable condition group.
    const DebouncingStateType debouncingState_;
};

}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIAG_DEM_TYPES_DEBOUNCING_STATE_H_
