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

#include "dds_idl/type_converter_ara_core.h"
#include "ara/com/sample/radar_common.h"
#include "ara/com/sample/type_converter_fusionvariant.h"
#include "ara/com/sample/type_converter_position.h"
#include "ara/com/sample/type_converter_radar_method_adjust_out.h"
#include "ara/com/sample/type_converter_radar_method_calibrate_out.h"
#include "ara/com/sample/type_converter_radarobjects.h"
#include "ara/com/internal/dds_idl/service_mapping.h"
#include "ara/com/internal/dds_idl/service_mapping_impl.h"
#include "ara/com/sample/adapter_radar.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace dds
{
namespace runtime
{

namespace
{

ServiceMappingImpl<
    ara::com::sample::radar::service_id,
    NoProxy,
    ara::com::sample::radar_binding::dds::radarServiceAdapter>
    ara__com__sample__radar__mapping;

}

const DdsServiceMapping::Mapping* DdsServiceMapping::GetMappingForServiceId(ServiceId service_id)
{
    switch (service_id) {
    case ara::com::sample::radar::service_id:
        return &ara__com__sample__radar__mapping;
    default:
        return nullptr;
    }
}

DdsServiceMapping::MultiMapping DdsServiceMapping::GetMappingForOpenDdsServiceId(dds::types::ServiceId service_id)
{
    if (ara::com::sample::radar_binding::dds::descriptors::internal::Service::kServiceId == service_id) {
        return {&ara__com__sample__radar__mapping};
    }

    return {};
}

}  // namespace runtime
}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara
