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

#ifndef ARA_UCM_VPKGMGR_FSM_EVENTS_
#define ARA_UCM_VPKGMGR_FSM_EVENTS_

#include "boost/statechart/event.hpp"
#include "vehicle_package_manager.h"  // for SwPackageInventoryOutput
#include "vehicle_driver_application/vehicle_driver_application_interface.h"  // for EvGetSwProcessProgress
#include "calls.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

namespace sc = boost::statechart;

struct EvCancelCampaign : sc::event<EvCancelCampaign>
{ };

struct EvCancelCampaignFlag : sc::event<EvCancelCampaignFlag>
{
    std::shared_ptr<ara::core::Future<void>::PromiseType> promisePtr_;

    EvCancelCampaignFlag(ara::core::Future<void>::PromiseType promise)
        : promisePtr_{std::make_shared<ara::core::Future<void>::PromiseType>(std::move(promise))}
    { }

    EvCancelCampaignFlag() = delete;

    EvCancelCampaignFlag(const EvCancelCampaignFlag& from)
        : promisePtr_{from.promisePtr_}
    { }

    EvCancelCampaignFlag& operator=(const EvCancelCampaignFlag&) = delete;
    EvCancelCampaignFlag(EvCancelCampaignFlag&&) = delete;
    EvCancelCampaignFlag& operator=(EvCancelCampaignFlag&&) = delete;

    ~EvCancelCampaignFlag() = default;
};
struct EvDeleteTransfer : sc::event<EvDeleteTransfer>
{ };
struct EvGetSwClusterInfo : sc::event<EvGetSwClusterInfo>
{
    using GetSwClusterInfoOutput = ara::vucm::VehiclePackageManagement::GetSwClusterInfoOutput;

    std::shared_ptr<ara::core::Promise<GetSwClusterInfoOutput>> promisePtr_;

    EvGetSwClusterInfo(ara::core::Promise<GetSwClusterInfoOutput> promise)
        : promisePtr_{std::make_shared<ara::core::Promise<GetSwClusterInfoOutput>>(std::move(promise))}
    { }

    EvGetSwClusterInfo() = delete;

    EvGetSwClusterInfo(const EvGetSwClusterInfo& from)
        : promisePtr_{from.promisePtr_}
    { }

    EvGetSwClusterInfo& operator=(const EvGetSwClusterInfo&) = delete;
    EvGetSwClusterInfo(EvGetSwClusterInfo&&) = delete;
    EvGetSwClusterInfo& operator=(EvGetSwClusterInfo&&) = delete;

    ~EvGetSwClusterInfo() = default;
};

struct EvGetSwProcessProgress : sc::event<EvGetSwProcessProgress>
{
    CallId callId_;

    EvGetSwProcessProgress(CallId callId)
        : callId_{callId}
    { }

    EvGetSwProcessProgress() = delete;

    EvGetSwProcessProgress(const EvGetSwProcessProgress& from)
        : callId_{from.callId_}
    { }

    EvGetSwProcessProgress& operator=(const EvGetSwProcessProgress&) = delete;
    EvGetSwProcessProgress(EvGetSwProcessProgress&&) = delete;
    EvGetSwProcessProgress& operator=(EvGetSwProcessProgress&&) = delete;

    ~EvGetSwProcessProgress() = default;
};

struct EvGetSwTransferToUCMMasterProgress : sc::event<EvGetSwTransferToUCMMasterProgress>
{
    CallId callId_;

    EvGetSwTransferToUCMMasterProgress(CallId callId)
        : callId_{callId}
    { }

    EvGetSwTransferToUCMMasterProgress() = delete;

    EvGetSwTransferToUCMMasterProgress(const EvGetSwTransferToUCMMasterProgress& from)
        : callId_{from.callId_}
    { }

    EvGetSwTransferToUCMMasterProgress& operator=(const EvGetSwTransferToUCMMasterProgress&) = delete;
    EvGetSwTransferToUCMMasterProgress(EvGetSwTransferToUCMMasterProgress&&) = delete;
    EvGetSwTransferToUCMMasterProgress& operator=(EvGetSwTransferToUCMMasterProgress&&) = delete;

    ~EvGetSwTransferToUCMMasterProgress() = default;
};

struct EvVehicleCheck : sc::event<EvVehicleCheck>
{
    bool vehicleCheckResolution_;
    std::shared_ptr<ara::core::Future<void>::PromiseType> promise_;

    EvVehicleCheck(bool vehicleCheckResolution, ara::core::Future<void>::PromiseType promise)
        : vehicleCheckResolution_{vehicleCheckResolution}
        , promise_{std::make_shared<ara::core::Future<void>::PromiseType>(std::move(promise))}
    { }

    EvVehicleCheck() = delete;

    EvVehicleCheck& operator=(const EvGetSwProcessProgress&) = delete;
    EvVehicleCheck(EvGetSwProcessProgress&&) = delete;
    EvVehicleCheck& operator=(EvGetSwProcessProgress&&) = delete;

    ~EvVehicleCheck() = default;
};

struct EvInternalDataChange : sc::event<EvInternalDataChange>
{ };
struct EvSwPackageInventory : sc::event<EvSwPackageInventory>
{ };
struct EvSyncingDone : sc::event<EvSyncingDone>
{ };
struct EvTransferData : sc::event<EvTransferData>
{ };
struct EvTransferExit : sc::event<EvTransferExit>
{ };
struct EvTransferVehiclePackage : sc::event<EvTransferVehiclePackage>
{ };

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_FSM_EVENTS_
