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

#ifndef SOURCE_DEM_EVENTS_DIAGNOSTIC_MONITOR_MANAGER_H_
#define SOURCE_DEM_EVENTS_DIAGNOSTIC_MONITOR_MANAGER_H_

#include <memory>

#include "boost/property_tree/ptree.hpp"

#include "ara/core/map.h"

#include "dem/events/diagnostic_monitor.h"
#include "ara/diag/impl_type_initmonitorreasontype.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief This class manages the inizialization of all diagnostic monitors that are
/// configured in the diagnostic extract
///
/// @uptrace{SWS_DM_00168}
template <class T>
class DiagnosticMonitorManager
{
public:
    using Ptr = std::shared_ptr<DiagnosticMonitorManager>;

    /// @brief Initializes all configured DiagnosticMonitors
    ///
    /// @param diagnosticMonitorConfig The DiagnosticMonitor definition from the diagnositc extract
    void Init(const boost::property_tree::ptree& diagnosticMonitorConfig)
    {
        for (const auto& cfgItem : diagnosticMonitorConfig) {
            const auto monitorId = cfgItem.second.get<uint32_t>("id");
            const auto svcInstId = cfgItem.second.get<uint16_t>("cmwDiagnosticMonitorSvcInstId");
            DiagnosticMonitor::Ptr monitor = std::make_shared<T>(svcInstId);
            monitorMap_[monitorId] = monitor;
        }
    }

    /// @brief Starts finding the proxy for all configured monitors
    void StartFindProxies()
    {
        for (const auto& entry : monitorMap_) {
            entry.second->StartFindProxy();
        }
    }

    /// @brief Calls InitMonitor for all configured DiagnosticMonitors
    ///
    /// @param reasonType The argument passed when calling InitMonitor
    ///
    /// @uptrace{SWS_DM_00070}
    void CallInitMonitors(ara::diag::InitMonitorReasonType reasonType)
    {
        for (const auto& entry : monitorMap_) {
            DiagnosticMonitor::Ptr proxyWrapper = entry.second;
            proxyWrapper->InitMonitor(reasonType);
        }
    }

    /// @brief Returns the diagnostic monitor with the given id
    ///
    /// @param id The id of the diagnostic monitor
    ///
    /// @return Nullptr if diagnostic monitor is not found, else DiagnosticMonitor
    DiagnosticMonitor::Ptr GetDiagnosticMonitor(uint32_t id)
    {
        auto monitorIterator(monitorMap_.find(id));

        if (monitorIterator != monitorMap_.end()) {
            return monitorIterator->second;
        }

        return nullptr;
    }

private:
    /// @brief Holds mapping betweeen configured id and the DiagnosticMonitor object
    ara::core::Map<uint32_t, DiagnosticMonitor::Ptr> monitorMap_;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // SOURCE_DEM_EVENTS_DIAGNOSTIC_MONITOR_MANAGER_H_
