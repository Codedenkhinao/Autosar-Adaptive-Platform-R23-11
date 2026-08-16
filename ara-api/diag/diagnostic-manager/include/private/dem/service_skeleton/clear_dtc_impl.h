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

#ifndef ARA_DIAG_DEM_SERVICE_SKELETON_CLEAR_DTC_IMPL_H_
#define ARA_DIAG_DEM_SERVICE_SKELETON_CLEAR_DTC_IMPL_H_

#include "ara/diag/diagnostic_manager/cleardtc_skeleton.h"
#include "common/dtc_error_code.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace service
{

/// @brief Implementation of ClearDTC Interface skeleton.
///
/// @uptrace{SWS_DM_00260}
class ClearDtcImpl : public ara::diag::diagnostic_manager::skeleton::ClearDTCSkeleton
{
    using Skeleton = ara::diag::diagnostic_manager::skeleton::ClearDTCSkeleton;

public:
    /// @brief Initializes this service implementation with the given instance id
    ///
    /// @param instanceId The id that will be used for this service implementation
    explicit ClearDtcImpl(const ara::com::InstanceIdentifier& instanceId);

    /// @brief Clears the dtc that is identifies by the proivded dtc identifier
    ///
    /// @param DTC - DTC/DTC group to be cleared
    /// @throws ClearFailedReason exception if clear is not successful.
    /// Detailed information provided in the error context.
    ///
    /// @return The future object for tracking the status of this operation asynchronously
    ///
    /// @uptrace{SWS_DM_00261}
    /// @uptrace{SWS_DM_00263}
    /// @uptrace{SWS_DM_00266}
    /// @uptrace{SWS_DM_00267}
    auto Clear(const std::uint32_t& DTC) -> decltype(Skeleton::Clear(DTC)) override;

private:
    /// @brief Converts the error code ClearDtcErrorCode that is received from DEM
    /// into the error code defined for this ara service, namely ClearFailedReasonType
    ///
    /// @param error The error code received from DEM.
    /// This error code must have a value differnt from ClearDtcErrorCode.kSuccessful
    ///
    /// @return The equivalent error code of type ClearFailedReasonType
    ara::diag::DiagErrc ConvertDEMResultType(const ara::diag::ClearDtcErrorCode error) const noexcept;
};

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIAG_DEM_SERVICE_SKELETON_CLEAR_DTC_IMPL_H_
