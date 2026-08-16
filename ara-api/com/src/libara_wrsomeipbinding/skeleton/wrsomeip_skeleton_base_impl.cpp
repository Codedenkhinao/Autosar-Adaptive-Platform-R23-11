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

#include "ara/com/internal/wrsomeip/skeleton/wrsomeip_skeleton_base.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace wrsomeip
{
namespace skeleton
{

STATUS ServiceImplBase::OfferService(types::ServiceId _sd_service,
    types::InstanceId _instance,
    types::major_version_t _major,
    types::minor_version_t _minor)
{
    STATUS call_result;
    runtime::WrSomeIPConnection& connection = runtime::WrSomeIPConnection::getInstance();

    wrapper::WrsomeipApplication& app = connection.getApplication();
    call_result = app.offer_service(connection.pClientApp, _sd_service, _instance, _major, _minor);
    logger::log().LogDebug() << "[BINDING][" << __FUNCTION__ << "] status = " << call_result;

    return call_result;
}

STATUS ServiceImplBase::StopOfferService(types::ServiceId _sd_service,
    types::InstanceId _instance,
    types::major_version_t _major,
    types::minor_version_t _minor)
{
    STATUS call_result;
    runtime::WrSomeIPConnection& connection = runtime::WrSomeIPConnection::getInstance();

    call_result = runtime::WrSomeIPConnection::getInstance().getApplication().stop_offer_service(
        connection.pClientApp, _sd_service, _instance, _major, _minor);

    return call_result;
}

}  // namespace skeleton
}  // namespace wrsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
