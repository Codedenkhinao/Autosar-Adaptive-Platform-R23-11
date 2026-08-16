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

#ifndef SOURCE_DEM_EVENTS_DIAGNOSTIC_MONITOR_H_
#define SOURCE_DEM_EVENTS_DIAGNOSTIC_MONITOR_H_

#include <memory>

#include "ara/core/optional.h"
#include "ara/core/vector.h"

#include "ara/diag/diagnostic_manager/diagnosticmonitor_proxy.h"
#include "ara/diag/impl_type_initmonitorreasontype.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief Interface to a DiagnosticMonitor
///
/// The DiagnosticMonitor service is provided by adaptive applications and accessed via a proxy.
/// This abstract interface hides the proxy from the code so we are able to insert stubs in unit
/// tests.
///
/// @uptrace{SWS_DM_00168}
class DiagnosticMonitor
{

public:
    using Ptr = std::shared_ptr<DiagnosticMonitor>;
    using MonitorAction = ara::diag::diagnostic_manager::proxy::events::MonitorAction;

    virtual ~DiagnosticMonitor() = default;

    /// @brief Starts to find the proxy object for this diagnostic monitor
    virtual void StartFindProxy() = 0;

    /// @brief Calls InitMonitor method with the provided argument on this diagnostic monitor
    ///
    /// @param reasonType
    virtual void InitMonitor(ara::diag::InitMonitorReasonType reasonType) = 0;

    /// @brief Returns the MonitorAction event for this DiagnosticMonitor
    ///
    /// @return
    ///
    /// @uptrace{SWS_DM_0166}
    virtual ara::core::Optional<std::reference_wrapper<MonitorAction>> GetMonitorActionEvent() = 0;

    /// @brief Defines if the this diagnostic monitor is ready to be accessed (i.e. proxy
    /// was found)
    ///
    /// @return true if the we hold a proxy to a diagnostic monitor, else false
    virtual bool IsReady() = 0;

    /// @brief Simple definition of a callback function taking a boolean parameter
    using AvailabilityChangedCallback = std::function<void(bool proxyAvailable)>;

    /// @brief Allows to subscribe to changes in the availability of the diagnostic monitor.
    ///
    /// @param callback The callback function to be called when the availability changes
    virtual void OnServiceAvailabilityChanged(AvailabilityChangedCallback callback)
    {
        callbacks_.push_back(callback);
        callback(IsReady());
    }

protected:
    /// @brief Notifies all registered callback about the new service availability
    ///
    /// @param serviceAvailability The new availability of the serivce
    /// (true means available, false unavailable)
    void Notify(bool serviceAvailability)
    {
        for (auto& callback : callbacks_) {
            callback(serviceAvailability);
        }
    }

private:
    /// @brief Callback functions that are called whenever the serivce availability changes
    ara::core::Vector<AvailabilityChangedCallback> callbacks_;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // SOURCE_DEM_EVENTS_DIAGNOSTIC_MONITOR_H_
