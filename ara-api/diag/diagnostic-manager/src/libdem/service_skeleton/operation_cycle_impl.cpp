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

#include "dem/service_skeleton/operation_cycle_impl.h"

#include <functional>
#include "boost/property_tree/ptree.hpp"

#include "dem/opcycle/operation_cycle.h"
#include "ara/diag/impl_type_operationcyclestatetype.h"

#include "ara/core/future.h"
#include "ara/core/promise.h"

using ara::diag::OperationCycleStateType;

namespace ara
{
namespace diag
{
namespace dem
{
namespace service
{

OperationCycleImpl::OperationCycleImpl(const ara::com::InstanceIdentifier& instance_id,
    ara::diag::dem::opcycle::OperationCycle* operation_cycle)
    : Skeleton(instance_id)
    , operation_cycle_(operation_cycle)
{
    // register setter for fields
    State.RegisterSetHandler(
        [this](const OperationCycleStateType& state) { return HandleOperationCycleStateSet(state); });
    // initialize fields
    State.Update(OperationCycleStateType::kEnd);
}

ara::core::Future<OperationCycleStateType> OperationCycleImpl::HandleOperationCycleStateSet(
    const OperationCycleStateType& state)
{
    operation_cycle_->SetOperationCycleState(state);
    ara::core::Promise<OperationCycleStateType> promise;
    promise.set_value(std::move(operation_cycle_->GetOperationCycleState()));
    return promise.get_future();
}

void OperationCycleImpl::Notify(const OperationCycleStateType state)
{
    State.Update(state);
}

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara
