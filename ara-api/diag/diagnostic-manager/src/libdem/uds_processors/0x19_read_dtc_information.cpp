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

#include "0x19_read_dtc_information.h"

#include <limits>

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;

#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "common/service_processor_with_sid.h"
using ara::diag::ServiceProcessorWithSid;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "dem/types/dtc_status.h"
using ara::diag::dem::types::DTCStatus;
#include "dem/events/dem_dtc.h"

using ara::diag::uds_transport::UdsMessageExt;

namespace
{
// Table 256 of ISO_14229-1: DTCStatusMask byte for 0x01 and 0x02
constexpr uint8_t kPayloadSizeForSubfunctionsRNODTCBSMAndRDTCBSM = 1u;
// Table 257 of ISO_14229-1: DTCMaskRecord(superfluous, high,middle,low byte) + DTCSnapshotNumber for 0x04
// TODO (AP-7859) This has one byte too much!
constexpr uint8_t kPayloadSizeForSubfunctionRDTCSSBDTC = 5u;
// Tables 256,257 of ISO_14229-1: Offset is SID byte + subfunction byte
constexpr uint8_t kPayloadOffset = 2u;
// The notion of supported DTCs status bits is not yet present in implementation, so all are supposed to be supported
// right now
constexpr uint8_t kSupportedDTCStatusBits = 0xffu;
// SWS_DM_00062 suggests to derive the DTCFormatIdentifier from a global configuration item, but this is not implemented
// yet
constexpr uint8_t kDTCFormatIdentifier = 0x01u;
}  // namespace

namespace ara
{
namespace diag
{
namespace dem
{
namespace service
{
ReadDTCInformation::ReadDTCInformation(const boost::property_tree::ptree& config, dem::DEMInterface& dem)
    : ServiceProcessorWithSid("ReadDTCInformation", UdsServices::kReadDTCInformation, config, false)
    , m_config{config}
    , m_dem(dem)
    , m_logger{ara::log::CreateLogger("RDIX", "ReadDTCInformation Context")}
{ }

ServiceProcessor::Response ReadDTCInformation::HandleMessage(const UdsMessageExt& request,
    Conversation& /*conversation*/)
{
    // request.GetSubFunction optional is already checked in ServiceProcessorWithSid::CheckAndHandleMessage
    const auto subfunction = request.GetSubFunction().value_or(0);
    if (!m_config.IsSubfunctionSupported(subfunction)) {
        return {true, request.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported)};
    }

    switch (subfunction) {
    case 0x01:
    case 0x02:
        return HandleSubfunctionRNODTCBSMOrRDTCBSM(request, subfunction);
        break;
    case 0x04:
        return HandleSubfunctionRDTCSSBDTC(request);
        break;
    // more cases for the other subfunctions that are specified
    default:
        // This can right now be reached as there are more subfunctions configurable than
        // subfunctions are to be supported by AP-5001 (namely, only 0x02 and 0x04).
        // Once all subfunctions are implemented to be supported, maybe a runtime error
        // might make sense here because this path should never be reached.
        return {true, request.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported)};
    }

