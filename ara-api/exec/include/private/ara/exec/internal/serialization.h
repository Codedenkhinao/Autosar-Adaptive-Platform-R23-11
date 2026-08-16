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

#ifndef ARA_EXEC_INTERNAL_SERIALIZATION_H_
#define ARA_EXEC_INTERNAL_SERIALIZATION_H_

#include "ara/exec/internal/state_client_impl.h"
#include "ara/exec/execution_client.h"
#include "ara/exec/function_group_state.h"

#include <string>

namespace ara
{
namespace exec
{
namespace internal
{

void PackGetExecutionErrorRequest(const ara::exec::internal::StateClientImpl::GetExecutionErrorRequest& request,
    ara::core::String& packedData);

void UnpackGetExecutionErrorRequest(const ara::core::String& packedData,
    ara::exec::internal::StateClientImpl::GetExecutionErrorRequest& request);

void PackSetStateRequest(const FunctionGroupState& state,
    const std::chrono::time_point<std::chrono::steady_clock>& responseTimeout,
    ara::core::String& packedData);

void UnpackSetStateRequest(const ara::core::String& packedData,
    ara::exec::internal::StateClientImpl::SetStateRequest& request);

void PackSetStateResponse(const ara::exec::internal::StateClientImpl::SetStateResponse& response,
    ara::core::String& packedData);

void UnpackSetStateResponse(const ara::core::String& packedData,
    ara::exec::internal::StateClientImpl::SetStateResponse& request);

void PackGetExecutionErrorResponse(const ara::exec::internal::StateClientImpl::GetExecutionErrorResponse& response,
    ara::core::String& packedData);

void UnpackGetExecutionErrorResponse(const ara::core::String& packedData,
    ara::exec::internal::StateClientImpl::GetExecutionErrorResponse& response);

void PackExecutionStateReportResponse(const ara::exec::ExecutionStateResponseStatus& status,
    ara::core::String& packedData);

void UnpackExecutionStateReportResponse(const ara::core::String& packedData,
    ara::exec::ExecutionStateResponseStatus& status);

void PackUpdateStateNotification(const ara::exec::internal::StateClientImpl::UpdateStateNotification& notification,
    ara::core::String& packedData);

void UnpackUpdateStateNotification(const ara::core::String& packedData,
    ara::exec::internal::StateClientImpl::UpdateStateNotification& notification);

void PackNotificationRegistrationRequest(
    const ara::exec::internal::StateClientImpl::NotificationRegistrationRequest& request,
    ara::core::String& packedData);

void UnpackNotificationRegistrationRequest(const ara::core::String& packedData,
    ara::exec::internal::StateClientImpl::NotificationRegistrationRequest& request);

void PackGetInitialMachineStateTransitionResponse(
    const StateClientImpl::GetInitialMachineStateTransitionResponse& response,
    ara::core::String& packedData);

void UnpackGetInitialMachineStateTransitionResponse(const ara::core::String& packedData,
    StateClientImpl::GetInitialMachineStateTransitionResponse& response);

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_SERIALIZATION_H_
