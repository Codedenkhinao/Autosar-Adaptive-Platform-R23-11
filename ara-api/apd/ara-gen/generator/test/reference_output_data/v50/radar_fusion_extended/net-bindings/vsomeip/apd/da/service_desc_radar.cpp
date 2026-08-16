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

#include "service_desc_radar.h"
namespace apd
{
namespace da
{
namespace radar_binding
{
namespace vsomeip
{
namespace descriptors
{

constexpr ara::com::internal::vsomeip::types::EventGroupId FrontObjectDistance::event_groups[];
constexpr ara::com::internal::vsomeip::types::EventGroupId ObjectDetectionLimit::event_groups[];
constexpr ara::com::internal::vsomeip::types::EventGroupId RearObjectDistance::event_groups[];
constexpr ara::com::internal::vsomeip::types::EventGroupId UpdateRate::event_groups[];
constexpr ara::com::internal::vsomeip::types::EventGroupId brakeEvent::event_groups[];
constexpr ara::com::internal::vsomeip::types::EventGroupId driveEvent::event_groups[];
constexpr ara::com::internal::vsomeip::types::EventGroupId parkingBrakeEvent::event_groups[];
constexpr ara::com::internal::vsomeip::types::EventGroupId brakeTrigger::event_groups[];
constexpr ara::com::internal::vsomeip::types::EventGroupId parkingBrakeTrigger::event_groups[];
constexpr ara::com::internal::vsomeip::types::EventGroupId driveTrigger::event_groups[];
constexpr ara::com::internal::vsomeip::types::BlacklistedVersion internal::Service::blacklisted_versions[];

}  // namespace descriptors
}  // namespace vsomeip
}  // namespace radar_binding
}  // namespace da
}  // namespace apd
