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

#include "dcm/service/work_unit_service.h"

#include <ostream>
#include <utility>

#include "ara/log/logger.h"
#include "dcm/connection/connection.h"
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/conversation/conversation.h"
#include "dcm/conversation/conversation_manager.h"
#include "dcm/service/service_dispatch_table.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

WorkUnitService::WorkUnitService(ServiceProcessor::Ptr service_processor,
    conversation::Conversation::Ptr conversation,
    const UdsMessageExt& message,
    const unsigned request_handle)
    : service_processor_(service_processor)
    , conversation_(conversation)
    , message_(std::move(message))
    , request_handle_(request_handle)
{ }

void WorkUnitService::Run()
{
    ServiceProcessor::Response response = GetResponse();
    conversation_->Transmit(response.send_response, response.response_message, request_handle_);
}

void WorkUnitService::PrintToStream(ara::log::LogStream& stream) const
{
    stream << "WorkUnitService(";
    if (service_processor_) {
        stream << service_processor_->GetName();
    } else {
        stream << "NULL";
    }
    stream << ", " << conversation_.get() << ", (" << message_ << "))";
}

bool WorkUnitService::MemberCompare(const WorkUnitService& other) const
{
    return ((service_processor_ == other.service_processor_) && (conversation_ == other.conversation_)
        && (message_ == other.message_));
}

ServiceProcessor::Response WorkUnitService::GetResponse(void)
{
    auto& manufacturer_indication_dispatch_vector
        = conversation_->GetConversationManager()->GetServiceValidationVector();

    ServiceValidation::Response indication_response = {true, UdsNegativeResponseCode::kPositiveResponse};

    for (auto& iterator : manufacturer_indication_dispatch_vector) {
        indication_response = iterator->Validate(message_, conversation_->GetCurrentSession(), request_handle_);
        if (!indication_response.continue_processing_) {
            break;
        }
    }
    if (indication_response.continue_processing_) {
        if (conversation_->GetCurrentSession() != SessionType::kDefault) {
            conversation_->ResetS3Timer();
        }
        return service_processor_->CheckAndHandleMessage(message_, *conversation_);
    }
    return {true, message_.CreateNack(indication_response.negative_response_code_)};
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
