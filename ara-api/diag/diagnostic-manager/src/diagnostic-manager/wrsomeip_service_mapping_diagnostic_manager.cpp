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

#ifndef wrsomeip_service_mapping_diagnostic_manager_cc
#define wrsomeip_service_mapping_diagnostic_manager_cc

#include "ara/com/internal/wrsomeip/wrsomeip_service_mapping.h"
#include "ara/com/internal/wrsomeip/wrsomeip_service_mapping_impl.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace wrsomeip
{
namespace runtime
{

// 1: Declare the classes we're going to use.
class DMWrSomeIPServiceMapping : public WrSomeIPServiceMapping
{
public:
    static const Mapping* GetMappingForServiceId(ServiceId service_id);
    static MultiMapping GetMappingForWrSomeIPServiceId(types::ServiceId service_id);
};
// dcmCalculatorPluginTyped-Services
#if defined(PLUGIN_dcm_calculator_plugin_typed_ENABLED)
class CalcPluginWrSomeIPServiceMapping : public WrSomeIPServiceMapping
{
public:
    static const Mapping* GetMappingForServiceId(ServiceId service_id);
    static MultiMapping GetMappingForWrSomeIPServiceId(types::ServiceId service_id);
};
#endif
// dcmPluginRawUDS-Services
#if defined(PLUGIN_raw_uds_ENABLED)
class RawUdsPluginWrSomeIPServiceMapping : public WrSomeIPServiceMapping
{
public:
    static const Mapping* GetMappingForServiceId(ServiceId service_id);
    static MultiMapping GetMappingForWrSomeIPServiceId(types::ServiceId service_id);
};
#endif

// 2: Umbrella implementation, which forwards the requests to corresponding sub-classes
const WrSomeIPServiceMapping::Mapping* WrSomeIPServiceMapping::GetMappingForServiceId(ServiceId service_id)
{
    // DiagnosticManager-Services
    auto result = DMWrSomeIPServiceMapping::GetMappingForServiceId(service_id);
    if (result) {
        return result;
    }
#if defined(PLUGIN_dcm_calculator_plugin_typed_ENABLED)
    else if ((result = CalcPluginWrSomeIPServiceMapping::GetMappingForServiceId(service_id))) {
        return result;
    }
#endif
#if defined(PLUGIN_raw_uds_ENABLED)
    else if ((result = RawUdsPluginWrSomeIPServiceMapping::GetMappingForServiceId(service_id))) {
        return result;
    }
#endif

    return nullptr;
}

WrSomeIPServiceMapping::MultiMapping WrSomeIPServiceMapping::GetMappingForWrSomeIPServiceId(types::ServiceId service_id)
{
    // DiagnosticManager-Services
    auto dmMap = DMWrSomeIPServiceMapping::GetMappingForWrSomeIPServiceId(service_id);
#if defined(PLUGIN_dcm_calculator_plugin_typed_ENABLED)
    auto calcMap = CalcPluginWrSomeIPServiceMapping::GetMappingForWrSomeIPServiceId(service_id);
#endif
#if defined(PLUGIN_raw_uds_ENABLED)
    auto rawudsMap = RawUdsPluginWrSomeIPServiceMapping::GetMappingForWrSomeIPServiceId(service_id);
#endif

    if (!dmMap.empty()) {
        return dmMap;
    }
#if defined(PLUGIN_dcm_calculator_plugin_typed_ENABLED)
    else if (!calcMap.empty()) {
        return calcMap;
    }
#endif
#if defined(PLUGIN_raw_uds_ENABLED)
    else if (!rawudsMap.empty()) {
        return rawudsMap;
    }
#endif

    return {};
}

}  // namespace runtime
}  // namespace wrsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara

// 3: Hack to "inherit" the implementation from the auto-generated files
// 3.1 Use macro definition to override the class name
#define WrSomeIPServiceMapping DMWrSomeIPServiceMapping
// 3.2 Include the auto-generated file (preprocessor will change the class name as per 3.1)
#include "wrsomeip_service_mapping-diagnosticmanagerswcomponent.cpp"
// 3.3 Undefine, because we will need to re-define it below
#undef WrSomeIPServiceMapping

// 4: Same for plugins
// dcmCalculatorPluginTyped-Services
#if defined(PLUGIN_dcm_calculator_plugin_typed_ENABLED)
#    define WrSomeIPServiceMapping CalcPluginWrSomeIPServiceMapping
#    include "wrsomeip_service_mapping-dcmcalculatorplugintyped.cpp"
#    undef WrSomeIPServiceMapping
#endif

// dcmPluginRawUDS-Services
#if defined(PLUGIN_raw_uds_ENABLED)
#    define WrSomeIPServiceMapping RawUdsPluginWrSomeIPServiceMapping
#    include "wrsomeip_service_mapping-dcmpluginrawuds.cpp"
#    undef WrSomeIPServiceMapping
#endif

#endif  // wrsomeip_service_mapping_diagnostic_manager_cc
