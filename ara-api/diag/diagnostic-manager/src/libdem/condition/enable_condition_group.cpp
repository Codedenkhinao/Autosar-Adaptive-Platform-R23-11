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

#include "dem/condition/enable_condition_group.h"

#include "boost/property_tree/ptree.hpp"

namespace ara
{
namespace diag
{
namespace dem
{
namespace condition
{

EnableConditionGroup::EnableConditionGroup(const boost::property_tree::ptree& config)
{
    /* Read enable conditions associated to this condition group */
    for (auto& condition : config.get_child("group")) {
        EnableCondition econdition{condition.second.get_value<bool>()};
        conditions_.push_back(econdition);
    }

    InitCallbacks();
}

void EnableConditionGroup::InitCallbacks()
{
    for (auto& econdition : conditions_) {
        econdition.OnEnableConditionStatusChanged([&]() {
            if (this->CheckConditionGroup() != this->currentState_) {
                currentState_ = !currentState_;
                for (auto& callback : callbacks_) {
                    callback();
                }
            }
        });
    }
    currentState_ = CheckConditionGroup();
}

bool EnableConditionGroup::CheckConditionGroup()
{
    bool ret = true;
    for (EnableCondition cond : conditions_) {
        if (!cond.CheckCondition()) {
            ret = false;
        }
    }
    return ret;
}

void EnableConditionGroup::OnEnableConditionGroupStatusChanged(StatusChangedCallback callback)
{
    callbacks_.push_back(callback);
}

ara::core::Vector<EnableCondition>& EnableConditionGroup::GetConditions()
{
    return conditions_;
}

} /* namespace condition */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */
