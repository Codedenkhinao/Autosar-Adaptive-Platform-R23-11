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

#include "0x22_read_did.h"

#include <netinet/in.h>

#include <algorithm>
#include <cstring>
#include <iostream>
#include <memory>
#include <utility>

#include "boost/property_tree/ptree.hpp"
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

ReadDid::ReadDid(IDiagnosticManagerPluginFactory& plugin_factory, const boost::property_tree::ptree& config)
    : ServiceProcessorWithSid("ReadDID", UdsServices::kReadDataByIdentifier, config, true)
    , MultiplexedDidProcessor(plugin_factory, config)
    , log_(CreateLogger("RDBI", "Read data by ID service context"))
{ }

ServiceProcessor::Response ReadDid::HandleMessage(const UdsMessageExt& message, Conversation& conversation)
{
    /* Fully implemented sequence from ISO14229-1:2013, Page 110 (Figure 15) */

    const auto& payload = message.GetPayload();
    /* min length check, max length check (SWS_DM_00098)*/
    if (payload.size() < (kDataIdentifierLength + kServiceIdentifierLength)
        || (payload.size() % kDataIdentifierLength) == 0) {
        return {true, message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
    }

    /* prepare positive response */
    ByteVector responsePayload{};

    bool handlerMissing = false;
    /* iterate through DIDs */
    using size_type = std::decay<decltype(payload)>::type::size_type;
    for (size_type did_iterator = kServiceIdentifierLength; did_iterator + 1 < payload.size();
         did_iterator += kDataIdentifierLength) {
        uint16_t data_id = 0;
        SetByte(data_id, payload[did_iterator], 0);
        SetByte(data_id, payload[did_iterator + 1], 1);
        data_id = ntohs(data_id);
        log_.LogInfo() << "  Handling DID " << data_id;

        try {
            auto did_handler = lookup_table_.GetEntry(data_id);

            /* check if did is supported in active session */
            if (!(did_handler->IsReadDidSupportedInSession(conversation.GetCurrentSession()))) {
                continue;
            }

            /* check if did is secure and conversation is in an unlocked state. Not Supported */

            /* optional condition check of a DID is not supported */

            /* call handler of did, request data and length of did back and copy to response */
            auto result = did_handler->HandleReadDid();

            if (result.error_code == kEDidNoError) {
                /* copy did to payload */
                responsePayload.push_back(GetByte(htons(data_id), 0));
                responsePayload.push_back(GetByte(htons(data_id), 1));

                /* copy data to payload */
                std::copy(result.data_rec.begin(), result.data_rec.end(), std::back_inserter(responsePayload));
            } else if (result.error_code == kEDidHandlerNotAvailable) {
                handlerMissing = true;
                break;
            } else {
                // nothing to do
            }
        } catch (exception::LookupTableEntryNotFoundException& e) {
            /* we do not have the desired did within the lookup table, but it is ok, until the final check happens (at
             * least on DID supported in active session) */
        } catch (ara::com::ApplicationErrorException& e) {
            return {true, message.CreateNack(diag::exception::ApplicationErrorHelper::extractNRC(e))};
        }
    }

    if (handlerMissing) {
        return {true, message.CreateNack(UdsNegativeResponseCode::kConditionsNotCorrect)};
    } else if (responsePayload.size() <= kServiceIdentifierLength) {
        /* no DIDs supported or supported in active session */
        return {true, message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange)};
    } else {
        // response is OK
    }

    /* response too long is being handled within underlying TP (DoIp in our case) */
    return {true, message.CreatePositiveResponse(responsePayload)};
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
