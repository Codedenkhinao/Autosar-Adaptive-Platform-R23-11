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

#ifndef SOURCE_DEM_CONDITION_ENABLE_CONDITION_H_
#define SOURCE_DEM_CONDITION_ENABLE_CONDITION_H_

#include <functional>
#include "ara/core/vector.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace condition
{

/**
 * \brief EnableCondition
 */
class EnableCondition final
{
public:
    explicit EnableCondition(bool init_value);

    bool CheckCondition();

    /**
     * \brief SetCondition - based on the classic EnableCondition and StorageCondition interfaces.
     *
     * \param ConditionFulfilled Determines whether the condition is fulfilled or not.
     */
    void SetCondition(bool ConditionFulfilled);

    /// @brief The callback function is a simple function without any arguments.
    ///
    /// The current value of this condition is accessed via CheckCondition
    ///
    /// @uptrace{SWS_DM_00069}
    using StatusChangedCallback = std::function<void()>;

    /// @brief Registers callback fuction for status changes
    ///
    /// The provided @a callback is called whenever the status of this condition changes.
    ///
    /// @param callback The function to call
    ///
    /// @uptrace{SWS_DM_00069}
    void OnEnableConditionStatusChanged(StatusChangedCallback callback);

private:
    bool state_;
    /// @brief Storage of callbacks that have subscribed to EnableConditionStautsChanged events
    ara::core::Vector<StatusChangedCallback> callbacks_;
};

} /* namespace condition */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DEM_CONDITION_ENABLE_CONDITION_H_
