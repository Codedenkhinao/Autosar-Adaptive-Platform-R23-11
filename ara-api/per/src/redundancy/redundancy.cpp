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

#include "redundancy.h"

#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/core/result.h"
#include "ara/core/instance_specifier.h"

using ara::core::String;
using ara::core::Result;
using ara::core::Vector;

namespace ara
{
namespace per
{

static std::function<void(const ara::core::InstanceSpecifier&,
    ara::per::RecoveryReportKind,
    ara::core::Vector<ara::core::String>,
    ara::core::Vector<std::uint8_t>)>&
recoveryCallback()
{
    static std::function<void(const ara::core::InstanceSpecifier&,
        ara::per::RecoveryReportKind,
        ara::core::Vector<ara::core::String>,
        ara::core::Vector<std::uint8_t>)>
        callback;
    return callback;
}

/// @uptrace{SWS_PER_00480, 75f0285e8b8c8b867c392a48f187a753e8aa48a4}
void RegisterRecoveryReportCallback(std::function<void(const ara::core::InstanceSpecifier& storage,
        ara::per::RecoveryReportKind recoveryReportKind,
        ara::core::Vector<ara::core::String> reportedElements,
        ara::core::Vector<std::uint8_t> reportedInstances)> recoveryReportCallback) noexcept
{
    recoveryCallback() = recoveryReportCallback;
}

Result<void> Redundancy::InvokeRecoveryCallback(const ara::core::InstanceSpecifier& storage,
    ara::per::RecoveryReportKind recoveryReportKind,
    ara::core::Vector<ara::core::String> reportedElements,
    ara::core::Vector<std::uint8_t> reportedInstances)
{
    if (recoveryCallback()) {
        recoveryCallback()(storage, recoveryReportKind, reportedElements, reportedInstances);
    }

    return Result<void>::FromValue();
}

}  // namespace per
}  // namespace ara
