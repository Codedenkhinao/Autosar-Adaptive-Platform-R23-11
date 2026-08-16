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

#ifndef SOURCE_DEM_EVENTS_DIAGNOSTIC_MONITOR_PROXY_H_
#define SOURCE_DEM_EVENTS_DIAGNOSTIC_MONITOR_PROXY_H_

#include <memory>

#include "ara/core/optional.h"

#include "dem/events/diagnostic_monitor.h"
#include "common/proxy_owner.h"
#include "ara/diag/diagnostic_manager/diagnosticmonitor_proxy.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief This class implements the DiagnosticMonitor as ara::com proxy.
///
/// Any calls to this class are forwareded to a ara::com proxy of the DiagnosticMonitor
/// ara::com service.
///
/// @uptrace{SWS_DM_00168}
class DiagnosticMonitorProxy : public DiagnosticMonitor
{
public:
    /// @brief Creates a new proxy with the given instance id
    ///
    /// @param instanceId The instanceId that is passed to StartFindService
    explicit DiagnosticMonitorProxy(uint16_t instanceId);

    /// <inheritdoc>
    void StartFindProxy() override;

    /// <inheritdoc>
    void InitMonitor(ara::diag::InitMonitorReasonType reasonType) override;

    /// <inheritdoc>
    ara::core::Optional<std::reference_wrapper<MonitorAction>> GetMonitorActionEvent() override;

    /// <inheritdoc>
    bool IsReady() override;

private:
    /// @brief Alias definition for a configured proxy owner
    using MonitorProxy = ProxyOwner<ara::diag::diagnostic_manager::proxy::DiagnosticMonitorProxy>;
    /// @brief The proxy to the DiagnosticMonitor service
    std::unique_ptr<MonitorProxy> proxyWrapper_;
    /// @brief Configured instance id for this proxy
    uint16_t instanceId_;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // SOURCE_DEM_EVENTS_DIAGNOSTIC_MONITOR_PROXY_H_
