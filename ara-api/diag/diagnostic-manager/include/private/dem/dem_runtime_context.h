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

#ifndef SOURCE_DEM_DEM_RUNTIME_CONTEXT_H_
#define SOURCE_DEM_DEM_RUNTIME_CONTEXT_H_

#include <memory>

#include "ara/core/map.h"
#include "ara/core/vector.h"

#include "dem/config/did_configuration.h"
#include "dem/events/dem_dtc_fwd.h"
#include "dem/events/dem_event_fwd.h"
#include "dem/events/dem_dtc_group_fwd.h"
#include "dem/events/dem_diagnostic_common_props.h"
#include "dem/events/event_related_data/diagnostic_freeze_frame_fwd.h"
#include "dem/opcycle/operation_cycle_fwd.h"
#include "dem/condition/enable_condition_group_fwd.h"
#include "dem/service_skeleton/clear_dtc_impl_fwd.h"
#include "dem/events/diagnostic_monitor_manager.h"
#include "dem/events/diagnostic_monitor_proxy.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace runtime
{

/// @brief DemRuntimeContext class stores current configuration context objects
class DemRuntimeContext
{
public:
    /// @brief Constructor of DemRuntimeContext.
    ///
    /// @param config The config object.
    /// @uptrace{SWS_DM_00008}
    /// @uptrace{SWS_DM_00165}
    explicit DemRuntimeContext(const boost::property_tree::ptree& config);
    virtual ~DemRuntimeContext() = default;

    /// @brief GetEvent returns Event based on provided id
    ///
    /// @param id The event id as defined in the config
    ///
    /// @return The DemEvent associated to this id or nullptr if no event exists with this id.
    virtual std::shared_ptr<event::DemEvent> GetEvent(uint32_t id) const;

    /// @brief Get an operation cycle based on provided id.
    ///
    /// @param id the operation cycle id
    ///
    /// @returns an OperationCycle pointer, or null if there is no such Operation Cycle with given id
    std::shared_ptr<opcycle::OperationCycle> GetOperationCycle(uint32_t id) const;

    /// @brief GetDtc returns the single DTC that matches the provided id
    /// which has been configured in the config using the "id" attribute
    ///
    /// @param id that has been configured in the config
    ///
    /// @return If a DTC has been configured for the provided id, the pointer to the DTC that
    /// matches the provided id is returned
    /// If no DTC is configured for this id, nullptr is returned
    virtual std::shared_ptr<event::DemDtc> GetDtc(uint32_t id) const;

    /// @brief Get a list of all saved Dtc pointers.
    ///
    /// @returns the DemDtc values of the internally kept @a dtcs_ map
    virtual ara::core::Vector<std::shared_ptr<event::DemDtc>> GetDtcs() const;

    /// @brief GetDidById returns pointer to a DID referenced by its ID
    ///
    /// @param didId that has been configured in the config
    ///
    /// @return If a DID has been configured for the provided didId, the pointer to the DID that
    /// matches the provided didId is returned
    /// If no DID is configured for this didId, nullptr is returned
    virtual eventdata::DidConfiguration::Ptr GetDidById(uint32_t didId);

    /// @brief Returns a DTC based on the provided "udsDtcValue"
    ///
    /// @param udsDtcValue The id which identifies a dtc that has been
    /// configured in the config using the "udsDtcValue" attribute
    ///
    /// @return If a DTC has been configured for the provided id,
    /// the pointer to the DTC that matches the provided id is returned
    /// If no DTC is configured for this id, nullptr is returned
    virtual std::shared_ptr<event::DemDtc> GetDtcForUdsId(uint32_t udsDtcValue) const;

    /// @brief Returns the DTC Group that is identified by the provided groupNumber
    ///
    /// @param groupNumber A DTC group number that identifies a DTC group which has been configured in the config
    ///
    /// @return If a DTCGroup has been configured for the provided id, the pointer to a DTCGroup that
    /// matches the provided id is returned
    /// If no DTGroupC is configured for this id, nullptr is returned
    virtual std::shared_ptr<event::DemDtcGroup> GetDtcGroup(uint32_t groupNumber) const;

    /// @brief Returns the DiagnosticCommonProps object which contains common properties set in the diagnostic extract
    ///
    /// @return The DemDiagnosticCommonProps which have been parsed from the config
    virtual event::DemDiagnosticCommonProps::Ptr GetCommonProps() const;

    /// @brief Starts to find proxy objects for configured services
    void InitProxies();

    /// @brief Method that offers services to middleware based on current configuration.
    void OfferServices();

    /// @brief Method that offers services to middleware based on current configuration.
    void StopOfferServices();

protected:
    /// @brief Holds the complete dm_config.json as read when initializing the DM
    const boost::property_tree::ptree dmConfig_;

    /// @brief events_ holds all configured diagnostic events
    ara::core::Map<uint32_t, std::shared_ptr<event::DemEvent>> events_;

    /// @brief operation_cycles_ holds all configured Operation Cycles
    ara::core::Map<uint32_t, std::shared_ptr<opcycle::OperationCycle>> operation_cycles_;

    /// @brief Holds all configured DTCs, identified by the "id" attribute in the diagnostic extract
    ara::core::Map<int32_t, std::shared_ptr<event::DemDtc>> dtcs_;

    /// @brief Holds all configured DTC Groups, identified by the "groupNumber" attribute in the diagnostic extract
    ara::core::Map<int32_t, std::shared_ptr<event::DemDtcGroup>> dtcGroups_;

    /// @brief enable_condition_groups_ holds all configured Enable Condition Groups
    ara::core::Map<uint32_t, std::shared_ptr<condition::EnableConditionGroup>> enable_condition_groups_;

    /// @brief Holds common properties that are shared in the diagnostic extract
    event::DemDiagnosticCommonProps::Ptr commonProps_;

    /// @brief dtcIdMapping is used to map between "udsDtcId" and "id" attributes
    /// that are defined for each dtc in the diagnostic extract
    ara::core::Map<int32_t, int32_t> dtcIdMapping_;

    /// @brief holds all configured DIDs
    ara::core::Map<uint32_t, dem::eventdata::DidConfiguration::Ptr> dids_;

    /// @brief ff_map_ holds all configured FreezeFrames
    ara::core::Map<uint32_t, std::shared_ptr<dem::eventdata::DiagnosticFreezeFrame>> ff_map_;

    /// @brief clearDtc_ is the singleton interface for ClearDTC service interface
    ///
    /// @uptrace{SWS_DM_00260}
    std::unique_ptr<service::ClearDtcImpl> clearDtc_;

    /// @brief Manages the connection to configured diagnostic monitors
    event::DiagnosticMonitorManager<event::DiagnosticMonitorProxy> monitorManager_;

    /// @brief Method that handles parsing of config
    ///
    /// @uptrace{SWS_DM_CONSTR_00168}
    /// @uptrace{SWS_DM_CONSTR_00082}
    /// @uptrace{SWS_DM_00008}
    /// @uptrace{SWS_DM_00165}
    void UpdateConfiguration();

    /// @brief Helper for UpdateConfiguration() to read and store DTCs common properties from the configuration
    void ReadDTCProperties();

    /// @brief Helper for UpdateConfiguration() to create and store DIDs from the configuration
    void CreateConfiguredDids();

    /// @brief Method maps DIDs to freezeFrameContent
    void MapDIDsToFFs();

    /// @brief Helper for UpdateConfiguration() to create and store DTCs and DTCGroups from the configuration
    void CreateDTCGroups();

    /// @brief Creates initial files for each defined DTC
    /// A '0' is written in each file, beacuase the memory mapping handler requires fileSize > 0
    /// @note This method has to be called before dtcs are initialized
    void CreateInitialDTCFiles();

    /// @brief Method maps freezeFrameContent to a specific DTC
    ///
    /// @uptrace{SWS_DM_00148}
    /// @param dtcId The DTC ID to which a FreezeFrame shall be mapped
    /// @param ffRefId The FreezeFrameReference ID which will be associated to a DTC
    void MapFFtoDTC(uint32_t dtcId, uint32_t ffRefId);

    /// @brief Defines default groups, which do not need to be configured in the config
    /// and adds them to the dtcGroups_ data structure
    ///
    /// @uptrace{SWS_DM_00065}
    void DefineDefaultGroups();

    /// @brief Helper for UpdateConfiguration() to read and store EnableCondition groups from the configuration
    void CreateEnableConditionGroups();

    /// @brief Helper for UpdateConfiguration() to read and store Operation Cycles from the configuration
    void CreateOperationCycles();

    /// @brief Helper for UpdateConfiguration() to read and store Events from the configuration and map them
    /// @note this has to be the last method called by UpdateConfiguration() as
    /// it needs objects of OperationCycle, DTCs, EnableConditions and so on
    void CreateAndMapEvents();
};

} /* namespace runtime */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DEM_DEM_RUNTIME_CONTEXT_H_
