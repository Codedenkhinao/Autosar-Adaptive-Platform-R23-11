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

#include <arpa/inet.h>
#include <algorithm>
#include <memory>
#include <utility>

#include "ara/log/logger.h"
#include "dcm/service/processors/routine_handler.h"
#include "boost/property_tree/ptree.hpp"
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
#include "dcm/conversation/conversation.h"
#include "0x31_routine_service.h"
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

RoutineService::RoutineService(IDiagnosticManagerPluginFactory& plugin_factory,
    const boost::property_tree::ptree& config)
    : ServiceProcessorWithSid("RoutineService", UdsServices::kRoutineService, config, true)
    , MultiplexedRoutineProcessor(plugin_factory, config)
    , log_(CreateLogger("RC", "RoutineService context"))
{ }

ServiceProcessor::Response RoutineService::HandleMessage(const UdsMessageExt& message, Conversation& conversation)
{
    /* implementation as specified by ISO14229-1:2013, Page 265 (Figure 25) */

    ByteVector responsePayload{};
    try {
        /* min. length check */
        if (message.GetPayload().size()
            < (kServiceIdentifierLength + kSubfunctionIdentifierLength + kRoutineIdentifierLength)) {
            return {true, message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
        }

        auto requested_subfunction = static_cast<RoutineServiceSubFunction>(message.GetSubFunction().value_or(0));

        const auto& payload = message.GetPayload();
        uint16_t requested_routine_id{};
        SetByte(requested_routine_id, payload[2], 0);
        SetByte(requested_routine_id, payload[3], 1);
        requested_routine_id = htons(requested_routine_id);
        log_.LogInfo() << "  Processing " << requested_routine_id;

        RoutineHandler::Ptr routine_handler = lookup_table_.GetEntry(requested_routine_id);

        /* check if RID is supported in active session */
        if (!(routine_handler->IsRoutineSupportedInSession(conversation.GetCurrentSession()))) {
            return {true, message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange)};
        }

        /* RID security check not supported */

        /* SubFunction supported for routineIdentifier? */
        if (!(routine_handler->IsSubFunctionSupported(requested_subfunction))) {
            return {true, message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported)};
        }

        /* total length check not supported */

        /* extract request from payload */
        ByteVector request;
        request.reserve(
            payload.size() - (kServiceIdentifierLength + kSubfunctionIdentifierLength + kRoutineIdentifierLength));
        std::copy(
            payload.begin() + (kServiceIdentifierLength + kSubfunctionIdentifierLength + kRoutineIdentifierLength),
            payload.end(),
            std::back_inserter(request));

        /* Validate routineServiceRequest */
        if (requested_subfunction == RoutineServiceSubFunction::kStartRoutine) {
            RoutineHandler::RoutineResult checkResult = routine_handler->ChkStartRoutineServiceRequestValid(request);
            if (checkResult.error_code != kERoutineNoError) {
                return {true, message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange)};
            }
        } else if (requested_subfunction == RoutineServiceSubFunction::kStopRoutine) {
            RoutineHandler::RoutineResult checkResult = routine_handler->ChkStopRoutineServiceRequestValid(request);
            if (checkResult.error_code != kERoutineNoError) {
                return {true, message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange)};
            }
        }

        /* optional condition check of a RID is not supported */

        /* optional sequence check of a RID is not supported */

        /* Manufacturer/supplier specific check with custom NRC is not supported yet */

        /* call routine */
        RoutineHandler::RoutineResult result;

        if (requested_subfunction == RoutineServiceSubFunction::kStartRoutine) {
            result = routine_handler->HandleStart(request);
        } else if (requested_subfunction == RoutineServiceSubFunction::kStopRoutine) {
            result = routine_handler->HandleStop(request);
        } else if (requested_subfunction == RoutineServiceSubFunction::kRequestRoutineResults) {
            result = routine_handler->HandleRequestResult(request);
        } else {
            result.error_code = kERoutineInternalError;
        }

        if (result.error_code == kERoutineHandlerNotAvailable) {
            return {true, message.CreateNack(UdsNegativeResponseCode::kConditionsNotCorrect)};
        } else if (result.error_code != kERoutineNoError) {
            return {true, message.CreateNack(UdsNegativeResponseCode::kGeneralProgrammingFailure)};
        } else {
            // continue function
        }

        /* everything went well, return positive response */
        responsePayload.push_back(GetByte(htons(requested_routine_id), 0));  // routineId high byte
        responsePayload.push_back(GetByte(htons(requested_routine_id), 1));  // routineId low byte

        /* copy result data to response payload */
        std::copy(result.status_record.begin(), result.status_record.end(), std::back_inserter(responsePayload));
    } catch (exception::LookupTableEntryNotFoundException& e) {
        /* RoutineIdentifier not found in lookup table */
        return {true, message.CreateNack(UdsNegativeResponseCode::kRequestOutOfRange)};
    } catch (ara::com::ApplicationErrorException& e) {
        return {true, message.CreateNack(diag::exception::ApplicationErrorHelper::extractNRC(e))};
    }

    return {!(message.ShouldSuppressPositiveResponse()), message.CreatePositiveResponse(responsePayload)};
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
