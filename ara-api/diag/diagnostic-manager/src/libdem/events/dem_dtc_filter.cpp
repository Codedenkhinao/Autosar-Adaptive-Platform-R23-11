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

#include "dem/events/dem_dtc_filter.h"

#include "dem/events/dem_dtc.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

DemDtcFilter::DemDtcFilter(runtime::DemRuntimeContext& context)
    : context_{context}
{ }

ara::core::Vector<std::shared_ptr<event::DemDtc>> DemDtcFilter::GetDTCsFilteredBy(uint8_t dtcStatusMask,
    uint8_t dtcStatusAvailabilityMask) const
{
    ara::core::Vector<std::shared_ptr<event::DemDtc>> filtered{};
    auto dtcs = context_.GetDtcs();

    for (const auto& each : dtcs) {
        if (dtcStatusMask & dtcStatusAvailabilityMask & each->GetStatus().Get()) {
            filtered.push_back(each);
        }
    }

    return filtered;
}

const ara::core::Optional<std::shared_ptr<event::DemDtc>> DemDtcFilter::GetDTCBy(uint32_t dtcValue)
{
    ara::core::Optional<std::shared_ptr<event::DemDtc>> result;

    auto dtcs = context_.GetDtcs();

    for (const auto& each : dtcs) {
        if (dtcValue == each->GetValue()) {
            result = each;
            break;
        }
    }

    return result;
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
