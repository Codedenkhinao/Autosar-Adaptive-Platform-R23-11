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

#ifndef APD_SM_STATE_MANAGEMENT_TRIGGER_IN_OUT_H_
#define APD_SM_STATE_MANAGEMENT_TRIGGER_IN_OUT_H_

#include "maaz/sm/triggerinout_skeleton.h"
#include "state_request_buffer.h"
#include "ara/core/future.h"
#include <memory>

namespace apd
{
namespace sm
{

class TriggerInOutService : public maaz::sm::skeleton::TriggerInOutSkeleton
{
    using Skeleton = maaz::sm::skeleton::TriggerInOutSkeleton;

public:
    /// @brief Initializes a new instance of this service with the given instance id
    ///
    /// @param instance_id Instance identifier required by ara com
    /// @param stateRequestBuffer Buffer of all state requests for StateManager.
    TriggerInOutService(ara::com::InstanceIdentifier instance_id,
        std::shared_ptr<StateRequestBuffer> stateRequestBuffer);

    ara::core::Future<maaz::sm::FGStateTransition> SetTrigger(maaz::sm::FGStateTransition transition);

    /// @brief Initializes the service interface, registers set handler and initializes the field.
    void InitializeService();

private:
    ara::core::Vector<ara::core::String> splitStateTransitionString(maaz::sm::FGStateTransition transition);

    std::shared_ptr<StateRequestBuffer> stateRequestBuffer_;
};

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_STATE_MANAGEMENT_TRIGGER_IN_OUT_H_
