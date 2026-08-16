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

#include "calls.h"
#include "ara/core/map.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{
// general helper(s)
ara::core::String wrapped(  //
    ara::core::String str)
{
    return ara::core::String("[") + stripped(str) + "]";
}

ara::core::String stripped(  //
    ara::core::String str)
{
    const char* charactersToTrim = " ,";
    str.erase(str.find_last_not_of(charactersToTrim) + 1);
    str.erase(0, str.find_first_not_of(charactersToTrim));
    return str;
}

ara::core::String ToString(CampaignStateType state)
{
    switch (state) {
    case CampaignStateType::kIdle:
        return "kIdle";
    case CampaignStateType::kSyncing:
        return "kSyncing";
    case CampaignStateType::kVehiclePackageTransferring:
        return "kVehiclePackageTransferring";
    case CampaignStateType::kSoftwarePackage_Transferring:
        return "kSoftwarePackage_Transferring";
    case CampaignStateType::kProcessing:
        return "kProcessing";
    case CampaignStateType::kActivating:
        return "kActivating";
    case CampaignStateType::kVehicleChecking:
        return "kVehicleChecking";
    case CampaignStateType::kCancelling:
        return "kCancelling";
    default:
        return ara::core::String("Unknown CampaignStateType=") + std::to_string(static_cast<int>(state));
    }
}

namespace calls
{
// id
std::mutex lastIdMutex;
uint32_t lastId{0};
uint32_t getNewId(void)
{
    std::lock_guard<std::mutex> lock(calls::lastIdMutex);
    calls::lastId++;
    return calls::lastId;
}

// text
std::mutex textMutex;
ara::core::Map<uint32_t, ara::core::String> text;

ara::core::String getText(CallId callId)
{
    std::lock_guard<std::mutex> lock(calls::textMutex);
    if (calls::text.count(callId.value_) > 0) {
        return calls::text[callId.value_];
    }
    std::ostringstream s;
    s << "Unknown call " << callId.value_;
    return s.str();
}

void removeText(CallId callId)
{
    std::lock_guard<std::mutex> lock(calls::textMutex);
    if (calls::text.count(callId.value_) > 0) {
        calls::text.erase(calls::text.find(callId.value_));
    }
}

// vda
namespace vda
{
using vda_skeleton = ara::vucm::skeleton::VehicleDriverApplicationInterfaceSkeleton;

namespace GetSwProcessProgress
{
std::mutex mutex;
ara::core::Map<uint32_t, ara::core::Promise<vda_skeleton::GetSwProcessProgressOutput>> map;
CallId registerPromise(ara::core::Promise<vda_skeleton::GetSwProcessProgressOutput> promise,
    ara::core::StringView description)
{
    const uint32_t id = getNewId();

    std::ostringstream callDescription;
    callDescription << description << " (call " << id << ")";

    std::lock_guard<std::mutex> lock(mutex);
    map[id] = std::move(promise);
    calls::text[id] = callDescription.str();

    return {id};
}
bool finalizeWithSuccess(CallId callId, const vda_skeleton::GetSwProcessProgressOutput& out)
{
    std::lock_guard<std::mutex> lock(mutex);
    if (map.count(callId.value_) > 0) {
        map[callId.value_].set_value(out);
        map.erase(map.find(callId.value_));
        return true;
    }
    return false;
}
bool finalizeWithError(CallId callId, const ara::vucm::VUcmErrc& out)
{
    std::lock_guard<std::mutex> lock(mutex);
    if (map.count(callId.value_) > 0) {
        map[callId.value_].SetError(out);
        map.erase(map.find(callId.value_));
        return true;
    }
    return false;
}
}  // namespace GetSwProcessProgress
namespace GetSwTransferToUCMMasterProgress
{
std::mutex mutex;
ara::core::Map<uint32_t, ara::core::Promise<vda_skeleton::GetSwTransferToUCMMasterProgressOutput>> map;
CallId registerPromise(ara::core::Promise<vda_skeleton::GetSwTransferToUCMMasterProgressOutput> promise,
    ara::core::StringView description)
{
    const uint32_t id = getNewId();

    std::ostringstream callDescription;
    callDescription << description << " (call " << id << ")";

    std::lock_guard<std::mutex> lock(mutex);
    map[id] = std::move(promise);
    calls::text[id] = callDescription.str();

    return {id};
}
bool finalizeWithSuccess(CallId callId, const vda_skeleton::GetSwTransferToUCMMasterProgressOutput& out)
{
    std::lock_guard<std::mutex> lock(mutex);
    if (map.count(callId.value_) > 0) {
        map[callId.value_].set_value(out);
        map.erase(map.find(callId.value_));
        return true;
    }
    return false;
}
bool finalizeWithError(CallId callId, const ara::vucm::VUcmErrc& out)
{
    std::lock_guard<std::mutex> lock(mutex);
    if (map.count(callId.value_) > 0) {
        map[callId.value_].SetError(out);
        map.erase(map.find(callId.value_));
        return true;
    }
    return false;
}
}  // namespace GetSwTransferToUCMMasterProgress

}  // namespace vda

}  // namespace calls

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
