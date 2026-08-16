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

#include "ara/exec/internal/serialization.h"

#include <cstdint>
#include <sstream>

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief kDelimiter separate values in stringstream. It should be a non-printable character and should not be 0.
static const char kDelimiter = 3;

void PackGetExecutionErrorRequest(const StateClientImpl::GetExecutionErrorRequest& request,
    ara::core::String& packedData)
{
    std::ostringstream os;

    os << ara::core::String(request.functionGroupName) << kDelimiter
       << ara::core::String(request.functionGroupStateName);

    ara::core::String str = os.str();
    packedData.swap(str);
}

void UnpackGetExecutionErrorRequest(const ara::core::String& packedData,
    StateClientImpl::GetExecutionErrorRequest& request)
{
    std::istringstream stream(packedData.c_str());

    ara::core::String functionGroupIdentifier;
    ara::core::String functionGroupStateIdentifier;

    ara::core::getline(stream, functionGroupIdentifier, kDelimiter);
    ara::core::getline(stream, functionGroupStateIdentifier, kDelimiter);

    request.functionGroupName = functionGroupIdentifier;
    request.functionGroupStateName = functionGroupStateIdentifier;
}

void PackSetStateRequest(const FunctionGroupState& state,
    const std::chrono::time_point<std::chrono::steady_clock>& responseTimeout,
    ara::core::String& packedData)
{
    std::ostringstream os;
    os << state << kDelimiter;

    const std::int64_t responseTimeoutMs
        = (std::chrono::duration_cast<std::chrono::milliseconds>(responseTimeout.time_since_epoch())).count();
    os << responseTimeoutMs;

    ara::core::String str = os.str();
    packedData.swap(str);
}

void UnpackSetStateRequest(const ara::core::String& packedData, StateClientImpl::SetStateRequest& request)
{
    std::istringstream stream(packedData.c_str());
    char ch;

    ara::core::String functionGroupIdentifier;
    ara::core::String functionGroupStateIdentifier;

    ara::core::getline(stream, functionGroupIdentifier, kDelimiter);
    ara::core::getline(stream, functionGroupStateIdentifier, kDelimiter);

    request.change.functionGroupName = functionGroupIdentifier;
    request.change.newStateName = functionGroupStateIdentifier;

    std::int64_t responseTimeoutMs = 0;
    stream >> responseTimeoutMs >> ch;
    request.responseTimeout
        = std::chrono::time_point<std::chrono::steady_clock>(std::chrono::milliseconds(responseTimeoutMs));
}

void PackSetStateResponse(const StateClientImpl::SetStateResponse& response, ara::core::String& packedData)
{
    std::ostringstream stream;

    stream << static_cast<unsigned>(response.status) << kDelimiter;
    stream << static_cast<std::uint32_t>(response.requestResult) << kDelimiter;

    ara::core::String str = stream.str();
    packedData.swap(str);
}

void UnpackSetStateResponse(const ara::core::String& packedData, StateClientImpl::SetStateResponse& response)
{
    std::istringstream stream(packedData.c_str());

    char ch;
    unsigned responseStatus;
    stream >> responseStatus >> ch;
    response.status = static_cast<StateClientImpl::SetStateResponse::Status>(responseStatus);

    unsigned result;
    stream >> result >> ch;
    response.requestResult = static_cast<StateClientImpl::StateChangeStatus>(result);
}

void PackGetExecutionErrorResponse(const StateClientImpl::GetExecutionErrorResponse& response,
    ara::core::String& packedData)
{
    std::ostringstream stream;

    stream << static_cast<unsigned>(response.status) << kDelimiter;
    stream << response.executionError;

    packedData = std::move(stream.str());
}

void UnpackGetExecutionErrorResponse(const ara::core::String& packedData,
    StateClientImpl::GetExecutionErrorResponse& response)
{
    std::istringstream stream(packedData.c_str());

    char ch;
    unsigned status;
    stream >> status >> ch;

    std::uint32_t executionError;
    stream >> executionError;

    response.status = static_cast<StateClientImpl::GetExecutionErrorResponse::Status>(status);
    response.executionError = static_cast<ara::exec::ExecutionError>(executionError);
}

void PackExecutionStateReportResponse(const ara::exec::ExecutionStateResponseStatus& status,
    ara::core::String& packedData)
{
    std::ostringstream stream;

    stream << static_cast<std::uint8_t>(status);

    packedData = std::move(stream.str());
}

void UnpackExecutionStateReportResponse(const ara::core::String& packedData,
    ara::exec::ExecutionStateResponseStatus& status)
{
    std::istringstream stream(packedData.c_str());

    std::uint8_t responseStatus{};

    stream >> responseStatus;

    status = static_cast<ara::exec::ExecutionStateResponseStatus>(responseStatus);
}

void PackUpdateStateNotification(const ara::exec::internal::StateClientImpl::UpdateStateNotification& notification,
    ara::core::String& packedData)
{
    std::ostringstream stream;

    stream << notification.functionGroupName << kDelimiter << notification.executionError << kDelimiter;

    packedData = std::move(stream.str());
}

void UnpackUpdateStateNotification(const ara::core::String& packedData,
    ara::exec::internal::StateClientImpl::UpdateStateNotification& notification)
{
    std::istringstream stream(packedData.c_str());

    ara::core::String functionGroupName;
    ara::core::getline(stream, functionGroupName, kDelimiter);
    notification.functionGroupName = std::move(functionGroupName);

    char delimiter;
    stream >> notification.executionError >> delimiter;
}

void PackNotificationRegistrationRequest(
    const ara::exec::internal::StateClientImpl::NotificationRegistrationRequest& request,
    ara::core::String& packedData)
{
    packedData = ara::core::String(request.notificationSocketPath.data(), request.notificationSocketPath.size());
}

void UnpackNotificationRegistrationRequest(const ara::core::String& packedData,
    ara::exec::internal::StateClientImpl::NotificationRegistrationRequest& request)
{
    request.notificationSocketPath = packedData;
}

void PackGetInitialMachineStateTransitionResponse(
    const StateClientImpl::GetInitialMachineStateTransitionResponse& response,
    ara::core::String& packedData)
{
    std::ostringstream stream;

    stream << static_cast<std::uint8_t>(response.status);

    packedData = std::move(stream.str());
}

void UnpackGetInitialMachineStateTransitionResponse(const ara::core::String& packedData,
    StateClientImpl::GetInitialMachineStateTransitionResponse& response)
{
    std::istringstream stream(packedData.c_str());

    std::uint8_t responseStatus{};
    stream >> responseStatus;

    response.status = static_cast<StateClientImpl::GetInitialMachineStateTransitionResponse::Status>(responseStatus);
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
