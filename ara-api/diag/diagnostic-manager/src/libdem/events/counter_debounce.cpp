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

#include "counter_debounce.h"

#include "boost/property_tree/ptree.hpp"

#include "ara/diag/impl_type_monitoractiontype.h"
using ara::diag::MonitorActionType;

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

CounterBasedDebounce::CounterBasedDebounce(DemEvent* event, const boost::property_tree::ptree& config)
    : DebounceManager(event)
    , test_fail_reached_(false)
    , test_passed_reached_(false)
    , debounce_counter_(0)
{
    params_.counter_failed_threshold_ = config.get<int16_t>("counterFailedThreshold");
    params_.counter_passed_threshold_ = config.get<int16_t>("counterPassedThreshold");
    params_.decrement_step_size_ = config.get<int8_t>("counterDecrementStepSize");
    params_.increment_step_size_ = config.get<int8_t>("counterIncrementStepSize");

    if (config.get<bool>("counterJumpUp")) {
        params_.counter_jump_up_value_ = config.get<int8_t>("counterJumpUpValue");
        params_.counter_jump_up_ = true;
    }

    if (config.get<bool>("counterJumpDown")) {
        params_.counter_jump_down_value_ = config.get<int8_t>("counterJumpDownValue");
        params_.counter_jump_down_ = true;
    }
}

void CounterBasedDebounce::IndicateReportedStatus(MonitorActionType actionType)
{
    lastReportedMonitorAction_ = actionType;

    switch (*lastReportedMonitorAction_) {
    case MonitorActionType::kPrefailed:
        if (!test_fail_reached_) {
            CheckJumpUp();
            debounce_counter_ += params_.increment_step_size_;
        }
        break;

    case MonitorActionType::kPrepassed:
        if (!test_passed_reached_) {
            CheckJumpDown();
            debounce_counter_ -= params_.decrement_step_size_;
        }
        break;

    case MonitorActionType::kFailed:
        debounce_counter_ = params_.counter_failed_threshold_;
        break;

    case MonitorActionType::kPassed:
        debounce_counter_ = params_.counter_passed_threshold_;
        break;

    default:  // Nothing to do
        break;
    }

    CheckConditions();
}

void CounterBasedDebounce::CheckConditions()
{
    if (debounce_counter_ >= params_.counter_failed_threshold_) {
        NotifyEvent(MonitorActionType::kFailed);
        test_fail_reached_ = true;
        debounce_counter_ = params_.counter_failed_threshold_;
    } else if (debounce_counter_ <= params_.counter_passed_threshold_) {
        NotifyEvent(MonitorActionType::kPassed);
        test_passed_reached_ = true;
        debounce_counter_ = params_.counter_passed_threshold_;
    } else {
        test_passed_reached_ = false;
        test_fail_reached_ = false;
    }
}

void CounterBasedDebounce::ResetOnOperationCycleChange()
{
    debounce_counter_ = 0;
}

int8_t CounterBasedDebounce::GetFaultDetectionCounter()
{
    int8_t fault_detection_counter = 0;

    if (0 != debounce_counter_) {
        if (params_.counter_failed_threshold_ == debounce_counter_) {
            fault_detection_counter = 127;
        } else if (params_.counter_passed_threshold_ == debounce_counter_) {
            fault_detection_counter = -128;
        } else if (debounce_counter_ < 0) {
            if (0 == params_.counter_passed_threshold_) {
                fault_detection_counter = 0;
            } else {
                fault_detection_counter
                    = (static_cast<int32_t>(debounce_counter_) * (-128)) / params_.counter_passed_threshold_;
            }

            if (0 == fault_detection_counter) {
                fault_detection_counter = -1;
            }
        } else {
            if (0 == params_.counter_failed_threshold_) {
                fault_detection_counter = 0;
            } else {
                fault_detection_counter
                    = (static_cast<int32_t>(debounce_counter_) * 127) / params_.counter_failed_threshold_;
            }

            if (0 == fault_detection_counter) {
                fault_detection_counter = 1;
            }
        }
    }

    return fault_detection_counter;
}

void CounterBasedDebounce::ResetDebounceStatus()
{
    debounce_counter_ = 0;
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
