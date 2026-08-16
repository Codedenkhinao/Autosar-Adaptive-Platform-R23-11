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

#ifndef SOURCE_DEM_SERVICE_SKELETON_OPERATION_CYCLE_IMPL_H_
#define SOURCE_DEM_SERVICE_SKELETON_OPERATION_CYCLE_IMPL_H_

#include "ara/diag/diagnostic_manager/operationcycle_skeleton.h"

namespace ara
{
namespace diag
{
namespace dem
{

namespace opcycle
{
class OperationCycle;  // forward declaration
}  // namespace opcycle

namespace service
{

/**
 * Implementation of OperationCycle Interface skeleton.
 */
class OperationCycleImpl : public ara::diag::diagnostic_manager::skeleton::OperationCycleSkeleton
{
    using Skeleton = ara::diag::diagnostic_manager::skeleton::OperationCycleSkeleton;

public:
    /**
     * Constructor of OperationCycleImpl.
     *
     * @param instance_id
     * @param operation_cycle
     *
     * \uptrace{SWS_DM_00001}
     */
    OperationCycleImpl(const ara::com::InstanceIdentifier& instance_id,
        ara::diag::dem::opcycle::OperationCycle* operation_cycle);

    /**
     * Sets the field OperationCycleState to converted value of state parameter and notifies subscribers
     * to OperationCycleState on value change.
     *
     * @param state
     */
    void Notify(const ara::diag::OperationCycleStateType state);

private:
    ara::core::Future<OperationCycleStateType> HandleOperationCycleStateSet(
        const ara::diag::OperationCycleStateType& state);

    ara::diag::dem::opcycle::OperationCycle* operation_cycle_;
};

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // SOURCE_DEM_SERVICE_SKELETON_OPERATION_CYCLE_IMPL_H_
