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

#ifndef ARA_DIAG_DEM_TYPES_DTC_STATUS_H_
#define ARA_DIAG_DEM_TYPES_DTC_STATUS_H_

#include <cstdint>
#include <bitset>

namespace ara
{
namespace diag
{
namespace dem
{
namespace types
{

/// @brief Definition of UDS status bit field.
enum class DTCStatusBit : int8_t
{
    kTestFailed = 0,
    kTestFailedThisOperationCycle = 1,
    kPendingDTC = 2,
    kConfirmedDTC = 3,
    kTestNotCompletedSinceLastClear = 4,
    kTestFailedSinceLastClear = 5,
    kTestNotCompletedThisOperationCycle = 6,
    kWarningIndicatorRequested = 7
};

/// @brief Representation of the UdsDTCStatusByteType (see SWS) in code.
class DTCStatus final
{
public:
    typedef std::bitset<8> StatusByteType;

    DTCStatus();
    explicit DTCStatus(uint8_t value);

    /// @brief Convert the stored DTCStatusType to an uint8_t.
    ///
    /// @returns the DTCStatus as unit8_t
    uint8_t Get() const noexcept;

    /// @brief Get the value of the DTC status bit flag at given position.
    ///
    /// @param bit_position the desired position which shall be checked
    /// @returns true if desired bit is 1 and false otherwise
    bool Get(const DTCStatusBit bit_position) const;

    /// @brief Sets desired bit to true (1).
    ///
    /// @param bit_position the desired bit which shall be set
    void Set(const DTCStatusBit bit_position);

    /// @brief Reset a bit position of the UDS status byte according to an event.
    ///
    /// @param bit_position the bit to be set to false (0)
    ///
    /// @uptrace{SWS_DM_00215}
    /// @uptrace{SWS_DM_00217}
    void Reset(const DTCStatusBit bit_position);

    /// @brief Set UDS status byte to initial value
    void Clear();

    /// @brief Get current value of the DTC status.
    ///
    /// @returns the whole status byte object
    const StatusByteType& GetStatusByte() const;

    /// @brief Check equivalence between given two DTCStatus objects.
    ///
    /// @param lhs the left-hand side DTCStatus object for comparison
    /// @param rhs the right-hand side DTCStatus object for comparison
    /// @return true if equivalent, false otherwise
    bool operator==(const DTCStatus& other) const noexcept
    {
        return current_status_ == other.current_status_;
    }

private:
    StatusByteType current_status_;
};

}  // namespace types
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIAG_DEM_TYPES_DTC_STATUS_H_
