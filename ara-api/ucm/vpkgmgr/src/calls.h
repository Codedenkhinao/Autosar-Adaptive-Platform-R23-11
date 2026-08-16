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

#ifndef ARA_UCM_VPKGMGR_CALLS_H_
#define ARA_UCM_VPKGMGR_CALLS_H_

#include <sstream>
#include <iomanip>

#include "ara/vucm/vehicledriverapplicationinterface_skeleton.h"
#include "ara/vucm/vehiclepackagemanagement_skeleton.h"
#include "ara/core/map.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{
using namespace ara::core;
struct CallId
{
    uint32_t value_;
};

String wrapped(String str);
String stripped(String str);
String ToString(CampaignStateType state);

namespace calls
{
// This namespace stores promises of _all_ current calls with their identifiers.
// Instead of passing promises directly between participants, only the identifiers
// are provided. The access to the corresponding promise takes place only at the ends,
// when the promise is created and when it is fulfilled.

// Instead of storing all the promises heterogeneously in one container, each separate type
// has its own storage to preserve the type safety without any shortcuts.

// ID: a cross-cutting identifier for all calls
extern std::mutex idMutex;
extern uint32_t lastId;
uint32_t getNewId(void);

// text with protection
extern std::mutex textMutex;
extern Map<uint32_t, String> text;
// helpers to access text
String getText(CallId callId);
void removeText(CallId callId);

namespace vda
{
using vda_skeleton = ara::vucm::skeleton::VehicleDriverApplicationInterfaceSkeleton;

namespace GetSwProcessProgress
{
extern std::mutex mutex;
extern Map<uint32_t, Promise<vda_skeleton::GetSwProcessProgressOutput>> map;
CallId registerPromise(Promise<vda_skeleton::GetSwProcessProgressOutput> promise, StringView description);
bool finalizeWithSuccess(CallId callId, const vda_skeleton::GetSwProcessProgressOutput& out);
bool finalizeWithError(CallId callId, const ara::vucm::VUcmErrc& out);
}  // namespace GetSwProcessProgress
namespace GetSwTransferToUCMMasterProgress
{
extern std::mutex mutex;
extern Map<uint32_t, Promise<vda_skeleton::GetSwTransferToUCMMasterProgressOutput>> map;
CallId registerPromise(Promise<vda_skeleton::GetSwTransferToUCMMasterProgressOutput> promise, StringView description);
bool finalizeWithSuccess(CallId callId, const vda_skeleton::GetSwTransferToUCMMasterProgressOutput& out);
bool finalizeWithError(CallId callId, const ara::vucm::VUcmErrc& out);
}  // namespace GetSwTransferToUCMMasterProgress

}  // namespace vda

}  // namespace calls

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_CALLS_H_
