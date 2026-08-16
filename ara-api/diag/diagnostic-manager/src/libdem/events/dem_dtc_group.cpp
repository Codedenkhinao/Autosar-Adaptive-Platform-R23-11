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

#include "dem_dtc_group.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <utility>

#include "boost/property_tree/ptree.hpp"

#include "dem/events/dem_dtc.h"
#include "dem/service_skeleton/dtc_information_impl.h"
#include "dtc_status_handler.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

DemDtcGroup::DemDtcGroup(const boost::property_tree::ptree& config)
{
    dtcGroupNumber_ = config.get<uint32_t>("groupNumber");

    for (auto& dtc : config.get_child("dtc")) {
        const auto dtcId = dtc.second.get<uint32_t>("id");
        dtcs_.insert(std::pair<uint32_t, DemDtc::Ptr>(dtcId, std::make_shared<DemDtc>(dtc.second)));
    }
}

DemDtcGroup::DemDtcGroup(const uint32_t groupNumber, const ara::core::Map<int32_t, DemDtc::Ptr>& dtcs)
{
    dtcGroupNumber_ = groupNumber;
    for (auto it = dtcs.begin(); it != dtcs.end(); ++it) {
        dtcs_.insert(std::pair<uint32_t, DemDtc::Ptr>(it->first, it->second));
    }
}

DemDtc::Ptr DemDtcGroup::GetDtc(uint32_t dtcId) const
{
    DemDtc::Ptr dtcPtr = nullptr;
    auto dtcIterator = dtcs_.find(dtcId);
    if (dtcIterator != dtcs_.end()) {
        dtcPtr = dtcIterator->second;
    }
    return dtcPtr;
}

ClearDtcErrorCode DemDtcGroup::Clear()
{
    ClearDtcErrorCode code;
    uint clearNotAllowedCount = 0;
    for (auto it = Begin(); it != End(); ++it) {
        ClearDtcErrorCode ret = it->second->Clear();
        if (ret == ClearDtcErrorCode::kClearNotAllowed) {
            clearNotAllowedCount++;
        }
    }
    // SWS_DM_00122
    if (clearNotAllowedCount == GetDtcCount()) {
        code = ClearDtcErrorCode::kClearNotAllowed;
    } else {
        // TODO(AP-4307): What happens if one or more dtcs report a memory error while clearing?
        code = ClearDtcErrorCode::kSuccessful;
    }
    return code;
}

ara::core::Map<uint32_t, DemDtc::Ptr>::iterator DemDtcGroup::Begin()
{
    return dtcs_.begin();
}

ara::core::Map<uint32_t, DemDtc::Ptr>::iterator DemDtcGroup::End()
{
    return dtcs_.end();
}

std::size_t DemDtcGroup::GetDtcCount() const noexcept
{
    return dtcs_.size();
}

uint32_t DemDtcGroup::GetGroupNumber() const noexcept
{
    return dtcGroupNumber_;
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