    return {true, request.CreateNack(UdsNegativeResponseCode::kGeneralReject)};
}

ServiceProcessor::Response ReadDTCInformation::HandleSubfunctionRNODTCBSMOrRDTCBSM(const UdsMessageExt& request,
    const uint8_t subfunction)
{
    if (request.GetPayload().size() != (kPayloadOffset + kPayloadSizeForSubfunctionsRNODTCBSMAndRDTCBSM)) {
        return {true, request.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
    }

    uint8_t dtcStatusMask = request.GetPayload().at(kPayloadOffset);

    auto dtcs = m_dem.GetDTCsFilteredBy(dtcStatusMask, kSupportedDTCStatusBits);

    ByteVector payload;
    // TODO(): No support for "Supported DTC flags for DTCStatus availability" right now
    payload.push_back(kSupportedDTCStatusBits);  // A_Data byte #3

    if (subfunction == 0x01) {
        // TODO(): If there are more DTCs than two bytes might handle, report max number for now
        if (dtcs.size() > std::numeric_limits<uint16_t>::max()) {
            m_logger.LogWarn() << "More than two bytes worth of DTCs configured! Returning max(uint16_t)";
        }

        uint16_t numberOfDtcs = dtcs.size();

        uint8_t numberOfDtcsLowByte = numberOfDtcs;
        uint8_t numberOfDtcsHighByte = numberOfDtcs << 8;

        payload.push_back(kDTCFormatIdentifier);  // A_Data byte #4
        payload.push_back(numberOfDtcsHighByte);  // A_Data byte #5
        payload.push_back(numberOfDtcsLowByte);  // A_Data byte #6
    } else if (subfunction == 0x02) {
        // TODO(AP-7859): Support 3byte dtc value instead of 4byte here
        for (const auto& each : dtcs) {  // n DTCs, starting with 0
            uint32_t dtcValue = each->GetValue();
            for (int i = 0; i < 4; i++) {
                // Those must be ordered high -> low, thus this strange shifts
                payload.push_back(dtcValue << (8 * (3 - i)));  // A_Data bytes [4,5,6,7] + 4n
            }

            payload.push_back(each->GetStatus().Get());  // A_Data bytes 8 + 4n
        }
    }

    return {true, request.CreatePositiveResponse(payload)};
}

ServiceProcessor::Response ReadDTCInformation::HandleSubfunctionRDTCSSBDTC(const UdsMessageExt& request)
{
    if (request.GetPayload().size() != (kPayloadOffset + kPayloadSizeForSubfunctionRDTCSSBDTC)) {
        return {true, request.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
    }

    // Parse the incoming request

    // TODO(AP-7859): This has one byte too much in the request!
    // Payloads 2, 3, 4 and 5 keep the DTCMaskRecord
    uint32_t dtcNumber = 0x00u;
    auto endOfDtcMaskRecord = kPayloadOffset + kPayloadSizeForSubfunctionRDTCSSBDTC - 2;
    for (int i = kPayloadOffset; i <= endOfDtcMaskRecord; i++) {
        auto offset = (endOfDtcMaskRecord - i) * 8;
        dtcNumber += (request.GetPayload().at(i) << offset);
    }

    uint8_t dtcSnapshotRecordNumber
        = request.GetPayload().at(kPayloadOffset + kPayloadSizeForSubfunctionRDTCSSBDTC - 1);

    // Create adequate response from parsed request

    auto optionalDTC = m_dem.GetDTCBy(dtcNumber);

    if (!optionalDTC) {
        return {true, request.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange)};
    }

    const auto& dtc = *optionalDTC;
    ByteVector payload;

    // TODO(AP-7859): This has one byte too much in the response!
    uint32_t dtcValue = dtc->GetValue();
    for (int i = 0; i < 4; i++) {
        // Those must be ordered high -> low, thus this strange shifts
        payload.push_back(dtcValue << (8 * (3 - i)));  // A_Data bytes [3,4,5,6]
    }
    payload.push_back(dtc->GetStatus().Get());  // A_Data bytes 7

    for (const auto& each : dtc->GetDiagnosticFreezeFrames()) {
        // TODO(AP-8023): Implicit type conversion of each.first to uint8_t here.
        // This might lead to unexpected response messages.
        // ISO 14229-1:2013, table 270: Only report all records if dtcSnapshotRecordNumber == 0xff
        // Generally, only return a snapshot record if the requested exists.
        if (!(dtcSnapshotRecordNumber == 0xff) && !(each.first == dtcSnapshotRecordNumber)) {
            continue;
        }

        auto snapshotData = each.second->GetSnapshotData();

        uint8_t didCount;
        if (each.second->getDidCount() > 0xff) {
            didCount = 0x00;
        } else {
            didCount = snapshotData.size();
        }

        // TODO(AP-8023): Implicit type conversion of each.first to uint8_t here.
        // This might lead to unexpected response messages.
        payload.push_back(each.first);
        payload.push_back(didCount);
        payload.insert(payload.end(), snapshotData.begin(), snapshotData.end());
    }

    // ISO 14229-1:2013, table 274, c3: If no record was found, only return bytes #1..6
    // plus one more due to DTC value being a 4 byte value, see TODO(AP-7859)
    return {true, request.CreatePositiveResponse(payload)};
}

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara
