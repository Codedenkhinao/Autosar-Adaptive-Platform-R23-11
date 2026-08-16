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

#include "handler/dcm_calculator_read_did_handler_output.h"

#include <memory>

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "common/multi_byte_type.h"
#include "definitions.h"
#include "uds/session_type.h"
using ara::diag::uds::SessionType;

namespace ara
{
namespace diag
{
namespace plugins
{
namespace dcm_calculator_plugin_typed
{
namespace handler
{

DcmCalculatorReadDidHandler_Output::DcmCalculatorReadDidHandler_Output(uint16_t data_id,
    std::shared_ptr<ProxyOwner<Proxy>> proxy_owner)
    : DidHandler(data_id)
    , proxy_owner_(proxy_owner)
{ }

dcm::service::DidHandler::ReadDidResult DcmCalculatorReadDidHandler_Output::HandleReadDid()
{
    ReadDidResult result;
    auto proxy = proxy_owner_->GetProxy();
    if (proxy) {
        // Middleware access
        auto future = proxy->OutputValue.Get();
        Calculator_IO_Datatype outgoing_value = future.get();
        result.error_code = dcm::service::DidStatus::kEDidNoError;
        result.data_rec.resize(sizeof(Calculator_IO_Datatype));
        for (size_t i(0); i < sizeof(Calculator_IO_Datatype); ++i) {
            result.data_rec[i] = GetByte(outgoing_value, sizeof(Calculator_IO_Datatype) - i - 1);
        }
    } else {
        result.error_code = dcm::service::DidStatus::kEDidHandlerNotAvailable;
    }
    return result;
}

dcm::service::DidHandler::WriteDidResult DcmCalculatorReadDidHandler_Output::HandleWriteDid(
    const ByteVector& /*data_rec*/)
{
    // Writing is not allowed for this DID
    WriteDidResult result{dcm::service::DidStatus::kEDidWriteUnsuccessful};
    return result;
}

dcm::service::DidHandler::WriteDidResult DcmCalculatorReadDidHandler_Output::IsDataRecordValid(
    const ByteVector& data_record) const
{
    WriteDidResult result;
    if (data_record.size() == GetDataSize()) {
        result.error_code = dcm::service::DidStatus::kEDidNoError;
    } else {
        result.error_code = dcm::service::DidStatus::kEDidDataInvalid;
    }
    return result;
}

bool DcmCalculatorReadDidHandler_Output::IsReadDidSupportedInSession(const SessionType session) const
{
    switch (session) {
    case SessionType::kDefault:
    case SessionType::kExtendedDiagnostic:
    case SessionType::kProgramming: {
        return true;
    } break;

    default: {
        return false;
    }
    }
}

bool DcmCalculatorReadDidHandler_Output::IsWriteDidSupportedInSession(const SessionType session) const
{
    switch (session) {
    case SessionType::kDefault:
    case SessionType::kExtendedDiagnostic:
    case SessionType::kProgramming: {
        return true;
    } break;

    default: {
        return false;
    }
    }
}

size_t DcmCalculatorReadDidHandler_Output::GetDataSize() const
{
    return sizeof(Calculator_IO_Datatype);
}

} /* namespace handler */
} /* namespace dcm_calculator_plugin_typed */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */
