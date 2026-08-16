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

#ifndef ARA_DIAG_DEM_EVENTS_DEM_EVENT_H_
#define ARA_DIAG_DEM_EVENTS_DEM_EVENT_H_

#include <memory>
#include <mutex>

#include "boost/property_tree/ptree_fwd.hpp"
#include "ara/core/optional.h"

#include "ara/diag/impl_type_monitoractiontype.h"
#include "ara/diag/impl_type_operationcyclestatetype.h"

#include "dem/condition/enable_condition_group_fwd.h"
#include "dem/events/debounce_manager_fwd.h"
#include "dem/events/dem_dtc_fwd.h"
#include "dem/events/diagnostic_monitor.h"
#include "dem/events/event_status_handler.h"
#include "dem/service_skeleton/diagnostic_event_impl.h"
#include "dem/types/event_status.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief This enum defines the possible values for the ClearEventBehavior setting
/// which have been defined in the config extract
enum ClearEventBehavior
{
    noStatusByteChange = 0,
    onlyThisCycleAndReadines,
    undefined
};

/// @brief DemEvent class. Represents the functionality of one diagnostic event.
///
/// @uptrace{SWS_DM_00007}
/// @uptrace{SWS_DM_00213}
/// @uptrace{SWS_DM_00237}
/// @uptrace{SWS_DM_00150}
/// @uptrace{SWS_DM_00151}
/// @uptrace{SWS_DM_00152}
class DemEvent
{
public:
    typedef std::shared_ptr<DemEvent> Ptr;

    /// @brief Constructor of DemEvent.
    ///
    /// @param config the config object.
    /// @param debounceConfig the configuration used to create a debounce manager which is empty by default
    ///
    /// @uptrace{SWS_DM_00013}
    explicit DemEvent(const boost::property_tree::ptree& config,
        const ara::core::Optional<boost::property_tree::ptree> debounceConfig = {});

    DemEvent(const DemEvent&) = delete;

    virtual ~DemEvent() = default;

    void RegisterDtc(std::shared_ptr<DemDtc> dtc);

    /// @brief Sets the DiagnosticMonitor proxy that is mapped to this event
    ///
    /// @param monitor The wrapper of the DiagnosticMonitor proxy
    void RegisterDiagnosticMonitor(DiagnosticMonitor::Ptr monitor);

    /// @brief Registers an EnableConditionGroup for this event.
    ///
    /// The event is notified via a callback whenever the status of the group changes
    ///
    /// @param group The condition group that is mapped to this event
    ///
    /// @uptrace{SWS_DM_00069}
    void RegisterEnableConditionGroup(std::shared_ptr<condition::EnableConditionGroup> group);

    /// @brief Calculates a byte representation of the current debounce state from the FDC.
    ///
    /// @returns the byte representation of the debounce state
    uint8_t GetDebouncingOfEvent();

    /// @brief Accesses the current fault detection counter value through the DebounceManager.
    ///
    /// @returns the current FDC associated with this dem event
    int8_t GetFaultDetectionCounter();

    /// @brief The ClearEventBehavior setting is used to determine if event and dtc status bytes
    /// need to be reset when a dtc is cleared
    ///
    /// @return Enum for the clearEventBehavior value that has been read from the config
    /// @note if no clearEventBehavior has been defined, "ClearEventBehavior.undefined" is returned
    ///
    /// @uptrace{SWS_DM_00123}
    ClearEventBehavior GetClearEventBehavior() const noexcept;

    std::shared_ptr<DebounceManager> GetDebounceManager() const noexcept;

    std::shared_ptr<DemDtc> GetDtc();

    DiagnosticMemoryEntryStorageTriggerEnum GetMemEntryStorageTrig();

    /// @brief Access the status of the event using its StatusHandler.
    ///
    /// @returns the current status of the event
    const types::EventStatus& GetStatus() const noexcept;

    /// @brief Defines whether the dtc that is mapped to this event can be cleared
    ///
    /// @return true if the associated dtc can be cleared, else false
    ///
    /// @uptrace{SWS_DM_00119}
    bool IsClearAllowed() const noexcept;

    /// @brief Resets debounce counter
    ///
    /// @uptrace{SWS_DM_00026}
    void ResetEventDebounceStatus();

    /// @brief If the interface SetClearAllowed is called the DM shall use the value of
    /// the parameter IsClearAllowed as the new clear allowed state.
    ///
    /// @param clearAllowed A value of "false" will
    /// forbid, a value of "true" will allow a clear DTC operation.
    ///
    /// @uptrace{SWS_DM_00120}
    void SetClearAllowed(bool clearAllowed);

