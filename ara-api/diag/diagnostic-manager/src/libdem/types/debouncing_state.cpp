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

#include "dem/types/debouncing_state.h"

#include <bitset>

#include "ara/diag/impl_type_monitoractiontype.h"
using ara::diag::MonitorActionType;

namespace ara
{
namespace diag
{
namespace dem
{

DebouncingState::DebouncingState(int8_t fdc,
    bool enableConditionsFulfilled,
    ara::core::Optional<MonitorActionType> lastReportedAction) noexcept
    : debouncingState_(ConvertToDebouncingState(fdc, enableConditionsFulfilled, lastReportedAction))
{ }

uint8_t DebouncingState::Get() const noexcept
{
    return static_cast<uint8_t>(debouncingState_.to_ulong());
}

DebouncingState::DebouncingStateType DebouncingState::ConvertToDebouncingState(int8_t fdc,
    bool enableConditionsFulfilled,
    ara::core::Optional<MonitorActionType> lastReportedAction) const noexcept
{
    DebouncingState::DebouncingStateType byteBuffer;

    if (fdc == 0) {
        if (!lastReportedAction) {
            return byteBuffer;
        }

        if (*lastReportedAction == MonitorActionType::kPrefailed || *lastReportedAction == MonitorActionType::kFailed) {
            byteBuffer.set(static_cast<int8_t>(DebouncingStateBit::kTemporarilyDefective));
        } else if (*lastReportedAction == MonitorActionType::kPrepassed
            || *lastReportedAction == MonitorActionType::kPassed) {
            byteBuffer.set(static_cast<int8_t>(DebouncingStateBit::kTemporarilyHealed));
        }
    } else if (0 < fdc && fdc < 127) {
        byteBuffer.set(static_cast<int8_t>(DebouncingStateBit::kTemporarilyDefective));
    } else if (fdc == 127) {
        byteBuffer.set(static_cast<int8_t>(DebouncingStateBit::kFinallyDefective));
    } else if (-128 < fdc && fdc < 0) {
        byteBuffer.set(static_cast<int8_t>(DebouncingStateBit::kTemporarilyHealed));
    } else if (fdc == -128) {
        byteBuffer.set(static_cast<int8_t>(DebouncingStateBit::kTestComplete));

        if (enableConditionsFulfilled) {
            // TODO(xxxx): Add StorageCondition fulfilled check
            byteBuffer.set(static_cast<int8_t>(DebouncingStateBit::kDTRUpdate));
        }
    }

    return byteBuffer;
}

}  // namespace dem
}  // namespace diag
}  // namespace ara
