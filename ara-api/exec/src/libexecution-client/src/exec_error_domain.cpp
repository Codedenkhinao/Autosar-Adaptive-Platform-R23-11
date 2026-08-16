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

/**
 * @file
 */

#include "ara/exec/exec_error_domain.h"

#include "ara/core/error_domain.h"

namespace ara
{
namespace exec
{

ExecException::ExecException(core::ErrorCode errorCode) noexcept
    : ara::core::Exception(std::move(errorCode))
{ }

ExecErrorDomain::ExecErrorDomain() noexcept
    : ara::core::ErrorDomain(kId)
{ }

/// @uptrace{SWS_EM_02292, d8d7e0bdb606d075dae93b321f2f960ed2043606}
const char* ExecErrorDomain::Name() const noexcept
{
    return "Exec";
}

const char* ExecErrorDomain::Message(core::ErrorDomain::CodeType errorCode) const noexcept
{
    ExecErrc const code = static_cast<ExecErrc>(errorCode);
    switch (code) {
    case ExecErrc::kGeneralError:
        return "Some unspecified error occurred";
    case ExecErrc::kCommunicationError:
        return "Communication error occurred";
    case ExecErrc::kMetaModelError:
        return "Wrong meta model identifier passed to a function";
    case ExecErrc::kCancelled:
        return "Transition to the requested Function Group state was cancelled by a newer request";
    case ExecErrc::kFailed:
        return "Transition to the requested Function Group state failed";
    case ExecErrc::kFailedUnexpectedTerminationOnEnter:
        return "Transition failed as Unexpected Termination during Process start occured";
    case ExecErrc::kInvalidTransition:
        return "Transition rejected as request is invalid.";
    case ExecErrc::kAlreadyInState:
        return "Transition failed as Function Group is already in requested state";
    case ExecErrc::kInTransitionToSameState:
        return "Transition failed as Function Group is already switchting to the requested state";
    case ExecErrc::kNoTimeStamp:
        return "No timestamp available for Deterministic Client";
    case ExecErrc::kCycleOverrun:
        return "Deterministic activation cycle time exceeded";
    case ExecErrc::kIntegrityOrAuthenticityCheckFailed:
        return "Transition failed as a process could not be authenticated successfully.";
    default:
        return "Unknown error";
    }

    return "Unknown error";
}

void ExecErrorDomain::ThrowAsException(const core::ErrorCode& errorCode) const noexcept(false)
{
    ara::core::ifc::ThrowOrTerminate<ExecException>(errorCode);
}

namespace
{
static const ExecErrorDomain gExecDomain;
}

const core::ErrorDomain& GetExecErrorDomain() noexcept
{
    return gExecDomain;
}

ara::core::ErrorCode MakeErrorCode(ara::exec::ExecErrc code, ara::core::ErrorDomain::SupportDataType data) noexcept
{
    return ara::core::ErrorCode(static_cast<ara::core::ErrorDomain::CodeType>(code), GetExecErrorDomain(), data);
}

}  // namespace exec
}  // namespace ara
