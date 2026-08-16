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

#include "raw_uds_handler.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>

#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;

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

ServiceProcessor::Response RawUDSHandler::HandleMessage(const UdsMessageExt& message, Conversation& /*conversation*/)
{
    auto proxy = proxy_owner_->GetProxy();

    if (proxy && message.GetRequestSid()) {
        /* Middleware interaction */
        auto future = proxy->HandleMessage(message.GetPayload(), *message.GetRequestSid());

        /* Create the response */
        try {
            auto service_output = future.get();
            UdsMessageExt rawResponse{message.GetTa(), message.GetSa(), service_output.diagResponse};
            return {service_output.sendResponse, rawResponse};
        } catch (ara::com::ApplicationErrorException& e) {
            // dirty workaround. Interface needs to be changed to add a udsResponseCode as OUT parameter
            try {
                std::string msg = e.what();
                std::string errorCodeStr = "ErrorCode: ";
                std::size_t pos = msg.find(errorCodeStr);
                std::string codeStr = msg.substr(pos + errorCodeStr.length());
                int codeInt = std::stoi(codeStr);
                return {true, message.CreateNack(static_cast<UdsNegativeResponseCode>(codeInt))};
            } catch (std::invalid_argument&) {
                return {true, message.CreateNack(UdsNegativeResponseCode::kGeneralProgrammingFailure)};
            }
        }
    }

    return {true, message.CreateNack(UdsNegativeResponseCode::kConditionsNotCorrect)};
}

} /* namespace handler */
} /* namespace raw_uds */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */
