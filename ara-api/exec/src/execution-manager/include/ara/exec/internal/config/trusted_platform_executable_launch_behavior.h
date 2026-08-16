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

#ifndef ARA_EXEC_INTERNAL_CONFIG_LAUNCH_BEHAVIOR_H_
#define ARA_EXEC_INTERNAL_CONFIG_LAUNCH_BEHAVIOR_H_

#include "ara/exec/internal/trusted_platform.h"
#include "ara/core/string.h"

#include "apd/manifestreader/manifest_node.h"

namespace ara
{
namespace exec
{
namespace internal
{
namespace config
{

/// @brief TrustedPlatformExecutableLaunchBehavior represents the way how EM should treat executables whose authenticity
/// can not be established.
struct TrustedPlatformExecutableLaunchBehavior final
{
    ara::core::String rawBehavior_;

    /// @brief Converts the string from the manifest to the dedicated enum.
    ara::exec::internal::LaunchBehavior GetEnumValue() const
    {
        if (rawBehavior_ == "MONITORING-MODE") {
            return ara::exec::internal::LaunchBehavior::kMonitoringMode;
        }

        if (rawBehavior_ == "STRICT-MODE") {
            return ara::exec::internal::LaunchBehavior::kStrictMode;
        }

        return ara::exec::internal::LaunchBehavior::kNoTrustedPlatformSupport;
    }
};

}  // namespace config
}  // namespace internal
}  // namespace exec
}  // namespace ara

MR_HEADER(ara::exec::internal::config::TrustedPlatformExecutableLaunchBehavior)
    MR_FIELD("trusted_platform_executable_launch_behavior", rawBehavior_)
MR_FOOTER

#endif  // ARA_EXEC_INTERNAL_CONFIG_LAUNCH_BEHAVIOR_H_
