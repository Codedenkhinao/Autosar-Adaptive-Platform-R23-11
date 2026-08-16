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

// ara
#include "ara/log/logger.h"
#include "vpm_state_machine.h"
#include "vpm_fsm_events.h"
#include "vehicle_state_manager_interface.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

VehicleStateManagerInterface::VehicleStateManagerInterface(VpmStateMachine& fsm, com::InstanceIdentifier instance_id)
    : ara::vucm::skeleton::VehicleStateManagerInterfaceSkeleton{instance_id, ara::com::MethodCallProcessingMode::kEvent}
    , fsm_{fsm}
    , log_{ara::log::CreateLogger("VSM", "VSM Service Interface", ara::log::LogLevel::kVerbose)}
{
    log_.LogDebug() << "interface is created with InstanceIdentifier =" << instance_id.ToString() << "@"
                    << static_cast<void*>(this);

    VehicleConditionCollection.Update({});
    log_.LogDebug() << "[construction] VehicleCondition = []";

    // TODO: Initialize with state from persistency file (AR-105907)
    CampaignState.Update(CampaignStateType::kIdle);
    log_.LogDebug() << "CampaignState = kIdle";
}

ara::core::Future<void> VehicleStateManagerInterface::PublishSafetyState(
    const ara::vucm::VehicleConditionCollectionType& safetyStates)
{
    log_.LogDebug() << __func__ << "called";
    ara::core::Future<void>::PromiseType promise;
    fsm_.owner_.UpdateSafetyStates({safetyStates});
    return promise.get_future();
}

ara::core::Future<void> VehicleStateManagerInterface::VehicleCheck(const bool& vehicleCheckResolution)
{
    log_.LogDebug() << __func__ << "called";
    ara::core::Future<void>::PromiseType promise;
    auto future = promise.get_future();
    fsm_.process_event(EvVehicleCheck(vehicleCheckResolution, std::move(promise)));

    // at this stage, this UCM subordinate is in Idle state
    log_.LogDebug() << "finalization of the processed software package succeeded";
    // trigger for fsm to check whether all Subs are in Idle state
    {
        std::unique_lock<std::mutex> uck(fsm_.owner_.masterSubsSyncElements_.subIdleMutex_);
        fsm_.owner_.masterSubsSyncElements_.subIdleCond_.notify_one();
    }
    return future;
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
