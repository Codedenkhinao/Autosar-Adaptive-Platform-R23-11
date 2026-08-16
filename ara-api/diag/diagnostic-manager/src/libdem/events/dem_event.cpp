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

#include "dem/events/dem_event.h"

#include <string>
#include <limits>

#include "boost/property_tree/ptree.hpp"

#include "ara/com/types.h"
#include "ara/log/logger.h"

#include "ara/diag/impl_type_initmonitorreasontype.h"
using ara::diag::InitMonitorReasonType;

#include "dem/condition/enable_condition_group.h"
#include "counter_debounce.h"
#include "debounce_manager.h"
#include "dem/events/dem_dtc.h"
#include "dem/events/diagnostic_monitor_manager.h"
#include "no_debounce.h"
#include "dem/types/debouncing_state.h"
#include "dem/types/dtc_status.h"
#include "ara/diag/impl_type_monitoractiontype.h"
using ara::diag::MonitorActionType;
#include "ara/diag/impl_type_operationcyclestatetype.h"
using ara::diag::OperationCycleStateType;

using ara::diag::dem::types::EventStatus;

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

static ara::log::Logger& logger()
{
    static ara::log::Logger& loggerInstance = ara::log::CreateLogger("EVLO", "DemEvent logger instance");
    return loggerInstance;
}

DemEvent::DemEvent(const boost::property_tree::ptree& config,
    const ara::core::Optional<boost::property_tree::ptree> debounceConfig)
    : clearEventBehavior_(ClearEventBehavior::undefined)
    , diagnosticEvent_((ara::com::InstanceIdentifier(
                           ("SOME/IP:" + std::to_string(config.get<uint32_t>("cmwDiagEventSvcInstId"))).c_str())),
          this)
    , dtc_ref_(nullptr)
    , enable_condition_group_ptr_(nullptr)
    , failure_cycle_counter_(0)
    , failure_cycle_counter_threshold_(config.get<uint8_t>("fccThreshold"))
    , memEntryStorageTrigger_(static_cast<DiagnosticMemoryEntryStorageTriggerEnum>(
          config.get<int>("DiagnosticCommonProps.memoryEntryStorageTrigger", 0)))
    , aging_allowed_(config.get<bool>("agingAllowed"))
    , aging_counter_(0)
    , clearAllowed_(true)
    , is_operation_cycle_started_(false)
    , eventStatusHandler_([this](const EventStatus eventStatus) { diagnosticEvent_.Notify(eventStatus); })
{
    if (aging_allowed_) {
        aging_cycle_counter_threshold_ = config.get<uint8_t>("agingCycleCounterThreshold");
    }

    const auto clearAllowedEnumValue = config.get<std::string>("eventClearAllowed", "");
    if (clearAllowedEnumValue.compare("requiresCallbackExecution") == 0) {
        clearAllowed_ = false;
    }

    const auto clearEventBehaviorEnum = config.get<std::string>("clearEventBehavior", "");
    if (clearEventBehaviorEnum.compare("noStatusByteChange") == 0) {
        clearEventBehavior_ = ClearEventBehavior::noStatusByteChange;
    } else if (clearEventBehaviorEnum.compare("onlyThisCycleAndReadiness") == 0) {
        clearEventBehavior_ = ClearEventBehavior::onlyThisCycleAndReadines;
    }

    if (!debounceConfig || debounceConfig->empty() || debounceConfig->get<uint8_t>("type") == NO_DEBOUNCE) {
        debounce_manager_ = std::make_shared<NoDebounce>(this);
    } else if (debounceConfig->get<uint8_t>("type") == COUNTER_BASED) {
        debounce_manager_ = std::make_shared<CounterBasedDebounce>(this, *debounceConfig);
    } else {
        logger().LogWarn() << "Chosen debounce algorithm is not (yet) supported, assuming no debouncing.";
        debounce_manager_ = std::make_shared<NoDebounce>(this);
    }
}

