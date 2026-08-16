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

#include "dem/types/dtc_status.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace types
{

DTCStatus::DTCStatus()
    : current_status_()
{
    Clear();
}

DTCStatus::DTCStatus(uint8_t value)
    : current_status_(value)
{ }

uint8_t DTCStatus::Get() const noexcept
{
    return static_cast<uint8_t>(current_status_.to_ulong());
}

bool DTCStatus::Get(const DTCStatusBit bit_position) const
{
    /// operator [] accesses a specific bit of the bitset
    return current_status_[static_cast<int8_t>(bit_position)];
}

void DTCStatus::Set(const DTCStatusBit bit_position)
{
    current_status_.set(static_cast<int8_t>(bit_position));
}

void DTCStatus::Reset(const DTCStatusBit bit_position)
{
    current_status_.reset(static_cast<int8_t>(bit_position));
}

void DTCStatus::Clear()
{
    current_status_.reset();
    current_status_.set(static_cast<int8_t>(DTCStatusBit::kTestNotCompletedSinceLastClear));
    current_status_.set(static_cast<int8_t>(DTCStatusBit::kTestNotCompletedThisOperationCycle));
}

const DTCStatus::StatusByteType& DTCStatus::GetStatusByte() const
{
    return current_status_;
}

}  // namespace types
}  // namespace dem
}  // namespace diag
}  // namespace ara
