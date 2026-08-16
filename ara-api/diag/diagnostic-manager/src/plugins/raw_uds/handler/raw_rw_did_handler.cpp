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

#include "raw_rw_did_handler.h"

#include <algorithm>
#include <memory>

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "dcm/service/processors/did_handler.h"
#include "uds/session_type.h"
using ara::diag::uds::SessionType;

namespace ara
{
namespace diag
{
namespace plugins
{
namespace raw_uds
{
namespace handler
{

RawRWDidHandler::RawRWDidHandler(uint16_t did, uint16_t cmw_identifier_tuple)
    : DidHandler(did)
    , proxy_owner_(std::make_shared<ProxyOwner<Proxy>>(cmw_identifier_tuple))
{ }

dcm::service::DidHandler::ReadDidResult RawRWDidHandler::HandleReadDid()
{
    dcm::service::DidHandler::ReadDidResult result;
    auto proxy = proxy_owner_->GetProxy();
    if (proxy) {
        /* Middleware interaction */
        auto future = proxy->Read();
        result.data_rec = future.get().dataRecord;
        result.error_code = dcm::service::DidStatus::kEDidNoError;
    } else {
        result.error_code = dcm::service::DidStatus::kEDidHandlerNotAvailable;
    }
    return result;
}

dcm::service::DidHandler::WriteDidResult RawRWDidHandler::HandleWriteDid(const ByteVector& data_rec)
{
    dcm::service::DidHandler::WriteDidResult result;
    auto proxy = proxy_owner_->GetProxy();
    if (proxy) {
        result.error_code = dcm::service::DidStatus::kEDidNoError;
        /* Middleware interaction */
        auto future = proxy->Write(data_rec);
        future.wait();
    } else {
        result.error_code = dcm::service::DidStatus::kEDidHandlerNotAvailable;
    }
    return result;
}

dcm::service::DidHandler::WriteDidResult RawRWDidHandler::IsDataRecordValid(const ByteVector& /*data_record*/) const
{
    return {dcm::service::DidStatus::kEDidNoError};
}

bool RawRWDidHandler::IsReadDidSupportedInSession(const SessionType /*session*/) const
{
    return true;
}

bool RawRWDidHandler::IsWriteDidSupportedInSession(const SessionType /*session*/) const
{
    return true;
}

size_t RawRWDidHandler::GetDataSize() const
{
    return 0;
}

} /* namespace handler */
} /* namespace raw_uds */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */
