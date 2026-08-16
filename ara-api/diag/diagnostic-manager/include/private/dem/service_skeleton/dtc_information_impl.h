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

/// @file

#ifndef SOURCE_DEM_SERVICE_SKELETON_DTC_INFORMATION_IMPL_H_
#define SOURCE_DEM_SERVICE_SKELETON_DTC_INFORMATION_IMPL_H_

#include "ara/diag/diagnostic_manager/dtcinformation_skeleton.h"

#include "dem/types/dtc_status.h"
#include "dem/types/std_types.h"

namespace ara
{
namespace diag
{
namespace dem
{

namespace event
{
class DemEvent;  // forward declaration
}  // namespace event

namespace service
{

/// @brief Implementation of DTCInformation Interface skeleton.
class DtcInformationImpl : public ara::diag::diagnostic_manager::skeleton::DTCInformationSkeleton
{
    using Skeleton = ara::diag::diagnostic_manager::skeleton::DTCInformationSkeleton;

public:
    /// @brief Constructor of DtcInformationImpl.
    /// @param instance_id
    explicit DtcInformationImpl(const ara::com::InstanceIdentifier& instance_id);

    /// @brief Sets the field CurrentDTCStatus to converted value of status_byte and notifies subscribers
    /// to CurrentEventStatus on value change.
    ///
    /// @param status_byte
    void Notify(ara::diag::dem::types::DTCStatus status_byte);

    /// @brief Notifies subscribers to SnapshotRecordChanged on snapshot record status changes.
    ///
    /// @param snapshot_data_record
    ///
    /// @uptrace{SWS_DM_00273}
    void Notify(ara::diag::SnapshotDataRecordType snapshot_data_record);

private:
    inline ara::diag::UdsDTCStatusByteType Convert(ara::diag::dem::types::DTCStatus::StatusByteType status_byte) const
    {
        return static_cast<ara::diag::UdsDTCStatusByteType>(status_byte.to_ulong());
    }

    /// @brief Mutex to guard against concurrent modifications of current_status_byte_.
    std::mutex current_status_byte_mutex_;

    /// @brief Variable to keep the current status_byte received.
    ara::diag::UdsDTCStatusByteType current_status_byte_;
};

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // SOURCE_DEM_SERVICE_SKELETON_DTC_INFORMATION_IMPL_H_