void DemEvent::RegisterDiagnosticMonitor(DiagnosticMonitor::Ptr monitor)
{
    if (!monitor) {
        logger().LogWarn() << "No Diagnostic Monitor given when trying to register one.";
        return;
    }

    diagnosticMonitor_ = monitor;

    // subscribe to MonitorAction events once when the service becomes available
    diagnosticMonitor_->OnServiceAvailabilityChanged([this](bool serviceAvailable) {
        const auto& optionalEvent = diagnosticMonitor_->GetMonitorActionEvent();
        if (serviceAvailable && optionalEvent) {
            auto& monitorActionEvent = optionalEvent->get();
            if (!monitorActionEvent.IsSubscribed()) {
                monitorActionEvent.SetReceiveHandler([this]() { MonitorActionEventReceived(); });
                monitorActionEvent.Subscribe(1);
            }
        }
    });
}

void DemEvent::RegisterDtc(std::shared_ptr<DemDtc> dtc)
{
    dtc_ref_ = dtc;
}

void DemEvent::RegisterEnableConditionGroup(std::shared_ptr<condition::EnableConditionGroup> group)
{
    if (!group) {
        logger().LogWarn() << "No EnableCondition group given when trying to register one.";
        return;
    }

    enable_condition_group_ptr_ = group;

    enable_condition_group_ptr_->OnEnableConditionGroupStatusChanged([this]() {
        if (enable_condition_group_ptr_->CheckConditionGroup() && diagnosticMonitor_) {
            diagnosticMonitor_->InitMonitor(InitMonitorReasonType::kReenabled);
        }
    });
}

uint8_t DemEvent::GetDebouncingOfEvent()
{
    int8_t currentFDC = debounce_manager_->GetFaultDetectionCounter();
    auto lastReportedAction = debounce_manager_->GetLastReportedMonitorAction();
    bool enableConditionFulfiled = true;

    if (enable_condition_group_ptr_) {
        enableConditionFulfiled = enable_condition_group_ptr_->CheckConditionGroup();
    }

    DebouncingState debouncingState(currentFDC, enableConditionFulfiled, lastReportedAction);

    return debouncingState.Get();
}

int8_t DemEvent::GetFaultDetectionCounter()
{
    return debounce_manager_->GetFaultDetectionCounter();
}

ClearEventBehavior DemEvent::GetClearEventBehavior() const noexcept
{
    return clearEventBehavior_;
}

std::shared_ptr<DebounceManager> DemEvent::GetDebounceManager() const noexcept
{
    return debounce_manager_;
}

std::shared_ptr<DemDtc> DemEvent::GetDtc()
{
    return dtc_ref_;
}

DiagnosticMemoryEntryStorageTriggerEnum DemEvent::GetMemEntryStorageTrig()
{
    return memEntryStorageTrigger_;
}

const EventStatus& DemEvent::GetStatus() const noexcept
{
    return eventStatusHandler_.GetStatus();
}

bool DemEvent::IsClearAllowed() const noexcept
{
    return clearAllowed_;
}

void DemEvent::ResetEventDebounceStatus()
{
    debounce_manager_->ResetDebounceStatus();
}

void DemEvent::SetClearAllowed(bool allowed)
{
    clearAllowed_ = allowed;
}

void DemEvent::SetDebouncedStatus(MonitorActionType actionType)
{
    std::lock_guard<std::mutex> lock(statusUpdateMutex_);

    bool thresholdReached = false;
    if (actionType == MonitorActionType::kFailed) {
        if (!dtc_ref_->GetStatus().Get(types::DTCStatusBit::kTestFailedThisOperationCycle)) {
            failure_cycle_counter_++;
        }

        thresholdReached = failure_cycle_counter_ >= failure_cycle_counter_threshold_;
        if (thresholdReached) {
            failure_cycle_counter_ = 0;
        }
    }

    eventStatusHandler_.SetStatus(actionType);
    dtc_ref_->SetStatus(actionType, thresholdReached);
}

