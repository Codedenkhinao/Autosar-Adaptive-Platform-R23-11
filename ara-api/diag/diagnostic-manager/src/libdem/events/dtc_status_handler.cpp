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

#include "dtc_status_handler.h"
#include "dem/events/dem_event.h"

using ara::diag::MonitorActionType;
using ara::diag::dem::types::DTCStatus;
using ara::diag::dem::types::DTCStatusBit;

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

DTCStatusHandler::DTCStatusHandler(std::function<void(DTCStatus)> notifier)
    : dtcStatus_()
    , notifier_(notifier)
{ }

const DTCStatus& DTCStatusHandler::GetStatus() const noexcept
{
    return dtcStatus_;
}

void DTCStatusHandler::SetStatus(MonitorActionType status, bool failureCycleCountReached) noexcept
{
    if (status == MonitorActionType::kFailed) {
        // Update test failed bit
        dtcStatus_.Set(DTCStatusBit::kTestFailed);
        dtcStatus_.Set(DTCStatusBit::kTestFailedThisOperationCycle);
        dtcStatus_.Set(DTCStatusBit::kPendingDTC);

        if (failureCycleCountReached) {
            // qualified FAILED DTC
            dtcStatus_.Set(DTCStatusBit::kConfirmedDTC);
        }

        dtcStatus_.Set(DTCStatusBit::kTestFailedSinceLastClear);
        dtcStatus_.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
        dtcStatus_.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);
    } else if (status == MonitorActionType::kPassed) {
        // If test has passed we reset kTestFailed bit
        dtcStatus_.Reset(DTCStatusBit::kTestFailed);
        dtcStatus_.Reset(DTCStatusBit::kTestNotCompletedSinceLastClear);
        dtcStatus_.Reset(DTCStatusBit::kTestNotCompletedThisOperationCycle);
    }

    notifier_(dtcStatus_);
}

void DTCStatusHandler::Reset() noexcept
{
    dtcStatus_.Reset(DTCStatusBit::kTestFailed);

    notifier_(dtcStatus_);
}

void DTCStatusHandler::Clear() noexcept
{
    dtcStatus_.Clear();

    notifier_(dtcStatus_);
}

void DTCStatusHandler::OpCycleStartedStatusChange() noexcept
{
    dtcStatus_.Reset(DTCStatusBit::kTestFailed);
    /* ToDo Check if each operation cycle kTestFailed needs reset */
    dtcStatus_.Reset(DTCStatusBit::kTestFailedThisOperationCycle);
    dtcStatus_.Set(DTCStatusBit::kTestNotCompletedThisOperationCycle);

    notifier_(dtcStatus_);
}

void DTCStatusHandler::OpCycleStoppedStatusChange() noexcept
{
    if (!dtcStatus_.Get(DTCStatusBit::kTestFailedThisOperationCycle)
        && !dtcStatus_.Get(DTCStatusBit::kTestNotCompletedThisOperationCycle)) {
        dtcStatus_.Reset(DTCStatusBit::kPendingDTC);
    }

    notifier_(dtcStatus_);
}

void DTCStatusHandler::ProcessEndOfOperationCycle(bool thresholdReached) noexcept
{
    if (thresholdReached) {
        dtcStatus_.Reset(DTCStatusBit::kConfirmedDTC);
    }

    dtcStatus_.Reset(DTCStatusBit::kPendingDTC);

    notifier_(dtcStatus_);
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
