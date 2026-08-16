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

#ifndef SOURCE_DEM_EVENTS_COUNTER_DEBOUNCE_H_
#define SOURCE_DEM_EVENTS_COUNTER_DEBOUNCE_H_

#include <cstdint>
#include <memory>

#include "boost/property_tree/ptree_fwd.hpp"

#include "ara/diag/impl_type_monitoractiontype.h"

#include "debounce_manager.h"
#include "dem/events/dem_event.h"
#include "dem/types/std_types.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief CounterBasedDebounce class that implements Counter based debouncing.
class CounterBasedDebounce : public DebounceManager
{
public:
    /// @brief Constructs a CounterBasedDebounce object with given @a event and debounce @a config
    ///
    /// @param event the event associated with this instance
    /// @param config the debounce config that shall be used to build this instance
    CounterBasedDebounce(DemEvent* event, const boost::property_tree::ptree& config);

    virtual ~CounterBasedDebounce() = default;

    /// @brief Processes reported status requests from associated Demevent object
    ///
    /// @param actionType the reported MonitorAction from the event
    ///
    /// @uptrace{SWS_DM_00019}
    /// @uptrace{SWS_DM_00020}
    /// @uptrace{SWS_DM_00021}
    /// @uptrace{SWS_DM_00029}
    void IndicateReportedStatus(ara::diag::MonitorActionType actionType) override;

    /// @brief Access the current fault detection counter value, linearily calculated from the debounce_counter
    ///
    /// @returns the current fault detection counter value
    ///
    /// @uptrace{SWS_DM_00017}
    int8_t GetFaultDetectionCounter() override;

    /// @brief Performs required operations for Operation Cycle state change
    ///
    /// @uptrace{SWS_DM_00039}
    void ResetOnOperationCycleChange() override;

    /// @brief Resets fault detection counter
    ///
    /// @uptrace{SWS_DM_00040}
    void ResetDebounceStatus() override;

private:
    /// @brief Checks jump conditions and sets debounce counter accordingly.
    ///
    /// If jump conditions are met then this method sets the internal
    /// debounce counter to the configured jumpDownValue.
    ///
    /// @uptrace{SWS_DM_00023}
    void CheckJumpDown();

    /// @brief Checks jump conditions and sets debounce counter accordingly.
    ///
    /// If jump conditions are met then this method sets the internal
    /// debounce counter to the configured jumpUpValue.
    ///
    /// @uptrace{SWS_DM_00022}
    void CheckJumpUp();

    /// @brief CheckConditions notifies associated Event on debounce criteria
    /// fulfillment
    ///
    /// @uptrace{SWS_DM_00024}
    /// @uptrace{SWS_DM_00025}
    void CheckConditions();

    /// @brief Counter based parameters
    ///
    /// (failed/passed threshold, jump up/down
    /// values etc.) from dem/types/std_types.h
    CounterBasedParams params_;

    /// @brief Boolean var for handling criteria fullfilment
    bool test_fail_reached_;

    /// @brief Boolean var for handling criteria fullfilment
    bool test_passed_reached_;

    /// @brief The debounce counter
    int16_t debounce_counter_;
};

/// @brief Check Jump-Down criteria and return if it is fulfilled or not
///
/// @uptrace{SWS_DM_00023}
inline void CounterBasedDebounce::CheckJumpDown()
{
    if (params_.counter_jump_down_) {
        if (debounce_counter_ > params_.counter_jump_down_value_) {
            // PREFAILED - test results received so far
            debounce_counter_ = params_.counter_jump_down_value_;
        }
    }
}

/// @brief Check Jump-Up criteria and return if it is fulfilled or not
///
/// @uptrace{SWS_DM_00022}
inline void CounterBasedDebounce::CheckJumpUp()
{
    if (params_.counter_jump_up_) {
        if (debounce_counter_ < params_.counter_jump_up_value_) {
            // PREFAILED - test results received so far
            debounce_counter_ = params_.counter_jump_up_value_;
        }
    }
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // SOURCE_DEM_EVENTS_COUNTER_DEBOUNCE_H_