void DemEvent::SetEventStatus(MonitorActionType actionType)
{
    if (!is_operation_cycle_started_) {
        return;
    }

    if (enable_condition_group_ptr_) {
        if (!(enable_condition_group_ptr_->CheckConditionGroup())) {
            return;
        }
    }

    debounce_manager_->IndicateReportedStatus(actionType);
    dtc_ref_->CheckAndHandleStorage(actionType);
}

void DemEvent::DtcClearedCallback()
{
    if (diagnosticMonitor_) {
        diagnosticMonitor_->InitMonitor(InitMonitorReasonType::kClear);
    }

    debounce_manager_->ResetDebounceStatus();
}

void DemEvent::ReportOperationCycleStateTransition(const OperationCycleStateType new_state)
{
    if (diagnosticMonitor_ && new_state == OperationCycleStateType::kStart) {
        diagnosticMonitor_->InitMonitor(InitMonitorReasonType::kRestart);
    }

    if (!is_operation_cycle_started_) {
        if (new_state == OperationCycleStateType::kStart) {
            // start operation cycle here
            is_operation_cycle_started_ = true;
            eventStatusHandler_.OpCycleStartedStatusChange();  // Change status bits
            dtc_ref_->OpCycleStartedStatusChange();
        }
    } else {
        if (new_state == OperationCycleStateType::kStart) {
            // RESTART
            eventStatusHandler_.OpCycleStoppedStatusChange();
            dtc_ref_->OpCycleStoppedStatusChange();
            eventStatusHandler_.OpCycleStartedStatusChange();
            dtc_ref_->OpCycleStartedStatusChange();
            is_operation_cycle_started_ = true;

            // Notify debounce_manager_ that a new Operation Cycle started
            debounce_manager_->ResetOnOperationCycleChange();
        } else {
            // Operation Cycle has ended
            ProcessEndOfOperationCycle();

            // Stopped
            is_operation_cycle_started_ = false;
            eventStatusHandler_.OpCycleStoppedStatusChange();  // Change status bits
            dtc_ref_->OpCycleStoppedStatusChange();  // Change status bits
        }
    }
}

void DemEvent::ProcessEndOfOperationCycle()
{
    // If no test_result FAILED is reported this operation cycle
    if (!dtc_ref_->GetStatus().Get(types::DTCStatusBit::kTestFailedThisOperationCycle)) {
        aging_counter_++;
        bool thresholdReached = (aging_counter_ >= aging_cycle_counter_threshold_);

        if (thresholdReached) {
            dtc_ref_->Clear();
        }

        dtc_ref_->ProcessEndOfOperationCycle(thresholdReached);
    }
    // ToDo stored event shall be deleted from event memory
}

void DemEvent::MonitorActionEventReceived()
{
    const auto& optionalEvent = diagnosticMonitor_->GetMonitorActionEvent();
    if (!optionalEvent) {
        return;
    }

    auto& monitorActionEvent = optionalEvent->get();
    // execute callback for every samples in the context of GetNewSamples
    monitorActionEvent.GetNewSamples(
        [this](auto sample) { this->ProcessMonitorActionEvent(*sample); }, std::numeric_limits<size_t>::max());
}

service::DiagnosticEventImpl& DemEvent::GetDiagnosticEventInterface()
{
    return diagnosticEvent_;
}

void DemEvent::ProcessMonitorActionEvent(MonitorActionType actionType)
{
    if (!is_operation_cycle_started_)
        return;

    switch (actionType) {
    case MonitorActionType::kPassed:
    case MonitorActionType::kFailed:
    case MonitorActionType::kPrepassed:
    case MonitorActionType::kPrefailed:
        SetEventStatus(actionType);
        break;
    case MonitorActionType::kResetDebouncing:
        debounce_manager_->ResetDebounceStatus();
        break;
    default:
        break;
    }

    if (actionType == MonitorActionType::kResetTestFailed) {
        ResetStatus();
    }
}

void DemEvent::ResetStatus() noexcept
{
    eventStatusHandler_.Reset();
    dtc_ref_->ResetStatus();
}

void DemEvent::ClearStatus() noexcept
{
    eventStatusHandler_.Clear();
    dtc_ref_->ClearStatus();

    failure_cycle_counter_ = 0;
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
