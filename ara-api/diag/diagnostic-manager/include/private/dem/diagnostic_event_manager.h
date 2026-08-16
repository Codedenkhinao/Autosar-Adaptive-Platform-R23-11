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

#ifndef SOURCE_DEM_DIAGNOSTIC_EVENT_MANAGER_H_
#define SOURCE_DEM_DIAGNOSTIC_EVENT_MANAGER_H_

#include "ara/core/vector.h"
#include "ara/log/logger.h"
#include "common/diagnostic_manager.h"
#include "common/i_diagnostic_manager_plugin_factory.h"
#include "common/dtc_error_code.h"
#include "dem/dem_runtime_context.h"
#include "dem/diagnostic_event_manager_interface.h"
#include "dem/events/dem_dtc_filter.h"
#include "dem/events/dem_dtc_manager.h"

namespace ara
{
namespace diag
{
namespace dem
{

/**
 * \brief The Diagnostic Event Manager.
 *
 * This class contains handling of diagnostic events
 */
class DEM
    : public common::DiagnosticManager
    , public DEMInterface
{
public:
    /**
     * \brief Constructor of DEM.
     *
     * \param plugin_factory The IDiagnosticManagerPluginFactory
     * \param config The config object.
     */
    DEM(common::IDiagnosticManagerPluginFactory& plugin_factory, const boost::property_tree::ptree& config);
    virtual ~DEM() = default;

    /**
     * \brief Initialization to start the UdsTransportProtocolHandlers.
     */
    void Initialize() override;

    /**
     * \brief Runtime work of the DEM.
     *
     * This method is currently empty.
     */
    void Run() override;

    /**
     * \brief Terminates execution and performs cleanup.
     *
     * This method is currently empty.
     */
    void Shutdown() override;

    /**
     * \brief Interface method to enable DTC Setting.
     * \TODO(AP-525): Implement this method properly.
     */
    void EnableDTCSetting() override{};

    /**
     * \brief Interface method to disable DTC Setting.
     * \TODO(AP-525): Implement this method properly.
     */
    void DisableDTCSetting() override{};

    /// @brief Interface method to clear a dtc/dtcGroup
    ///
    /// @param groupOfDtc The id which identified either a single dtc or a dtcGroup
    /// This id is obtained from a UDS 0x14 request
    ///
    /// @return The resulting error code for processing this request
    ClearDtcErrorCode ClearDTC(uint32_t groupOfDtc) override;

    /// @copydoc DEMInterface::GetDTCsFilteredBy(uint8_t, uint8_t)
    ara::core::Vector<std::shared_ptr<event::DemDtc>> GetDTCsFilteredBy(uint8_t dtcStatusMask,
        uint8_t dtcStatusAvailabilityMask) override;

    /// @copydoc DEMInterface::GetDTCBy(uint32_t)
    ///
    /// @uptrace{SWS_DM_00246}
    const ara::core::Optional<std::shared_ptr<event::DemDtc>> GetDTCBy(uint32_t dtcValue) override;

private:
    /**
     * \brief Runtime Context object. Holds DEM configuration.
     */
    runtime::DemRuntimeContext dem_runtime_context_;

    /// @brief The DTC Filter object that is responsible for processing ReadDTC requests for sub function 0x02
    event::DemDtcFilter demDtcFilter_;

    /// @brief The dtc manager is responsible for processing a clearDtc request
    event::DemDtcManager dem_dtc_manager_;

    /*
     * \brief logging context instance
     */
    ara::log::Logger& log_;
};

} /* namespace dem */
} /* namespace diag */
} /* namespace ara */
#endif  // SOURCE_DEM_DIAGNOSTIC_EVENT_MANAGER_H_
