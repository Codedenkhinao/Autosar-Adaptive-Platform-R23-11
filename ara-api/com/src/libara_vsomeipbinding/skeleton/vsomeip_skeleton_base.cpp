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

/**
 * \file
 */

#include "ara/com/internal/vsomeip/skeleton/vsomeip_skeleton_base.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace vsomeip
{
namespace skeleton
{

void ServiceImplBase::OfferService(types::ServiceId service_id,
    types::InstanceId instance_id,
    types::ServiceVersionMajor service_version_major,
    types::ServiceVersionMinor service_version_minor)
{
    runtime::VSomeIPConnection::getInstance().getApplication().offer_service(
        service_id, instance_id, service_version_major, service_version_minor);
}

void ServiceImplBase::StopOfferService(types::ServiceId service_id,
    types::InstanceId instance_id,
    types::ServiceVersionMajor service_version_major,
    types::ServiceVersionMinor service_version_minor)
{
    runtime::VSomeIPConnection::getInstance().getApplication().stop_offer_service(
        service_id, instance_id, service_version_major, service_version_minor);
}

void ServiceImplBase::StopOfferEvent(types::ServiceId service_id,
    types::InstanceId instance_id,
    types::MethodId event_id)
{
    if (common::isEventUndefined(event_id)) {
        common::logger().LogInfo() << "Skip offering undefined event";
        return;
    }
    runtime::VSomeIPConnection::getInstance().getApplication().stop_offer_event(service_id, instance_id, event_id);
}

void ServiceImplBase::StopOfferField(types::ServiceId service_id,
    types::InstanceId instance_id,
    types::MethodId event_id)
{
    if (common::isEventUndefined(event_id)) {
        common::logger().LogInfo() << "Skip offering undefined field";
        return;
    }
    StopOfferEvent(service_id, instance_id, event_id);
}

}  // namespace skeleton
}  // namespace vsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
