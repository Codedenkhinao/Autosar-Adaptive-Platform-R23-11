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

#include "dem/dem_runtime_context.h"
#include <fstream>
#include <iostream>
#include <string>

#include "ara/core/vector.h"
#include "ara/log/logger.h"

#include "dem/condition/enable_condition_group.h"
using ara::diag::dem::condition::EnableConditionGroup;
#include "dem/events/dem_dtc.h"
#include "events/dem_dtc_group.h"
#include "dem/events/dem_event.h"
#include "dem/opcycle/operation_cycle.h"
#include "dem/service_skeleton/clear_dtc_impl.h"
using ara::diag::dem::service::ClearDtcImpl;
#include "dem/service_skeleton/dtc_information_impl.h"
#include "dem/events/diagnostic_monitor_manager.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace runtime
{

using event::DiagnosticMonitorManager;

static ara::log::Logger& logger()
{
    static ara::log::Logger& loggerInstance = ara::log::CreateLogger("DRCX", "DemRuntimeContext");
    return loggerInstance;
}

/* ToDo Configuration info should be stored in NV memory, and re-stored at
 * initialization */
DemRuntimeContext::DemRuntimeContext(const boost::property_tree::ptree& config)
    : dmConfig_(config)
    , clearDtc_(std::make_unique<ClearDtcImpl>((ara::com::InstanceIdentifier(
          ("SOME/IP:" + std::to_string(dmConfig_.get<uint32_t>("ClearDTC.cmwClearDtcSvcInstId"))).c_str()))))
{
    UpdateConfiguration();
}

std::shared_ptr<event::DemEvent> DemRuntimeContext::GetEvent(uint32_t id) const
{
    auto event_it(events_.find(id));

    if (event_it == events_.end()) {
        return nullptr;
    }

    return event_it->second;  // not in map
}

std::shared_ptr<opcycle::OperationCycle> DemRuntimeContext::GetOperationCycle(uint32_t id) const
{
    auto op_cycle_it(operation_cycles_.find(id));

    if (op_cycle_it != operation_cycles_.end()) {
        return op_cycle_it->second;
    }

    return nullptr;  // not in map
}

std::shared_ptr<event::DemDtc> DemRuntimeContext::GetDtc(uint32_t id) const
{
    std::shared_ptr<event::DemDtc> result = nullptr;

    auto dtc_it(dtcs_.find(id));

    if (dtc_it != dtcs_.end()) {
        result = dtc_it->second;
    }

    return result;
}

ara::core::Vector<std::shared_ptr<event::DemDtc>> DemRuntimeContext::GetDtcs() const
{
    ara::core::Vector<std::shared_ptr<event::DemDtc>> listOfAllDTCs;
    listOfAllDTCs.reserve(dtcs_.size());

    for (const auto& each : dtcs_) {
        listOfAllDTCs.push_back(each.second);
    }

    return listOfAllDTCs;
}

eventdata::DidConfiguration::Ptr DemRuntimeContext::GetDidById(uint32_t didId)
{
    eventdata::DidConfiguration::Ptr result = nullptr;
    auto did_it(dids_.find(didId));

    if (did_it != dids_.end()) {
        result = did_it->second;
    }

    return result;
}

std::shared_ptr<event::DemDtc> DemRuntimeContext::GetDtcForUdsId(uint32_t udsDtcValue) const
{
    auto result(dtcIdMapping_.find(udsDtcValue));

    if (result != dtcIdMapping_.end()) {
        return this->GetDtc(result->second);
    }

    return nullptr;
}

event::DemDtcGroup::Ptr DemRuntimeContext::GetDtcGroup(uint32_t groupNumber) const
{
    event::DemDtcGroup::Ptr result = nullptr;

    auto dtc_it(dtcGroups_.find(groupNumber));

    if (dtc_it != dtcGroups_.end()) {
        result = dtc_it->second;
    }

    return result;
}

event::DemDiagnosticCommonProps::Ptr DemRuntimeContext::GetCommonProps() const
{
    return commonProps_;
}

void DemRuntimeContext::InitProxies()
{
    monitorManager_.StartFindProxies();
}

void DemRuntimeContext::OfferServices()
{
    // DemEvents
    for (const auto& entry : events_) {
        const auto& dem_event = entry.second;
        dem_event->GetDiagnosticEventInterface().OfferService();
    }
    // OperationCycles
    for (const auto& entry : operation_cycles_) {
        const auto& operation_cycle = entry.second;
        operation_cycle->GetOperationCycleInterface().OfferService();
    }
    // DTCs
    for (const auto& entry : dtcs_) {
        const auto& dtc = entry.second;
        dtc->GetDtcInformationInterface().OfferService();
    }

    // ClearDTC
    clearDtc_->OfferService();
}

void DemRuntimeContext::StopOfferServices()
{
    // DemEvents
    for (const auto& entry : events_) {
        event::DemEvent::Ptr const dem_event = entry.second;
        dem_event->GetDiagnosticEventInterface().StopOfferService();
    }
    // OperationCycles
    for (const auto& entry : operation_cycles_) {
        opcycle::OperationCycle::Ptr const operation_cycle = entry.second;
        operation_cycle->GetOperationCycleInterface().StopOfferService();
    }
    // DTCs
    for (const auto& entry : dtcs_) {
        const auto& dtc = entry.second;
        dtc->GetDtcInformationInterface().StopOfferService();
    }
    // ClearDTC
    clearDtc_->StopOfferService();
}

void DemRuntimeContext::UpdateConfiguration()
{
    ReadDTCProperties();

    CreateConfiguredDids();
    CreateDTCGroups();
    CreateEnableConditionGroups();
    CreateOperationCycles();

    CreateAndMapEvents();
}

void DemRuntimeContext::ReadDTCProperties()
{
    const auto& props = dmConfig_.get_child_optional("DiagnosticCommonProps");
    if (props) {
        commonProps_ = std::make_shared<event::DemDiagnosticCommonProps>(props.get());
    }
}

void DemRuntimeContext::CreateConfiguredDids()
{
    for (auto& cfg_item : dmConfig_.get_child("DIDs")) {
        const auto did_item = cfg_item.second.get<int32_t>("didId");
        dids_.insert(std::pair<int32_t, eventdata::DidConfiguration::Ptr>(
            did_item, std::make_shared<eventdata::DidConfiguration>(cfg_item.second)));
    }

    MapDIDsToFFs();
}

void DemRuntimeContext::MapDIDsToFFs()
{
    for (auto& cfg_item : dmConfig_.get_child("freezeFrames")) {
        const auto ff_recNo = cfg_item.second.get<unsigned>("recordNo");
        const auto ff_trigger = static_cast<eventdata::RecordTriggerEnum>(cfg_item.second.get<int>("trigger"));
        const auto ff_update = cfg_item.second.get<bool>("update");
        ff_map_.insert(std::pair<uint32_t, eventdata::DiagnosticFreezeFrame::Ptr>(
            ff_recNo, std::make_shared<eventdata::DiagnosticFreezeFrame>(ff_recNo, ff_trigger, ff_update)));
        /* populate freezeFrameContent */
        auto ff_it = ff_map_.find(ff_recNo);
        if (ff_it != ff_map_.end()) {
            /* get did out of freezeFrameContent*/
            for (auto& did_ref : cfg_item.second.get_child("dids")) {
                const auto did_item = did_ref.second.get<uint32_t>("");
                /* find DID reference for freezeFrameContent */
                auto did_it = dids_.find(did_item);
                if (did_it != dids_.end()) {
                    (ff_it->second)->addDidRef(did_it->second);
                }
            }
        }
    }
}

void DemRuntimeContext::CreateDTCGroups()
{
    CreateInitialDTCFiles();

    for (auto& dtc_group : dmConfig_.get_child("DTC")) {
        const auto groupId = dtc_group.second.get<uint32_t>("groupNumber");
        if (groupId == ara::diag::dem::event::kGroupOfAllDTCs) {
            // a group with this id should be ignored
            continue;
        }

        event::DemDtcGroup::Ptr demDtcGroup = std::make_shared<event::DemDtcGroup>(dtc_group.second);
        dtcGroups_.insert(std::pair<uint32_t, event::DemDtcGroup::Ptr>(groupId, demDtcGroup));

        for (auto& dtc : dtc_group.second.get_child("dtc")) {
            const auto dtcId = dtc.second.get<int32_t>("id");
            const auto dtcUdsId = dtc.second.get<int32_t>("udsDtcValue");
            dtcs_.insert(std::make_pair(dtcId, demDtcGroup->GetDtc(dtcId)));
            dtcIdMapping_.insert(std::make_pair(dtcUdsId, dtcId));
            /* map configured freezeFrameContent to DTC */
            const auto dtcFFRef = dtc.second.get<uint32_t>("diagnosticTroubleCodeProps.freezeFrameRef");
            MapFFtoDTC(dtcId, dtcFFRef);
        }
    }

    DefineDefaultGroups();
}

void DemRuntimeContext::CreateInitialDTCFiles()
{
    for (auto& dtc_group : dmConfig_.get_child("DTC")) {
        for (auto& dtc : dtc_group.second.get_child("dtc")) {
            const auto& availableDtcProps = dtc.second.get_child_optional("diagnosticTroubleCodeProps");
            if (availableDtcProps) {
                std::fstream dtcFile;
                const auto filePath = dtc.second.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath");
                dtcFile.open(filePath, std::fstream::out);
                if (dtcFile.is_open()) {
                    dtcFile.write("0", 1);  // MemoryMappingHandler needs file size >= 1
                } else {
                    logger().LogError() << "DTC file could not be created at path " << filePath;
                }
            }
        }
    }
}

void DemRuntimeContext::MapFFtoDTC(uint32_t dtcId, uint32_t ffRefId)
{
    auto dtc_it = dtcs_.find(dtcId);
    if (dtc_it != dtcs_.end()) {
        auto ff_it = ff_map_.find(ffRefId);
        if (ff_it != ff_map_.end()) {
            (dtc_it->second)->SetFFRef(ff_it->second);
        }
    }
}

void DemRuntimeContext::DefineDefaultGroups()
{
    event::DemDtcGroup::Ptr allDtcs
        = std::make_shared<event::DemDtcGroup>(ara::diag::dem::event::kGroupOfAllDTCs, dtcs_);
    dtcGroups_.insert(std::pair<uint32_t, event::DemDtcGroup::Ptr>(ara::diag::dem::event::kGroupOfAllDTCs, allDtcs));
}

void DemRuntimeContext::CreateEnableConditionGroups()
{
    for (auto& cfg_item : dmConfig_.get_child("enableConditionGroups")) {
        enable_condition_groups_.insert(std::make_pair(
            cfg_item.second.get<uint32_t>("id"), std::make_shared<EnableConditionGroup>(cfg_item.second)));
    }
}

void DemRuntimeContext::CreateOperationCycles()
{
    for (auto& cfg_item : dmConfig_.get_child("OperationCycles")) {
        operation_cycles_.insert(std::pair<uint32_t, opcycle::OperationCycle::Ptr>(
            cfg_item.second.get<uint32_t>("id"), std::make_shared<opcycle::OperationCycle>(cfg_item.second)));
    }
}

void DemRuntimeContext::CreateAndMapEvents()
{
    ara::core::Map<uint32_t, uint32_t> eventToDtcMappings;
    for (const auto& each : dmConfig_.get_child("eventToDtcMappings")) {
        eventToDtcMappings.insert(
            std::make_pair(each.second.get<uint32_t>("event"), each.second.get<uint32_t>("dtcId")));
    }

    ara::core::Map<uint32_t, boost::property_tree::ptree> debounceAlgorithms;
    for (auto& each : dmConfig_.get_child("DebounceAlgorithms")) {
        debounceAlgorithms.insert(std::make_pair(each.second.get<uint32_t>("id"), each.second));
    }

    ara::core::Map<uint32_t, uint32_t> eventToDebounceAlgorithmMappings;
    for (const auto& each : dmConfig_.get_child("eventToDebounceAlgorithmMappings")) {
        eventToDebounceAlgorithmMappings.insert(
            std::make_pair(each.second.get<uint32_t>("event"), each.second.get<uint32_t>("debounceAlgorithm")));
    }

    for (auto& cfg_item : dmConfig_.get_child("Events")) {
        const auto event_id = cfg_item.second.get<uint32_t>("id");

        auto eventToDtcMappingsIterator(eventToDtcMappings.find(event_id));
        if (eventToDtcMappingsIterator == eventToDtcMappings.end()) {
            // SWS_DM_00165: Only consider events for which a mapping to a DTC exists
            logger().LogWarn() << "Skipping event with id =" << event_id << ": No mapping to DTC configured in DEXT!";
            continue;
        }

        boost::property_tree::ptree debounce_cfg = boost::property_tree::ptree();
        auto eventToDebounceAlgorithmIterator(eventToDebounceAlgorithmMappings.find(event_id));

        if (eventToDebounceAlgorithmIterator != eventToDebounceAlgorithmMappings.end()) {
            auto it(debounceAlgorithms.find(eventToDebounceAlgorithmIterator->second));

            if (it != debounceAlgorithms.end()) {
                debounce_cfg = it->second;
            }
        }

        event::DemEvent::Ptr dem_event = std::make_shared<event::DemEvent>(cfg_item.second, debounce_cfg);

        uint32_t dtcId = eventToDtcMappingsIterator->second;
        auto dtc = GetDtc(dtcId);
        if (dtc) {
            dem_event->RegisterDtc(dtc);
            dtc->SetEvent(dem_event);
        }

        events_.insert(std::make_pair(event_id, dem_event));
    }

    for (auto& cfg_item : dmConfig_.get_child("eventToOpcycleMappings")) {
        GetOperationCycle(cfg_item.second.get<uint8_t>("opcycle"))
            ->RegisterEvent(GetEvent(cfg_item.second.get<uint8_t>("event")));
    }

    for (auto& cfg_item : dmConfig_.get_child("eventToEnableConditionGroupMapping")) {
        event::DemEvent::Ptr tmp_event = GetEvent(cfg_item.second.get<uint8_t>("event"));
        if (tmp_event != nullptr) {
            auto ec_it(enable_condition_groups_.find(cfg_item.second.get<uint8_t>("enableConditionGroup")));

            if (ec_it != enable_condition_groups_.end()) {
                tmp_event->RegisterEnableConditionGroup(ec_it->second);
            }
        }
    }

    for (auto& cfg_item : dmConfig_.get_child("eventToEnableConditionGroupMapping")) {
        event::DemEvent::Ptr tmp_event = GetEvent(cfg_item.second.get<uint8_t>("event"));
        if (tmp_event != nullptr) {
            auto ec_it(enable_condition_groups_.find(cfg_item.second.get<uint8_t>("enableConditionGroup")));

            if (ec_it != enable_condition_groups_.end()) {
                tmp_event->RegisterEnableConditionGroup(ec_it->second);
            }
        }
    }

    monitorManager_.Init(dmConfig_.get_child("DiagnosticMonitors"));
    for (const auto& cfg_item : dmConfig_.get_child("eventToDiagnosticMonitorMappings")) {
        const auto eventId = cfg_item.second.get<uint32_t>("event");
        const auto monitorId = cfg_item.second.get<uint32_t>("diagnosticMonitor");

        auto monitorProxy = monitorManager_.GetDiagnosticMonitor(monitorId);
        auto event = GetEvent(eventId);
        event->RegisterDiagnosticMonitor(monitorProxy);
    }
}

}  // namespace runtime
}  // namespace dem
}  // namespace diag
}  // namespace ara
