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

#include "0x2e_write_did.h"

#include <arpa/inet.h>
#include <algorithm>
#include <memory>
#include <utility>

#include "boost/property_tree/ptree.hpp"

#include "ara/log/logger.h"
#include "common/exception/lookup_table_entry_not_found_exception.h"
#include "common/exception/nrc_exception.h"
#include "common/i_diagnostic_manager_plugin_factory.h"
using ara::diag::common::IDiagnosticManagerPluginFactory;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "common/service_processor_with_sid.h"
using ara::diag::ServiceProcessorWithSid;
#include "common/multi_byte_type.h"
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/service/processors/did_handler.h"
#include "multiplexed_processor.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

using namespace ara::log;

WriteDid::WriteDid(IDiagnosticManagerPluginFactory& plugin_factory, const boost::property_tree::ptree& config)
    : ServiceProcessorWithSid("WriteDID", UdsServices::kWriteDataByIdentifier, config, true)
    , MultiplexedDidProcessor(plugin_factory, config)
    , log_(CreateLogger("WDBI", "Write data by ID service context"))
{ }

ServiceProcessor::Response WriteDid::HandleMessage(const UdsMessageExt& message, Conversation& conversation)
{
    uint16_t data_id = 0;

    /* implementation as specified by ISO14229-1:2013, Page 165 (Figure 21) */

    const auto& payload = message.GetPayload();
    /* min. length check */
    if (payload.size() < (kDataIdentifierLength + kServiceIdentifierLength + kDataRecordMinLength)) {
        return {true, message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
    }

    SetByte(data_id, payload[1], 0);
    SetByte(data_id, payload[2], 1);
    data_id = ntohs(data_id);
    log_.LogInfo() << "  Handling DID " << data_id;

    try {
        DidHandler::Ptr did_handler = lookup_table_.GetEntry(data_id);
        ByteVector data_rec;

        /* check if DID is supported in current session */
        if (!(did_handler->IsWriteDidSupportedInSession(conversation.GetCurrentSession()))) {
            return {true, message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange)};
        }

/* to be re-enabled, when GetDataSize() returns a valid value */
#if 0
    /* total length check */
    if (did_handler->GetDataSize() != payload.size() - (kServiceIdentifierLength + kDataIdentifierLength)) {
      return {true, message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
    }
#endif

        /* DID security check is not supported */

        /* optional condition check of a DID is not supported */

        data_rec.reserve(payload.size() - (kServiceIdentifierLength + kDataIdentifierLength));
        /* extract data record from payload */
        std::copy(payload.begin() + (kServiceIdentifierLength + kDataIdentifierLength),
            payload.end(),
            std::back_inserter(data_rec));

        /* Validate data record */
        DidHandler::WriteDidResult checkResult = did_handler->IsDataRecordValid(data_rec);
        if (checkResult.error_code != kEDidNoError) {
            return {true, message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange)};
        }

        /* store did */
        DidHandler::WriteDidResult result = did_handler->HandleWriteDid(data_rec);
        if (result.error_code == kEDidHandlerNotAvailable) {
            return {true, message.CreateNack(UdsNegativeResponseCode::kConditionsNotCorrect)};
        } else if (result.error_code != kEDidNoError) {
            return {true, message.CreateNack(UdsNegativeResponseCode::kGeneralProgrammingFailure)};
        }

        /* everything went well */
    } catch (exception::LookupTableEntryNotFoundException& e) {
        /* DID not found */
        return {true, message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange)};
    } catch (ara::com::ApplicationErrorException& e) {
        return {true, message.CreateNack(diag::exception::ApplicationErrorHelper::extractNRC(e))};
    }

    /* everything went well, return positive response with DID */
    ByteVector responsePayload{GetByte(htons(data_id), 0), GetByte(htons(data_id), 1)};
    return {true, message.CreatePositiveResponse(responsePayload)};
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
