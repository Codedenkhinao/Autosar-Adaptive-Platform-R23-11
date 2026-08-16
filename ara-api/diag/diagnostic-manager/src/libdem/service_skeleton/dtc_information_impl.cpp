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

#include "dem/service_skeleton/dtc_information_impl.h"
#include "ara/diag/impl_type_udsdtcstatusbytechangedtype.h"
using ara::diag::UdsDTCStatusByteChangedType;
#include "ara/diag/impl_type_udsdtcstatusbytetype.h"
using ara::diag::UdsDTCStatusByteType;

namespace ara
{
namespace diag
{
namespace dem
{
namespace service
{
DtcInformationImpl::DtcInformationImpl(const ara::com::InstanceIdentifier& instance_id)
    : Skeleton(instance_id)
{
    // Initialize fields
    current_status_byte_ = 0;
    CurrentDTCStatus.Update(current_status_byte_);
}

void DtcInformationImpl::Notify(ara::diag::dem::types::DTCStatus status_byte)
{
    std::lock_guard<std::mutex> lock{current_status_byte_mutex_};

    UdsDTCStatusByteType new_status_byte = Convert(status_byte.GetStatusByte());

    CurrentDTCStatus.Update(new_status_byte);

    if (current_status_byte_ != new_status_byte) {
        UdsDTCStatusByteChangedType data;
        data.uds_dtc_status_new = new_status_byte;
        data.uds_dtc_status_old = current_status_byte_;
        // Save the new status_byte
        current_status_byte_ = new_status_byte;
        // Send DTCStatusChanged event
        DTCStatusChanged.Send(data);
    }
}

void DtcInformationImpl::Notify(ara::diag::SnapshotDataRecordType snapshot_data_record)
{
    SnapshotRecordChanged.Send(snapshot_data_record);
}

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara
