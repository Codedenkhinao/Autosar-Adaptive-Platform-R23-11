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

#ifndef SOURCE_DEM_CONDITION_ENABLE_CONDITION_GROUP_H_
#define SOURCE_DEM_CONDITION_ENABLE_CONDITION_GROUP_H_

#include <memory>
#include <functional>

#include "boost/property_tree/ptree_fwd.hpp"

#include "ara/core/vector.h"

#include "dem/condition/enable_condition.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace condition
{

class EnableConditionGroup
{
public:
    typedef std::shared_ptr<EnableConditionGroup> Ptr;

    explicit EnableConditionGroup(const boost::property_tree::ptree& config);
    virtual ~EnableConditionGroup() = default;
    EnableConditionGroup(const EnableConditionGroup&) = default;
    EnableConditionGroup(EnableConditionGroup&&) noexcept = default;
    EnableConditionGroup& operator=(const EnableConditionGroup&) = default;
    EnableConditionGroup& operator=(EnableConditionGroup&&) noexcept = default;

    bool CheckConditionGroup();

    /// @brief The callback function is a simple function without any arguments.
    ///
    /// The current value of this condition is accessed via CheckConditionGroup
    ///
    /// @uptrace{SWS_DM_00069}
    using StatusChangedCallback = std::function<void()>;

    /// @brief Sets a callback function that is called whenever the status of this condition changes.
    ///
    /// @param callback The function to call
    ///
    /// @uptrace{SWS_DM_00069}
    void OnEnableConditionGroupStatusChanged(StatusChangedCallback callback);

    /// @brief Provides access to the individual enable conditions
    ///
    /// @returns
    ara::core::Vector<EnableCondition>& GetConditions();

protected:
    /// @brief Initializes the callbacks to the individual EnableConditions.
    ///
    /// Afterwards this group gets notified whenever a condition changes
    void InitCallbacks();
    /// @brief Storage of callback functions that have subscribed to StatusChanged events
    ara::core::Vector<StatusChangedCallback> callbacks_;
    /// @brief Current status of this condition group
    bool currentState_{false};
    ara::core::Vector<EnableCondition> conditions_;
};

} /* namespace condition */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DEM_CONDITION_ENABLE_CONDITION_GROUP_H_
