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

#include <memory>
using std::make_shared;

#include "gtest/gtest.h"
#include "gmock/gmock.h"
using ::testing::HasSubstr;

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "service/processors/0x22_read_did.h"
using ara::diag::dcm::service::ReadDid;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "dcm/service/work_unit_service.h"
using ara::diag::dcm::service::WorkUnitService;
#include "test/stub_plugin_factory.h"
using ara::diag::test::PluginFactoryStub;

namespace
{
class VerboseWorkUnitService : public WorkUnitService
{
public:
    VerboseWorkUnitService(ServiceProcessor::Ptr service_processor,
        Conversation::Ptr conversation,
        const UdsMessageExt& message,
        const unsigned request_handle)
        : WorkUnitService(service_processor, conversation, message, request_handle)
    { }
    virtual ~VerboseWorkUnitService() = default;
};

struct WorkingUnitServiceFixtureBase : ara::diag::internal::test::DiagBaseTest
{ };

struct WorkingUnitServiceFixture : WorkingUnitServiceFixtureBase
{
    ara::log::Logger& logger = ara::log::CreateLogger("DIAG", "Test Fixture", ara::log::LogLevel::kInfo);
};
}  // namespace

TEST_F(WorkingUnitServiceFixture, PrintToStream_NULL)
{
    ServiceProcessor::Ptr service_processor{};
    Conversation::Ptr conversation{};
    UdsMessageExt message{0xCAFE, 0xAFFE};

    VerboseWorkUnitService work_unit{service_processor, conversation, message, 0};
    testing::internal::CaptureStdout();
    EXPECT_NO_THROW(work_unit.PrintToStream(logger.LogInfo() << ""));
    std::string capturedStdOut = testing::internal::GetCapturedStdout();
    EXPECT_THAT(capturedStdOut, HasSubstr("WorkUnitService( NULL"));
    EXPECT_THAT(capturedStdOut, HasSubstr(", ( 0xcafe ,  0xaffe ,  ))"));
}

TEST_F(WorkingUnitServiceFixture, PrintToStream_NON_NULL)
{
    const auto& config = StringToPropertyTree(R"..({ "multiplexer": [], "allowedSessions": [] })..");
    PluginFactoryStub root_factory{};
    auto service_processor = std::make_shared<ReadDid>(root_factory, config);
    Conversation::Ptr conversation{};
    UdsMessageExt message{0xCAFE, 0xAFFE};

    VerboseWorkUnitService work_unit{service_processor, conversation, message, 0};
    testing::internal::CaptureStdout();
    EXPECT_NO_THROW(work_unit.PrintToStream(logger.LogInfo() << ""));
    std::string capturedStdOut = testing::internal::GetCapturedStdout();
    EXPECT_THAT(capturedStdOut, HasSubstr("WorkUnitService( ReadDID"));
    EXPECT_THAT(capturedStdOut, HasSubstr(", ( 0xcafe ,  0xaffe ,  ))"));
}
