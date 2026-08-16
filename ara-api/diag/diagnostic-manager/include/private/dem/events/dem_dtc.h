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

#ifndef ARA_DIAG_DEM_EVENTS_DEM_DTC_H_
#define ARA_DIAG_DEM_EVENTS_DEM_DTC_H_

#include <cstdint>
#include <memory>
#include "ara/core/string.h"
#include <fstream>

#include "boost/property_tree/ptree_fwd.hpp"

#include "ara/core/map.h"

#include "ara/diag/impl_type_monitoractiontype.h"

#include "common/dtc_error_code.h"
#include "dem/types/dtc_status.h"
#include "dem/events/event_related_data/diagnostic_freeze_frame.h"
#include "dem/events/event_related_data/memory_mapping_handler.h"

namespace ara
{
namespace diag
{
namespace dem
{

namespace service
{
class DtcInformationImpl;
}

namespace event
{

class DemEvent;
class DTCStatusHandler;

/// @brief DemDtc class implements a diagnostic trouble code
///
/// @uptrace{SWS_DM_00060}
/// @uptrace{SWS_DM_00151}
/// @uptrace{SWS_DM_00152}
class DemDtc
{
public:
    /// @brief alias definition for shared pointer
    using Ptr = std::shared_ptr<DemDtc>;

    /// @brief Initializes a Dtc with the provided config extract
    ///
    /// @param config Extract of configuration for configuring this dtc
    explicit DemDtc(const boost::property_tree::ptree& config);
    virtual ~DemDtc() = default;

    /// @brief Returns the UDS id for this dtc that has been configured using the "udsDtcValue" attribute
    ///
    /// @return The identifier for this dtc
    uint32_t GetValue() const noexcept;

    /// @brief Sets a reference to the event that is mapped to this dtc
    ///
    /// @param event The event that is mapped to this dtc. This mapping has been configured in the config
    /// @note A weak_ptr is used to avoid cyclic dependencies, as the event has a shared_ptr to this dtc
    void SetEvent(std::weak_ptr<DemEvent> event);

    /// @brief Clears the persisted information for this DTC.
    ///
    /// @return The resulting error code indicating the success/failure of this clear operation
    /// @note Currently, the Clear operation only clears the file in the filesystem that is
    /// mapped to this dtc.
    ///
    /// @uptrace{SWS_DM_00125}
    /// @uptrace{SWS_DM_00121}
    /// @uptrace{SWS_DM_00086}
    virtual ClearDtcErrorCode Clear();

    /// @brief Notifies event that dtc has been cleared
    void NotifyEvent();

    /// @brief Returns the implementation of the DTCInformation interface for this dtc
    ///
    /// @return DTCInformation interface for this dtc
    service::DtcInformationImpl& GetDtcInformationInterface();

    bool SetFFRef(std::shared_ptr<eventdata::DiagnosticFreezeFrame> ff_ref);

    bool storeSnapshot();

    /// @brief Check whether the DTC needs to be stored depending on the passed Monitor action and current status
    ///
    /// @param actionType the action that was reported by a DiagnosticMonitor
    void CheckAndHandleStorage(const ara::diag::MonitorActionType actionType);

    /// @brief Delegate method for clearing the internally handled DTCStatus.
    void ClearStatus() noexcept;

    using DiagnosticFreezeFramesMap = ara::core::Map<unsigned, std::shared_ptr<eventdata::DiagnosticFreezeFrame>>;
    /// @brief Access the freeze frame records that are associated with this DTC.
    ///
    /// @returns a map of record numbers to DiagnosticFreezeFrame pointers
    ///
    /// @uptrace{SWS_DM_00246}
    const DiagnosticFreezeFramesMap GetDiagnosticFreezeFrames() const noexcept;

    /// @brief Access the current status of the DTC object.
    ///
    /// @returns the current DTC status
    const types::DTCStatus& GetStatus() const noexcept;

    /// @brief Reset the dtc status.
    ///
    /// @uptrace{SWS_DM_00215}
    void ResetStatus() noexcept;

    /// @brief Delegate method for setting the internally handled DTCStatus.
    ///
    /// @param actionType the action that was reported by a DiagnosticMonitor
    /// @param failureCycleCountReached whether the event has reached its failure cycle count threshold
    void SetStatus(const ara::diag::MonitorActionType actionType, const bool failureCycleCountReached) noexcept;

    /// @brief Delegate method for updating the internally handled DTCStatus on OpCycle start.
    void OpCycleStartedStatusChange() noexcept;

    /// @brief Delegate method for updating the internally handled DTCStatus on OpCycle stop.
    void OpCycleStoppedStatusChange() noexcept;

    /// @brief Delegate method for processing the internally handled DTCStatus on OpCycle end.
    ///
    /// @param thresholdReached whether the event has reached its failure cycle count threshold
    void ProcessEndOfOperationCycle(bool thresholdReached) noexcept;

protected:
    /// @brief Parses the DiagnosticTroubleCodeProps element of the provided config and uses
    /// its information for initially creating a dtc file and initializing the map of freezeFrames.
    /// This method does nothing if the config is empty.
    ///
    /// @param config The diagnostic extract holding the content of the DiagnosticTroubleCodeProps element
    void InitDiagnosticTroubleCodeProps(const boost::property_tree::ptree& config);

    /// @brief Clears the file that is associated to this dtc via the "dtcMemPath" attribute in the config
    /// @note "Clear" means overwriting the content of this file with a special character (e.g. "0") because
    /// the memory mapping handler needs a file size > 0
    ///
    /// @return true if the file has been successfully cleared or if no "dtcMemPath" has been defined,
    /// for this dtc, else false
    bool ClearDtcFile();

    /// @brief Checks if this dtc can be cleared according to the settings of the event that is mapped to this dtc
    /// If no event is configured for this dtc, clearing is allowed
    ///
    /// @return true If this dtc is allowed to be cleared, else false
    bool IsClearAllowed() const;

    void mapFFtoDTC(uint32_t dtcId, uint32_t ffRefId);

    // TODO(AP-7859): Introduce three-byte value here!
    /// @brief The value of the "udsDtcValue" attribute for this dtc
    uint32_t dtcValue_;

    /// @brief The event which is mapped to this dtc
    std::weak_ptr<DemEvent> event_;

    /// DTCInformation interface for updating the dtc status
    std::unique_ptr<service::DtcInformationImpl> dtcInformation_;

    /// @brief holds all configured Freeze Frames
    DiagnosticFreezeFramesMap dtcDFFs_;

    /// @brief max number of Freeze Frames for this dtc
    uint8_t dtcMaxNoFFR_;

    /// @brief Holds to path the file used for storing this DTC
    ara::core::String dtcMemPath_;

    /// @brief mem_map_handler is used for accessing the DTC file
    dem::eventdata::MemoryMappingHandler memMapHandler_;
    std::fstream dtcFile_;

    /// @brief The DTC Status handler instance for this DTC
    std::unique_ptr<DTCStatusHandler> dtcStatusHandler_;

    /// @brief For logging errors during file handling
    log::Logger& logger_;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIAG_DEM_EVENTS_DEM_DTC_H_
