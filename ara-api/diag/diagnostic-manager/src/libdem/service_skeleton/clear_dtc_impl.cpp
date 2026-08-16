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

#include "dem/service_skeleton/clear_dtc_impl.h"

#include "runtime_dm.h"
using ara::diag::RuntimeDM;
#include "common/dtc_error_code.h"
using ara::diag::ClearDtcErrorCode;

namespace ara
{
namespace diag
{
namespace dem
{
namespace service
{

using ara::diag::ClearDtcErrorCode;

ClearDtcImpl::ClearDtcImpl(const ara::com::InstanceIdentifier& instanceId)
    : Skeleton(instanceId)
{ }

auto ClearDtcImpl::Clear(const std::uint32_t& DTC) -> decltype(Skeleton::Clear(DTC))
{
    decltype(Skeleton::Clear(DTC))::PromiseType promise;

    auto& dem = RuntimeDM::GetInstance().GetDEMInterface();
    const auto& code = dem.ClearDTC(DTC);

    if (code != ClearDtcErrorCode::kSuccessful) {
        const auto& reason = ConvertDEMResultType(code);
        promise.SetError(reason);
    } else {
        promise.set_value();
    }

    return promise.get_future();
}

DiagErrc ClearDtcImpl::ConvertDEMResultType(const ClearDtcErrorCode code) const noexcept
{
    DiagErrc araReturnCode;

    switch (code) {
    case ClearDtcErrorCode::kFailed:
    case ClearDtcErrorCode::kClearNotAllowed:
        araReturnCode = DiagErrc::kFailed;
        break;
    case ClearDtcErrorCode::kBusy:
        araReturnCode = DiagErrc::kBusy;
        break;
    case ClearDtcErrorCode::kMemoryError:
        araReturnCode = DiagErrc::kMemoryError;
        break;
    case ClearDtcErrorCode::kWrongDtc:
        araReturnCode = DiagErrc::kWrongDTC;
        break;
    case ClearDtcErrorCode::kWrongDtcOrigin:
        araReturnCode = DiagErrc::kWrongDTCOrigin;
        break;
    default:
        araReturnCode = DiagErrc::kFailed;
    }

    return araReturnCode;
}

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara
