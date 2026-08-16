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

#include "dem/events/diagnostic_monitor_proxy.h"

#include <memory>

#include "dem/events/diagnostic_monitor.h"
#include "common/proxy_owner.h"
#include "ara/diag/impl_type_initmonitorreasontype.h"
using ara::diag::InitMonitorReasonType;

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

DiagnosticMonitorProxy::DiagnosticMonitorProxy(uint16_t instanceId)
    : instanceId_(instanceId)
{ }

void DiagnosticMonitorProxy::StartFindProxy()
{
    proxyWrapper_ = std::make_unique<MonitorProxy>(instanceId_);
    proxyWrapper_->OnServiceAvailabilityChanged(
        [this](bool serviceAvailable) { DiagnosticMonitor::Notify(serviceAvailable); });
}

void DiagnosticMonitorProxy::InitMonitor(InitMonitorReasonType reasonType)
{
    if (!IsReady())
        return;

    proxyWrapper_->GetProxy()->InitMonitor(reasonType);
}

ara::core::Optional<std::reference_wrapper<DiagnosticMonitor::MonitorAction>>
DiagnosticMonitorProxy::GetMonitorActionEvent()
{
    if (!IsReady())
        return ara::core::nullopt;

    return std::ref(proxyWrapper_->GetProxy()->MonitorAction);
}

bool DiagnosticMonitorProxy::IsReady()
{
    return (proxyWrapper_ && proxyWrapper_->GetProxy() != nullptr);
}

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara
