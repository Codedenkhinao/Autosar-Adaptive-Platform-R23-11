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

#include <cstdint>

#include "boost/property_tree/ptree.hpp"
#include "boost/property_tree/json_parser.hpp"

#include "dem/events/dem_dtc.h"
#include "dem/events/event_related_data/memory_mapping_handler.h"
#include "common/dtc_error_code.h"
#include "dem/events/dem_event.h"
#include "dem_dtc_group.h"
#include "dtc_status_handler.h"
#include "dem/service_skeleton/dtc_information_impl.h"
using ara::diag::dem::service::DtcInformationImpl;
#include "dem/events/event_related_data/diagnostic_freeze_frame.h"

using ara::diag::MonitorActionType;

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief Default value for a dtc file
static const char EMPTY = '0';

DemDtc::DemDtc(const boost::property_tree::ptree& config)
    : dtcValue_(config.get<uint32_t>("udsDtcValue"))
    , dtcInformation_(std::make_unique<DtcInformationImpl>((ara::com::InstanceIdentifier(
          ("SOME/IP:" + std::to_string(config.get<uint32_t>("cmwDtcInfoSvcInstId"))).c_str()))))
    , dtcMaxNoFFR_(config.get<uint8_t>("diagnosticTroubleCodeProps.maxNumberFreezeFrameRecords", 0))
    , dtcMemPath_(config.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath").c_str())
    , memMapHandler_(dtcMemPath_.c_str())
    , dtcStatusHandler_(std::make_unique<DTCStatusHandler>(
          [this](const types::DTCStatus dtcStatus) { dtcInformation_->Notify(dtcStatus); }))
    , logger_(log::CreateLogger("DTCL", "DTC logger instance"))
{
    logger_.LogInfo() << config.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath", "");
    /* DTC-file opened on DTC instantiation */
    dtcFile_.open(dtcMemPath_.c_str(), std::ios::out);
}

const types::DTCStatus& DemDtc::GetStatus() const noexcept
{
    return dtcStatusHandler_->GetStatus();
}

void DemDtc::SetStatus(const MonitorActionType actionType, const bool failureCycleCountReached) noexcept
{
    dtcStatusHandler_->SetStatus(actionType, failureCycleCountReached);
}

uint32_t DemDtc::GetValue() const noexcept
{
    return dtcValue_;
}

void DemDtc::SetEvent(std::weak_ptr<DemEvent> event)
{
    event_ = event;
}

bool DemDtc::IsClearAllowed() const
{
    bool isAllowed = true;
    if (auto sharedEventPtr = event_.lock()) {
        isAllowed = sharedEventPtr->IsClearAllowed();
    } else {
        isAllowed = true;  // no event configured for this dtc
    }
    return isAllowed;
}

ClearDtcErrorCode DemDtc::Clear()
{
    ClearDtcErrorCode code;
    if (IsClearAllowed()) {
        // TODO(AP-4308): reset event and dtc status bytes
        if (ClearDtcFile()) {
            NotifyEvent();
            code = ClearDtcErrorCode::kSuccessful;
        } else {
            code = ClearDtcErrorCode::kMemoryError;
            logger_.LogError() << "Clearing a DTC failed with error code " << static_cast<uint8_t>(code);
        }
    } else {
        if (auto sharedEventPtr = event_.lock()) {
            ClearEventBehavior behavior = sharedEventPtr->GetClearEventBehavior();
            if (behavior == ClearEventBehavior::onlyThisCycleAndReadines) {
                // TODO(AP-4308):  Set Event and dtc status bytes
            }
        }
        // leave snapshot records, extended data records etc. unchanged
        code = ClearDtcErrorCode::kClearNotAllowed;
        logger_.LogError() << "Clearing a DTC failed with error code " << static_cast<uint8_t>(code);
    }

    return code;
}

void DemDtc::NotifyEvent()
{
    if (auto sharedEventPtr = event_.lock()) {
        sharedEventPtr->DtcClearedCallback();
    }
}

bool DemDtc::ClearDtcFile()
{
    // TODO(AP-4308): Discuss intended behavior if dtcMemPath is not set
    if (dtcMemPath_.empty()) {
        return true;
    }

    bool successful = false;

    if (memMapHandler_.mmap_enabled_) {
        // overwriting file content
        if (!dtcFile_.is_open()) {
            dtcFile_.open(dtcMemPath_.c_str(), std::ios::out);
        }
        dtcFile_.write(&EMPTY, sizeof EMPTY);
        if (dtcFile_.good()) {
            successful = true;
            dtcFile_.close();
        }
    }

    return successful;
}

void DemDtc::InitDiagnosticTroubleCodeProps(const boost::property_tree::ptree& config)
{
    const auto& availableDtcProps = config.get_child_optional("diagnosticTroubleCodeProps");
    if (availableDtcProps) {  // if optional diagnosticTroubleCodeProps node is set
        //    dtcMaxNoFFR_ = config.get<uint8_t>("diagnosticTroubleCodeProps.maxNumberFreezeFrameRecords", 0);
        //    dtcMemPath_ = config.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath", "");

        //    if (config.get_child_optional("diagnosticTroubleCodeProps.freezeFrames")) {
        //      unsigned ffItIdx = 0;
        //      const auto ff_trigger = static_cast<eventdata::RecordTriggerEnum>(cfg_item.second.get<int>("trigger"));
        //      const auto ff_update = cfg_item.second.get<bool>("update");
        //      for (auto& cfg_item : config.get_child("diagnosticTroubleCodeProps.freezeFrames")) {
        //        dtcDFFs_.insert(std::pair<int32_t, eventdata::DiagnosticFreezeFrame::Ptr>(
        //            ffItIdx, std::make_shared<eventdata::DiagnosticFreezeFrame>(ffItIdx, ff_trigger, ff_update)));
        //        ffItIdx++;
        //      }
        //    }
    }
}

service::DtcInformationImpl& DemDtc::GetDtcInformationInterface()
{
    return *dtcInformation_;
}

bool DemDtc::SetFFRef(eventdata::DiagnosticFreezeFrame::Ptr ff_ref)
{
    return dtcDFFs_
        .insert(std::pair<unsigned, eventdata::DiagnosticFreezeFrame::Ptr>(ff_ref->getRecordNumber(), ff_ref))
        .second;
}

bool DemDtc::storeSnapshot()
{
    if (!dtcFile_.is_open()) {
        dtcFile_.open(dtcMemPath_.c_str(), std::ios::out);
    }

    for (auto& ff_it : dtcDFFs_) {
        /* check if memory entry trigger matches with freeze frame specific trigger configuration */
        if (static_cast<int>(event_.lock()->GetMemEntryStorageTrig())
            == static_cast<int>(ff_it.second->getTriggerConfig())) {
            if (ff_it.second->storeFF(dtcFile_ /*memMapHandler_*/)) {
                dtcFile_.close();
            } else
                return false;
        }
    }
    return true;
}

void DemDtc::CheckAndHandleStorage(const MonitorActionType actionType)
{
    if (auto sharedEventPtr = event_.lock()) {
        auto memoryEntryStorageTrigger = sharedEventPtr->GetMemEntryStorageTrig();

        switch (memoryEntryStorageTrigger) {
        // if the DTC was not already stored once &&
        // the DiagnosticCommonProps::memoryEntryStorageTrigger is set to CONFIRMED,
        // create a new DTC entry
        // else if it was already stored update the DTC if it has set its internal FF trigger to CONFIRMED
        case DiagnosticMemoryEntryStorageTriggerEnum::CONFIRMED: {
            // AFTER status has been set and the DTC was maybe set to confirmed, check it
            //   ~ qualified FAILED DTC --> see EventStatusHandler
            if ((actionType == MonitorActionType::kFailed)
                && (dtcStatusHandler_->GetStatus().Get(types::DTCStatusBit::kConfirmedDTC))) {
                // create initial MemMaphandler to this DTC
                storeSnapshot();
            }
            break;
        }
        case DiagnosticMemoryEntryStorageTriggerEnum::FDC_THRESHOLD: {
            if (actionType == MonitorActionType::kFdcThresholdReached) {
                // create initial MemMaphandler to this DTC
                storeSnapshot();
            }
            break;
        }
        case DiagnosticMemoryEntryStorageTriggerEnum::PENDING: {
            if ((actionType == MonitorActionType::kPrefailed)
                && (dtcStatusHandler_->GetStatus().Get(types::DTCStatusBit::kPendingDTC))) {
                // create initial MemMaphandler to this DTC
                storeSnapshot();
            }
            break;
        }
        case DiagnosticMemoryEntryStorageTriggerEnum::TEST_FAILED: {
            if ((actionType == MonitorActionType::kFailed)
                && (dtcStatusHandler_->GetStatus().Get(types::DTCStatusBit::kTestFailed))) {
                // create initial MemMaphandler to this DTC
                storeSnapshot();
            }
            break;
        }
        default:
            break;
        }
    }
}

void DemDtc::ClearStatus() noexcept
{
    dtcStatusHandler_->Clear();
}

const DemDtc::DiagnosticFreezeFramesMap DemDtc::GetDiagnosticFreezeFrames() const noexcept
{
    return dtcDFFs_;
}

void DemDtc::ResetStatus() noexcept
{
    dtcStatusHandler_->Reset();
}

void DemDtc::OpCycleStartedStatusChange() noexcept
{
    dtcStatusHandler_->OpCycleStartedStatusChange();
}

void DemDtc::OpCycleStoppedStatusChange() noexcept
{
    dtcStatusHandler_->OpCycleStoppedStatusChange();
}

void DemDtc::ProcessEndOfOperationCycle(bool thresholdReached) noexcept
{
    dtcStatusHandler_->ProcessEndOfOperationCycle(thresholdReached);
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
