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

#include "0x3e_tester_present.h"

#include <memory>
#include <utility>

#include "boost/property_tree/ptree.hpp"

#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "common/service_processor_with_sid.h"
using ara::diag::ServiceProcessorWithSid;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

TesterPresent::TesterPresent(const boost::property_tree::ptree& config)
    : ServiceProcessorWithSid("TesterPresent", UdsServices::kTesterPresent, config, false)
{ }

ServiceProcessor::Response TesterPresent::HandleMessage(const UdsMessageExt& request_message,
    Conversation& /*conversation*/)
{
    /* Check Payload Size */
    if (request_message.GetPayload().size() != kTesterPresentPayloadSize) {
        return {true, request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
    }

    if (!IsSubfunctionSupported(request_message)) {
        return {true, request_message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported)};
    }

    ByteVector responsePayload{kTesterPresentZeroSubfunction};
    return {!request_message.ShouldSuppressPositiveResponse(), request_message.CreatePositiveResponse(responsePayload)};
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
