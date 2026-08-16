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

#ifndef TEST_STUB_SERVICE_PROCESSOR_H_
#define TEST_STUB_SERVICE_PROCESSOR_H_

#include "uds_transport/uds_message_ext.h"
#include "dcm/conversation/conversation.h"
#include "common/service_processor.h"

namespace ara
{
namespace diag
{
namespace test
{

class ServiceProcessorStub : public ara::diag::ServiceProcessor
{
public:
    using ServiceProcessor = ara::diag::ServiceProcessor;
    using ServiceProcessor::ServiceProcessor;
    ServiceProcessorStub()
        : ServiceProcessor("ServiceProcessorStub", true)
    { }
    virtual ~ServiceProcessorStub() = default;

    Response CheckAndHandleMessage(const ara::diag::uds_transport::UdsMessageExt& /*message*/,
        ara::diag::dcm::conversation::Conversation& /*conversation*/) override
    {
        return {false, {0x00, 0x00}};
    }
};

}  // namespace test
}  // namespace diag
}  // namespace ara

#endif  // TEST_STUB_SERVICE_PROCESSOR_H_
