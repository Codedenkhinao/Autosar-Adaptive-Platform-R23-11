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

#include "boost/property_tree/ptree.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;

#include "uds_transport/protocol_types_priv.h"
using ara::diag::uds_transport::UdsTransportProtocol;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "common/service_processor_with_sid.h"
using ara::diag::ServiceProcessorWithSid;
#include "dcm/service/work_unit_service.h"
using ara::diag::dcm::service::WorkUnitService;
#include "test/stub_connection.h"
using ara::diag::test::ConnectionStub;

using ::testing::_;

namespace
{
class ConversationManagerMock : public ConversationManager
{
public:
    using ConversationManager::ConversationManager;
    virtual ~ConversationManagerMock() = default;

    MOCK_METHOD0(GetServiceValidationVector, ServiceValidationVector&());
};

class ServiceProcessorWithSidMock : public ServiceProcessorWithSid
{
public:
    using ServiceProcessorWithSid::ServiceProcessorWithSid;
    virtual ~ServiceProcessorWithSidMock() = default;

    MOCK_METHOD2(HandleMessage, ServiceProcessor::Response(const UdsMessageExt& message, Conversation&));
};

class TestConversation : public Conversation
{
public:
    using Conversation::Conversation;
    virtual ~TestConversation() = default;

    void SetWorkUnit(WorkUnitService::Ptr& workunit)
    {
        current_work_unit_ = workunit;
    }

    auto& P2Timer()
    {
        return p2_timer_;
    }
};

struct ServiceProcessorWithSidTestFixture : ara::diag::internal::test::DiagBaseTest
{
    boost::property_tree::ptree config_;
    Conversation::SessionP2TimeoutMap session_p2_timeout_map_;
    std::shared_ptr<ServiceProcessorWithSidMock> service_processor_;
    std::shared_ptr<::ConversationManagerMock> conversation_manager_;
    std::shared_ptr<ConnectionStub> connection_;
    std::shared_ptr<TestConversation> conversation_ptr_;
    ConversationManager::ServiceValidationVector notification_processor_vector_;

    ServiceProcessorWithSidTestFixture()
        : config_(StringToPropertyTree(R"..({
            "Conversation": {
              "WorkerThreads": 0,
              "cmwDiagStatusSvcInstId": 100,
              "p2Timings": [{
                "Session": 1,
                "timing": {
                  "p2": 50,
                  "p2_star": 100
                }
              }]
            }
        }).."))
        , conversation_manager_(new ::ConversationManagerMock(config_.get_child({"Conversation"})))
        , connection_(new ConnectionStub(*conversation_manager_))
        , conversation_ptr_(new TestConversation(conversation_manager_, connection_, 0, 0, 0))
    {
        Conversation::P2Timings timing = {std::chrono::milliseconds(50), std::chrono::milliseconds(100)};
        session_p2_timeout_map_.emplace(SessionType::kDefault, timing);

        {
            service_processor_ = std::make_shared<ServiceProcessorWithSidMock>(
                "ServiceProcessorWithSidTestFixture", UdsServices::kDiagnosticSessionControl, config_, true);
        }
    }
};
}  // namespace

TEST_F(ServiceProcessorWithSidTestFixture, NoResponseRequested)
{
    // Default session with suppressPosRespBit set
    const ByteVector payload = {UdsServices::kDiagnosticSessionControl, 0x81};
    const UdsMessageExt request_message{0xCAFE, 0xAFFE, payload};

    const ByteVector responsePayload{0x41};
    ServiceProcessor::Response response{false, request_message.CreatePositiveResponse(responsePayload)};

    EXPECT_CALL(*conversation_manager_, GetServiceValidationVector())
        .Times(2)
        .WillRepeatedly(::testing::ReturnRef(notification_processor_vector_));
    EXPECT_CALL(*service_processor_, HandleMessage(request_message, _)).WillOnce(::testing::Return(response));

    auto workunit = std::make_shared<WorkUnitService>(service_processor_, conversation_ptr_, request_message, 0);

    conversation_ptr_->SetWorkUnit(workunit);
    EXPECT_NO_THROW(conversation_ptr_->P2Timer().StartPeriodicDelayed(std::chrono::milliseconds(500)));
    EXPECT_NO_THROW(workunit->Run());
    EXPECT_EQ(conversation_ptr_->P2Timer().IsRunning(), false);
}

namespace
{
struct ServiceProcessorWithSidTestFixture_Param
    : ara::diag::internal::test::DiagBaseTest
    , ::testing::WithParamInterface<uint8_t>
{
    std::unique_ptr<ServiceProcessorWithSidMock> processor_;

    ServiceProcessorWithSidTestFixture_Param()
        : processor_(new ServiceProcessorWithSidMock("ServiceProcessorMock",
            UdsServices::kDiagnosticSessionControl,
            StringToPropertyTree(R"..({ "allowedSessions": [1,2,3,4] }).."),
            true))
    { }
};
}  // namespace

TEST_P(ServiceProcessorWithSidTestFixture_Param, CheckSid)
{
    const UdsMessageExt message{0xCAFE, 0xAFFE, {GetParam()}};

    if (GetParam() == 0x10) {
        EXPECT_NO_THROW(processor_->CheckSid(message));
    } else {
        EXPECT_THROW(processor_->CheckSid(message), std::runtime_error);
    }
}

// Only ranges which are valid service requests according to ISO 14229-1:2013, Table 2:
INSTANTIATE_TEST_CASE_P(ServiceProcessorWithSid1,
    ServiceProcessorWithSidTestFixture_Param,
    ::testing::Range<uint8_t>(0x10, 0x3E));
INSTANTIATE_TEST_CASE_P(ServiceProcessorWithSid2,
    ServiceProcessorWithSidTestFixture_Param,
    ::testing::Range<uint8_t>(0x83, 0x88));
INSTANTIATE_TEST_CASE_P(ServiceProcessorWithSid3,
    ServiceProcessorWithSidTestFixture_Param,
    ::testing::Range<uint8_t>(0xBA, 0xBE));