    /// @brief Called by the debounce manager after debouncing to set the UDS and event status bytes.
    ///
    /// @param new_status New event status after debouncing
    ///
    /// @uptrace{SWS_DM_00214}
    /// @note This will always be called with either kPassed or kFailed.
    void SetDebouncedStatus(ara::diag::MonitorActionType actionType);

    /// @brief SetEventStatus
    ///
    /// @uptrace{SWS_DM_00167}
    /// @uptrace{SWS_DM_00214}
    /// @uptrace{SWS_DM_00073}
    /// @uptrace{SWS_DM_00074}
    /// @uptrace{SWS_DM_00075}
    void SetEventStatus(ara::diag::MonitorActionType actionType);

    /// @brief Callback that is called when a DTC that is mapped to this event is
    /// cleared successfully.
    ///
    /// This method may report to a mapped diagnostic monitor and reset the debounce status if
    /// configured.
    ///
    /// @uptrace{SWS_DM_00067}
    /// @uptrace{SWS_DM_00086}
    void DtcClearedCallback();

    /// @brief Called from associated Operation cycle when a state transition occurs
    ///
    /// @param newState New state of the OperationCycle
    ///
    /// @uptrace{SWS_DM_00169}
    /// @uptrace{SWS_DM_00192}
    /// @uptrace{SWS_DM_00068}
    /// @uptrace{SWS_DM_00069}
    void ReportOperationCycleStateTransition(const ara::diag::OperationCycleStateType newState);

    service::DiagnosticEventImpl& GetDiagnosticEventInterface();

protected:
    /// @brief This method is called by the diagnostic monitor whenever a
    /// MonitorAction event is received.
    void MonitorActionEventReceived();

    /// @brief Processes the received MonitorAction event
    ///
    /// @param actionType The received event
    ///
    /// @uptrace{SWS_DM_00013}
    /// @uptrace{SWS_DM_00089}
    /// @uptrace{SWS_DM_00019}
    /// @uptrace{SWS_DM_00167}
    /// @uptrace{SWS_DM_00020}
    /// @uptrace{SWS_DM_00021}
    /// @uptrace{SWS_DM_00029}
    /// @uptrace{SWS_DM_00026}
    /// @uptrace{SWS_DM_00214}
    /// @uptrace{SWS_DM_00215}
    void ProcessMonitorActionEvent(ara::diag::MonitorActionType actionType);

    /// @brief End of Operation Cycle processing
    ///
    /// @uptrace{SWS_DM_00218}
    /// @uptrace{SWS_DM_00241}
    /// @uptrace{SWS_DM_00243}
    void ProcessEndOfOperationCycle();

    /// @brief Reset the event and uds status.
    ///
    /// @uptrace{SWS_DM_00215}
    void ResetStatus() noexcept;

    /// @brief Clear the Event and DTC status and resets them to default values.
    void ClearStatus() noexcept;

    /// @brief Defines the configured behavior for clear events
    ClearEventBehavior clearEventBehavior_;

    /// @brief Pointer to DebounceManager onject
    std::shared_ptr<DebounceManager> debounce_manager_;

    /// @brief The implementation of the IO services for event setting.
    service::DiagnosticEventImpl diagnosticEvent_;

    /// @brief DiagnosticMonitor Proxy that is mapped to this event
    DiagnosticMonitor::Ptr diagnosticMonitor_;

    /// @brief Reference to associated DTC.
    std::shared_ptr<DemDtc> dtc_ref_;

    /// @brief Pointer to DebounceManager onject
    std::shared_ptr<condition::EnableConditionGroup> enable_condition_group_ptr_;

    /// @brief The failure cycle counter
    uint32_t failure_cycle_counter_;

    /// @brief The failure cycle counter threshold
    const uint32_t failure_cycle_counter_threshold_;

    /// @brief Defines trigger when to store a memory entry
    DiagnosticMemoryEntryStorageTriggerEnum memEntryStorageTrigger_;

    /// @brief Is true if aging allowed, false otherwise.
    bool aging_allowed_;

    /// @brief Aging Counter value.
    uint8_t aging_counter_;

    /// @brief Aging Cycle Counter Threshold value.
    uint8_t aging_cycle_counter_threshold_;

    /// @brief A values of false will forbid clearing of the associated DTC, true will allow it
    bool clearAllowed_;

    /// @brief Is true if Operation Cycle is started, false otherwise.
    bool is_operation_cycle_started_;

    /// @brief A lock for keeping the status update of event and dtc atomic from event side
    std::mutex statusUpdateMutex_;

    ///@brief The status handler for EventStatus related changes
    EventStatusHandler eventStatusHandler_;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIAG_DEM_EVENTS_DEM_EVENT_H_
